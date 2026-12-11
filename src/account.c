#include "account.h"

#include <stdlib.h>
#include <string.h>

static int text_ok(const char *s)
{
    return s != NULL && s[0] != '\0';
}

static int text_same(const char *a, const char *b)
{
    if (!text_ok(a) || !text_ok(b)) {
        return 0;
    }
    return strcmp(a, b) == 0;
}

static int need_ok(const AccountNeed *need)
{
    switch (need->kind) {
    case ACCOUNT_NEED_QUEST:
        return 1;
    case ACCOUNT_NEED_REPUTATION:
    case ACCOUNT_NEED_PROFESSION:
    case ACCOUNT_NEED_MOUNT:
        return text_ok(need->label);
    }
    return 0;
}

/* A set race or class that is not this character blocks the need. */
static int character_can(const AccountCharacter *who, const AccountNeed *need)
{
    if (text_ok(need->race) && !text_same(who->race, need->race)) {
        return 0;
    }
    if (text_ok(need->class_name) && !text_same(who->class_name, need->class_name)) {
        return 0;
    }
    return 1;
}

static int blocked_by_race_or_class(const AccountCharacter *who,
                                    const AccountNeed *need)
{
    if (character_can(who, need)) {
        return 0;
    }
    return text_ok(need->race) || text_ok(need->class_name);
}

static void character_for_gate(AccountCharacter *out, const AccountCharacter *cur,
                               const AccountNeed *need)
{
    out->race = text_ok(need->race) ? need->race : cur->race;
    out->class_name = text_ok(need->class_name) ? need->class_name : cur->class_name;
}

static int find_quest(const SearchWorld *world, int id, QuestRow *out)
{
    size_t i;

    if (world->quests == NULL) {
        return 0;
    }
    for (i = 0; i < world->quest_count; i++) {
        if (world->quests[i].id == id) {
            *out = world->quests[i];
            return 1;
        }
    }
    return 0;
}

static int apply_need(SearchGoal *goal, const AccountNeed *need)
{
    switch (need->kind) {
    case ACCOUNT_NEED_QUEST:
        return 0;
    case ACCOUNT_NEED_REPUTATION:
        if ((goal->wants & SEARCH_WANT_REPUTATION) == 0) {
            goal->wants |= SEARCH_WANT_REPUTATION;
            goal->reputation = need->label;
        }
        return 0;
    case ACCOUNT_NEED_PROFESSION:
        if ((goal->wants & SEARCH_WANT_PROFESSION) == 0) {
            goal->wants |= SEARCH_WANT_PROFESSION;
            goal->profession = need->label;
        }
        return 0;
    case ACCOUNT_NEED_MOUNT:
        if ((goal->wants & SEARCH_WANT_MOUNT) == 0) {
            goal->wants |= SEARCH_WANT_MOUNT;
            goal->mount = need->label;
        }
        return 0;
    }
    return -1;
}

/* Quests this character can accept stay on their search. Other needs
 * become the goal. A quest-only character still needs a level goal. */
static int search_character(const AccountCharacter *who, const AccountNeed *needs,
                            const int *owner, size_t need_count, int index,
                            const SearchWorld *world, const char *path)
{
    SearchGoal goal;
    SearchWorld local;
    SearchResult result;
    QuestRow *rows = NULL;
    size_t quests = 0;
    size_t filled = 0;
    size_t i;
    int rc;

    memset(&goal, 0, sizeof goal);
    goal.race = who->race;
    goal.class_name = who->class_name;
    for (i = 0; i < need_count; i++) {
        if (owner[i] != index) {
            continue;
        }
        if (needs[i].kind == ACCOUNT_NEED_QUEST) {
            quests++;
        }
        if (apply_need(&goal, &needs[i]) != 0) {
            return -1;
        }
    }
    if (goal.wants == 0) {
        goal.wants = SEARCH_WANT_LEVEL;
        goal.level = 1;
    }

    local = *world;
    if (quests > 0) {
        rows = calloc(quests, sizeof *rows);
        if (rows == NULL) {
            return -1;
        }
        for (i = 0; i < need_count; i++) {
            if (owner[i] != index || needs[i].kind != ACCOUNT_NEED_QUEST) {
                continue;
            }
            if (!find_quest(world, needs[i].quest_id, &rows[filled])) {
                rows[filled].id = needs[i].quest_id;
                rows[filled].prev_quest_id = 0;
            }
            filled++;
        }
        local.quests = rows;
        local.quest_count = filled;
    } else {
        local.quests = NULL;
        local.quest_count = 0;
    }

    rc = search_greedy(&goal, &local, path, &result);
    free(rows);
    return rc;
}

int account_plan(const AccountCharacter *start, const AccountNeed *needs,
                 size_t need_count, const SearchWorld *world,
                 const char *route_path, AccountPlan *plan)
{
    AccountCharacter chars[ACCOUNT_CHARACTER_MAX];
    int *owner = NULL;
    size_t nchars = 0;
    size_t remaining;
    size_t i;
    int rc = -1;

    if (plan == NULL) {
        return -1;
    }
    plan->count = 0;
    if (start == NULL || !text_ok(start->race) || !text_ok(start->class_name)) {
        return -1;
    }
    if ((need_count > 0 && needs == NULL) || world == NULL || !text_ok(route_path)) {
        return -1;
    }
    for (i = 0; i < need_count; i++) {
        if (!need_ok(&needs[i])) {
            return -1;
        }
    }

    if (need_count > 0) {
        owner = malloc(need_count * sizeof *owner);
        if (owner == NULL) {
            return -1;
        }
        for (i = 0; i < need_count; i++) {
            owner[i] = -1;
        }
    }

    chars[0] = *start;
    nchars = 1;
    remaining = need_count;
    while (remaining > 0) {
        AccountCharacter *cur = &chars[nchars - 1];
        int took = 0;

        for (i = 0; i < need_count; i++) {
            if (owner[i] >= 0 || !character_can(cur, &needs[i])) {
                continue;
            }
            owner[i] = (int)(nchars - 1);
            remaining--;
            took = 1;
        }
        if (took || remaining == 0) {
            continue;
        }
        for (i = 0; i < need_count; i++) {
            AccountCharacter next;

            if (owner[i] >= 0) {
                continue;
            }
            if (!blocked_by_race_or_class(cur, &needs[i]) ||
                nchars >= ACCOUNT_CHARACTER_MAX) {
                goto done;
            }
            character_for_gate(&next, cur, &needs[i]);
            if (text_same(next.race, cur->race) &&
                text_same(next.class_name, cur->class_name)) {
                goto done;
            }
            chars[nchars++] = next;
            break;
        }
    }

    for (i = 0; i < nchars; i++) {
        if (search_character(&chars[i], needs, owner, need_count, (int)i, world,
                             route_path) != 0) {
            goto done;
        }
    }

    memcpy(plan->characters, chars, nchars * sizeof *chars);
    plan->count = nchars;
    rc = 0;

done:
    free(owner);
    return rc;
}
