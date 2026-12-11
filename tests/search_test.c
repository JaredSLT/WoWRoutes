#include "search.h"

#include <cmocka.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *read_all(const char *path)
{
    FILE *fp = fopen(path, "r");
    long n;
    char *buf;

    assert_non_null(fp);
    assert_int_equal(fseek(fp, 0, SEEK_END), 0);
    n = ftell(fp);
    assert_true(n >= 0);
    assert_int_equal(fseek(fp, 0, SEEK_SET), 0);
    buf = malloc((size_t)n + 1);
    assert_non_null(buf);
    assert_int_equal(fread(buf, 1, (size_t)n, fp), (size_t)n);
    buf[n] = '\0';
    fclose(fp);
    return buf;
}

/* Two kills, one farther repair, and a level goal with an empty XP table.
 * The far kill is listed first so order alone cannot win. */
static void test_greedy_nearer_kill(void **state)
{
    static char xp_name[] = "player_xp_for_level";
    static char col_level[] = "Level";
    static char col_xp[] = "Experience";
    char *cols[2];
    LoadTable xp;
    LoadSet rules;
    SearchMob mobs[2];
    SearchPlace place;
    QuestRow quest;
    SearchGoal goal;
    SearchWorld world;
    SearchResult result;
    const char *path = "/tmp/wowroutes-greedy-26.txt";
    char *text;
    const char *expect =
        "step\n"
        "kill Near Boar##113 |goto Elwynn Forest 3.00,4.00\n"
        "time 9.00\n"
        "not optimal\n";

    (void)state;
    cols[0] = col_level;
    cols[1] = col_xp;
    memset(&xp, 0, sizeof xp);
    xp.name = xp_name;
    xp.columns = cols;
    xp.column_count = 2;
    xp.row_count = 0;
    rules.tables = &xp;
    rules.table_count = 1;

    memset(mobs, 0, sizeof mobs);
    mobs[0].name = "Far Wolf";
    mobs[0].id = 69;
    mobs[0].x = 30.0;
    mobs[0].y = 40.0;
    mobs[0].zone = "Elwynn Forest";
    mobs[0].health = 40;
    mobs[0].damage_per_second = 10;
    mobs[1].name = "Near Boar";
    mobs[1].id = 113;
    mobs[1].x = 3.0;
    mobs[1].y = 4.0;
    mobs[1].zone = "Elwynn Forest";
    mobs[1].health = 40;
    mobs[1].damage_per_second = 10;

    place.kind = SERVICE_REPAIR;
    place.name = "Far Smith";
    place.x = 20.0;
    place.y = 21.0;
    place.zone = "Elwynn Forest";

    quest.id = 1;
    quest.prev_quest_id = 0;

    memset(&goal, 0, sizeof goal);
    goal.race = "Human";
    goal.class_name = "Warrior";
    goal.wants = SEARCH_WANT_LEVEL;
    goal.level = 2;

    memset(&world, 0, sizeof world);
    world.x = 0.0;
    world.y = 0.0;
    world.speed = 1.0;
    world.health = 100;
    world.rules = &rules;
    world.mobs = mobs;
    world.mob_count = 2;
    world.quests = &quest;
    world.quest_count = 1;
    world.places = &place;
    world.place_count = 1;

    assert_int_equal(search_greedy(&goal, &world, path, &result), 0);
    assert_string_equal(result.chosen, "Near Boar");
    assert_string_equal(result.verdict, "not optimal");
    assert_string_equal(result.xp_note, "no xp table");
    assert_true(result.seconds > 8.99 && result.seconds < 9.01);

    text = read_all(path);
    assert_string_equal(text, expect);
    assert_null(strstr(text, "Far Wolf"));
    assert_null(strstr(text, "Far Smith"));
    assert_null(strstr(text, "player_xp_for_level"));
    assert_null(strstr(text, "Experience"));
    free(text);
}

int main(void)
{
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_greedy_nearer_kill),
    };

    return cmocka_run_group_tests(tests, NULL, NULL);
}
