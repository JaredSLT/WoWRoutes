#include "search.h"

#include "combat.h"
#include "guide.h"
#include "kill.h"
#include "travel.h"

#include <stdio.h>
#include <stdlib.h>

static const char *verdict_line = "not optimal";

static int text_ok(const char *s)
{
    return s != NULL && s[0] != '\0';
}

static int goal_ok(const SearchGoal *goal)
{
    unsigned known = SEARCH_WANT_LEVEL | SEARCH_WANT_REPUTATION |
                     SEARCH_WANT_ZONE | SEARCH_WANT_MOUNT |
                     SEARCH_WANT_PROFESSION;

    if (goal == NULL || !text_ok(goal->race) || !text_ok(goal->class_name)) {
        return 0;
    }
    if (goal->wants == 0 || (goal->wants & ~known) != 0) {
        return 0;
    }
    if ((goal->wants & SEARCH_WANT_LEVEL) && goal->level <= 0) {
        return 0;
    }
    if ((goal->wants & SEARCH_WANT_REPUTATION) && !text_ok(goal->reputation)) {
        return 0;
    }
    if ((goal->wants & SEARCH_WANT_ZONE) && !text_ok(goal->zone)) {
        return 0;
    }
    if ((goal->wants & SEARCH_WANT_MOUNT) && !text_ok(goal->mount)) {
        return 0;
    }
    if ((goal->wants & SEARCH_WANT_PROFESSION) && !text_ok(goal->profession)) {
        return 0;
    }
    return 1;
}

static int world_ok(const SearchWorld *world)
{
    if (world == NULL || world->speed <= 0.0 || world->health <= 0) {
        return 0;
    }
    if (world->mob_count > 0 && world->mobs == NULL) {
        return 0;
    }
    if (world->quest_count > 0 && world->quests == NULL) {
        return 0;
    }
    if (world->place_count > 0 && world->places == NULL) {
        return 0;
    }
    return 1;
}

/* Accept and turnin order must be legal. Quests have no yards here,
 * so they are not timed candidates. */
static int quests_legal(const SearchWorld *world)
{
    QuestEvent *events = NULL;
    size_t n = 0;
    int rc;

    if (world->quest_count == 0) {
        return quest_order(NULL, 0, NULL, 0, &n);
    }
    if (world->quest_count > ((size_t)-1) / 2) {
        return -1;
    }
    events = calloc(world->quest_count * 2, sizeof *events);
    if (events == NULL) {
        return -1;
    }
    rc = quest_order(world->quests, world->quest_count, events,
                     world->quest_count * 2, &n);
    free(events);
    return rc;
}

static GuideKind place_kind(ServiceKind kind)
{
    switch (kind) {
    case SERVICE_VENDOR:
        return GUIDE_KIND_VENDOR;
    case SERVICE_TRAIN:
        return GUIDE_KIND_TRAIN;
    case SERVICE_REPAIR:
        return GUIDE_KIND_REPAIR;
    case SERVICE_AH:
        return GUIDE_KIND_AH;
    case SERVICE_MAIL:
        return GUIDE_KIND_MAIL;
    }
    return GUIDE_KIND_TRAVEL;
}

/* Immediate time is the walk plus the action. An illegal action is skipped. */
static int score_mob(const SearchWorld *world, const SearchMob *mob, double *seconds)
{
    Kill kill;
    Combatant actor;
    int fought;

    if (!text_ok(mob->name) || !text_ok(mob->zone)) {
        return -1;
    }
    kill.mob_name = mob->name;
    kill.guide_order = mob->id;
    kill.health = mob->health;
    kill.damage_per_second = mob->damage_per_second;
    if (kill_seconds(&kill) < 0) {
        return -1;
    }
    combatant_init(&actor, world->health, world->mana, world->durability);
    fought = combat_fight(&actor, &kill, 0, 100.0);
    if (fought < 0 || !actor.alive) {
        return -1;
    }
    *seconds = travel_seconds(world->x, world->y, mob->x, mob->y, world->speed);
    *seconds += (double)fought;
    return 0;
}

