#include "account.h"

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

static void world_with_boar(SearchWorld *world, SearchMob *mob, const QuestRow *quests,
                            size_t quest_count)
{
    memset(mob, 0, sizeof *mob);
    mob->name = "Near Boar";
    mob->id = 113;
    mob->x = 3.0;
    mob->y = 4.0;
    mob->zone = "Elwynn Forest";
    mob->health = 40;
    mob->damage_per_second = 10;

    memset(world, 0, sizeof *world);
    world->x = 0.0;
    world->y = 0.0;
    world->speed = 1.0;
    world->health = 100;
    world->mobs = mob;
    world->mob_count = 1;
    world->quests = quests;
    world->quest_count = quest_count;
}

/* One quest any class can do, and one only a second class can accept. */
static void test_second_class_quest(void **state)
{
    AccountNeed needs[2];
    AccountCharacter start;
    QuestRow quests[2];
    SearchMob mob;
    SearchWorld world;
    AccountPlan plan;
    const char *path = "/tmp/wowroutes-account-28.txt";
    char *text;

    (void)state;
    memset(needs, 0, sizeof needs);
    needs[0].kind = ACCOUNT_NEED_QUEST;
    needs[0].quest_id = 1;
    needs[0].label = "Any Class";
    needs[1].kind = ACCOUNT_NEED_QUEST;
    needs[1].quest_id = 2;
    needs[1].label = "Mage Only";
    needs[1].class_name = "Mage";

    quests[0].id = 1;
    quests[0].prev_quest_id = 0;
    quests[1].id = 2;
    quests[1].prev_quest_id = 0;
    world_with_boar(&world, &mob, quests, 2);

    start.race = "Human";
    start.class_name = "Warrior";
    assert_int_equal(account_plan(&start, needs, 2, &world, path, &plan), 0);
    assert_int_equal(plan.count, 2);
    assert_string_equal(plan.characters[0].race, "Human");
    assert_string_equal(plan.characters[0].class_name, "Warrior");
    assert_string_equal(plan.characters[1].race, "Human");
    assert_string_equal(plan.characters[1].class_name, "Mage");

    text = read_all(path);
    assert_non_null(strstr(text, "not optimal"));
    free(text);
    printf("characters %zu\n", plan.count);
}

/* An open quest does not add a character. */
static void test_open_quest_stays_one(void **state)
{
    AccountNeed needs[2];
    AccountCharacter start;
    SearchMob mob;
    SearchWorld world;
    AccountPlan plan;

    (void)state;
    memset(needs, 0, sizeof needs);
    needs[0].kind = ACCOUNT_NEED_QUEST;
    needs[0].quest_id = 1;
    needs[1].kind = ACCOUNT_NEED_QUEST;
    needs[1].quest_id = 2;
    world_with_boar(&world, &mob, NULL, 0);

    start.race = "Human";
    start.class_name = "Warrior";
    assert_int_equal(
        account_plan(&start, needs, 2, &world, "/tmp/wowroutes-account-28-open.txt", &plan),
        0);
    assert_int_equal(plan.count, 1);
    assert_string_equal(plan.characters[0].class_name, "Warrior");
}

/* A race-locked mount adds one character and keeps the class. */
static void test_race_locked_mount(void **state)
{
    AccountNeed needs[2];
    AccountCharacter start;
    SearchMob mob;
    SearchWorld world;
    AccountPlan plan;

    (void)state;
    memset(needs, 0, sizeof needs);
    needs[0].kind = ACCOUNT_NEED_MOUNT;
    needs[0].label = "Pinto";
    needs[1].kind = ACCOUNT_NEED_MOUNT;
    needs[1].label = "Mechanostrider";
    needs[1].race = "Gnome";
    world_with_boar(&world, &mob, NULL, 0);

    start.race = "Human";
    start.class_name = "Warrior";
    assert_int_equal(
        account_plan(&start, needs, 2, &world, "/tmp/wowroutes-account-28-mount.txt", &plan),
        0);
    assert_int_equal(plan.count, 2);
    assert_string_equal(plan.characters[0].race, "Human");
    assert_string_equal(plan.characters[0].class_name, "Warrior");
    assert_string_equal(plan.characters[1].race, "Gnome");
    assert_string_equal(plan.characters[1].class_name, "Warrior");
}

int main(void)
{
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_second_class_quest),
        cmocka_unit_test(test_open_quest_stays_one),
        cmocka_unit_test(test_race_locked_mount),
    };

    return cmocka_run_group_tests(tests, NULL, NULL);
}