static int score_place(const SearchWorld *world, const SearchPlace *place,
                       double *seconds)
{
    Service service;
    ServiceWalk to_auctioneer;
    ServiceWalk to_mailbox;
    const ServiceWalk *auction = NULL;
    const ServiceWalk *mailbox = NULL;

    if (!text_ok(place->name) || !text_ok(place->zone)) {
        return -1;
    }
    if (place->kind == SERVICE_AH) {
        to_auctioneer.x0 = world->x;
        to_auctioneer.y0 = world->y;
        to_auctioneer.x1 = place->x;
        to_auctioneer.y1 = place->y;
        to_auctioneer.speed = world->speed;
        /* Mailbox stands at the auctioneer; the second walk is zero. */
        to_mailbox.x0 = place->x;
        to_mailbox.y0 = place->y;
        to_mailbox.x1 = place->x;
        to_mailbox.y1 = place->y;
        to_mailbox.speed = world->speed;
        auction = &to_auctioneer;
        mailbox = &to_mailbox;
    }
    if (service_record(&service, place->kind, auction, mailbox) != 0) {
        return -1;
    }
    if (place->kind == SERVICE_AH) {
        *seconds = service.seconds;
        return 0;
    }
    *seconds = travel_seconds(world->x, world->y, place->x, place->y, world->speed);
    *seconds += service.seconds;
    return 0;
}

static int emit_guide(FILE *fp, const SearchWorld *world, int kind, size_t index,
                      double seconds)
{
    const char *label;
    const char *name;
    int id;
    const char *zone;
    double x;
    double y;

    if (kind == 0) {
        const SearchMob *mob = &world->mobs[index];

        label = guide_kind_name(GUIDE_KIND_KILL);
        name = mob->name;
        id = mob->id;
        zone = mob->zone;
        x = mob->x;
        y = mob->y;
    } else {
        const SearchPlace *place = &world->places[index];

        label = guide_kind_name(place_kind(place->kind));
        name = place->name;
        id = 0;
        zone = place->zone;
        x = place->x;
        y = place->y;
    }
    if (fprintf(fp, "step\n%s %s##%d |goto %s %.2f,%.2f\n", label, name, id,
                zone, x, y) < 0) {
        return -1;
    }
    if (fprintf(fp, "time %.2f\n%s\n", seconds, verdict_line) < 0) {
        return -1;
    }
    return 0;
}

int search_greedy(const SearchGoal *goal, const SearchWorld *world,
                  const char *path, SearchResult *result)
{
    FILE *fp;
    size_t i;
    int have = 0;
    int best_kind = 0;
    size_t best_index = 0;
    double best_seconds = 0.0;
    const char *xp_note = NULL;

    if (!goal_ok(goal) || !world_ok(world) || !text_ok(path) || result == NULL) {
        return -1;
    }
    result->seconds = 0.0;
    result->chosen = NULL;
    result->verdict = NULL;
    result->xp_note = NULL;

    /* Level progress needs XP rows. Do not invent a table when they are absent. */
    if (goal->wants & SEARCH_WANT_LEVEL) {
        xp_note = load_xp_report(world->rules);
    }
    if (quests_legal(world) != 0) {
        return -1;
    }

    for (i = 0; i < world->mob_count; i++) {
        double seconds;

        if (score_mob(world, &world->mobs[i], &seconds) != 0) {
            continue;
        }
        if (!have || seconds < best_seconds) {
            have = 1;
            best_kind = 0;
            best_index = i;
            best_seconds = seconds;
        }
    }
    for (i = 0; i < world->place_count; i++) {
        double seconds;

        if (score_place(world, &world->places[i], &seconds) != 0) {
            continue;
        }
        if (!have || seconds < best_seconds) {
            have = 1;
            best_kind = 1;
            best_index = i;
            best_seconds = seconds;
        }
    }
    if (!have) {
        return -1;
    }

    fp = fopen(path, "w");
    if (fp == NULL) {
        return -1;
    }
    if (emit_guide(fp, world, best_kind, best_index, best_seconds) != 0) {
        fclose(fp);
        return -1;
    }
    if (fclose(fp) != 0) {
        return -1;
    }

    result->seconds = best_seconds;
    result->chosen = best_kind == 0 ? world->mobs[best_index].name
                                    : world->places[best_index].name;
    result->verdict = verdict_line;
    result->xp_note = xp_note;
    if (xp_note != NULL) {
        printf("%s\n", xp_note);
    }
    printf("%s\n", result->verdict);
    return 0;
}
