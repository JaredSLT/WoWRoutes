#include "combat.h"

#include <cmocka.h>
#include <stdio.h>

static BagItem junk_item(int vendor_copper, int durability)
{
    BagItem item;

    item.filled = 0;
    item.quest = 0;
    item.junk = 1;
    item.vendor_copper = vendor_copper;
    item.max_durability = durability;
    item.durability = durability;
    return item;
}

static BagItem quest_item(void)
{
    BagItem item;

    item.filled = 0;
    item.quest = 1;
    item.junk = 0;
    item.vendor_copper = 500;
    item.max_durability = 0;
    item.durability = 0;
    return item;
}

static void test_character_lives(void **state)
{
    Combatant live;
    Combatant wear;
    Combatant pvp;
    Combatant bg;
    Combatant tiny;
    Combatant pack;
    Kill kill;
    SpellRow food;
    SpellRow drink;
    SpellRow inert;
    BagItem cheap;
    BagItem pricey;
    BagItem quest;
    int elapsed;

    (void)state;
    combatant_init(&live, 80, 40, 100);
    kill.mob_name = "Kobold Vermin";
    kill.guide_order = 12;
    kill.health = 30;
    kill.damage_per_second = 15;

    elapsed = combat_fight(&live, &kill, 10, 50.0);
    assert_int_equal(elapsed, 2);
    assert_int_equal(live.alive, 1);
    assert_int_equal(live.health, 60);
    assert_int_equal(live.in_combat, 0);
    assert_int_equal(live.durability, 100);

    food.health = 15;
    food.mana = 0;
    food.cast_seconds = 1.5;
    drink.health = 0;
    drink.mana = 18;
    drink.cast_seconds = 1.5;
    inert.health = 0;
    inert.mana = 0;
    inert.cast_seconds = 5.0;

    live.in_combat = 1;
    assert_int_equal(combat_use_consumable(&live, &food), -1);
    assert_int_equal(live.health, 60);
    live.in_combat = 0;

    assert_int_equal(combat_use_consumable(&live, &inert), -1);
    assert_int_equal(combat_use_consumable(&live, &food), 0);
    assert_int_equal(live.health, 75);
    live.mana = 10;
    assert_int_equal(combat_use_consumable(&live, &drink), 0);
    assert_int_equal(live.mana, 28);
    assert_true(live.seconds > 4.995 && live.seconds < 5.005);

    combatant_init(&wear, 100, 0, 100);
    combat_take_hit(&wear, COMBAT_HIT_DAMAGE, 1, 0.49, 0);
    assert_int_equal(wear.durability, 99);
    assert_int_equal(wear.health, 99);
    combat_take_hit(&wear, COMBAT_HIT_DAMAGE, 1, 0.50, 0);
    assert_int_equal(wear.durability, 99);
    combat_take_hit(&wear, COMBAT_HIT_ABSORB, 40, 0.49, 0);
    assert_int_equal(wear.durability, 98);
    assert_int_equal(wear.health, 98);
    combat_take_hit(&wear, COMBAT_HIT_PARRY, 0, 0.049, 0);
    assert_int_equal(wear.durability, 97);
    combat_take_hit(&wear, COMBAT_HIT_PARRY, 0, 0.05, 0);
    assert_int_equal(wear.durability, 97);
    combat_take_hit(&wear, COMBAT_HIT_BLOCK, 0, 0.049, 0);
    assert_int_equal(wear.durability, 96);
    combat_take_hit(&wear, COMBAT_HIT_BLOCK, 0, 0.05, 0);
    assert_int_equal(wear.durability, 96);
    assert_int_equal(wear.alive, 1);

    combatant_init(&pvp, 20, 0, 100);
    combat_take_hit(&pvp, COMBAT_HIT_DAMAGE, 20, 50.0, 1);
    assert_int_equal(pvp.alive, 0);
    assert_int_equal(pvp.durability, 100);

    combatant_init(&bg, 20, 0, 100);
    bg.in_battleground = 1;
    combat_take_hit(&bg, COMBAT_HIT_DAMAGE, 20, 50.0, 0);
    assert_int_equal(bg.alive, 0);
    assert_int_equal(bg.durability, 100);

    combatant_init(&tiny, 10, 0, 4);
    combat_take_hit(&tiny, COMBAT_HIT_DAMAGE, 10, 50.0, 0);
    assert_int_equal(tiny.durability, 3);

    combatant_init(&pack, 10, 0, 100);
    pack.bag_slots = 2;
    pricey = junk_item(50, 0);
    cheap = junk_item(12, 0);
    quest = quest_item();
    assert_int_equal(combat_bag_add(&pack, &pricey), 0);
    assert_int_equal(combat_bag_add(&pack, &cheap), 0);
    assert_int_equal(combat_bag_add(&pack, &quest), 0);
    assert_int_equal(combat_bag_junk_count(&pack), 1);
    assert_int_equal(combat_bag_quest_count(&pack), 1);
    assert_int_equal(pack.bag[0].vendor_copper, 50);
    assert_int_equal(pack.bag[1].quest, 1);
}

static void test_character_dies(void **state)
{
    Combatant dead;
    Kill kill;
    BagItem junk;
    BagItem quest;
    double before;
    double walked;
    char line[64];
    char time_line[64];

    (void)state;
    combatant_init(&dead, 30, 20, 100);
    assert_int_equal(dead.bag_slots, 1);
    junk = junk_item(9, 100);
    quest = quest_item();
    assert_int_equal(combat_bag_add(&dead, &junk), 0);

    kill.mob_name = "Kobold Vermin";
    kill.guide_order = 12;
    kill.health = 100;
    kill.damage_per_second = 25;
    assert_int_equal(combat_fight(&dead, &kill, 30, 50.0), 1);
    assert_int_equal(dead.alive, 0);
    assert_int_equal(dead.health, 0);
    assert_int_equal(dead.durability, 90);
    assert_int_equal(dead.bag[0].durability, 100);

    before = dead.seconds;
    assert_int_equal(combat_spirit_resurrect(&dead, 0.0, 0.0, 3.0, 4.0, 1.0), 0);
    walked = dead.seconds - before;
    assert_true(walked > 4.995 && walked < 5.005);
    snprintf(time_line, sizeof time_line, "time %.2f", walked);
    assert_string_equal(time_line, "time 5.00");
    assert_int_equal(dead.alive, 1);
    assert_int_equal(dead.health, 15);
    assert_int_equal(dead.mana, 10);
    assert_int_equal(dead.durability, 65);
    assert_int_equal(dead.bag[0].durability, 75);

    assert_int_equal(combat_bag_add(&dead, &quest), 0);
    assert_int_equal(combat_bag_junk_count(&dead), 0);
    assert_int_equal(combat_bag_quest_count(&dead), 1);
    assert_int_equal(dead.bag[0].quest, 1);

    snprintf(line, sizeof line, "durability %d", dead.durability);
    assert_string_equal(line, "durability 65");
    printf("%s\n", line);
}

int main(void)
{
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_character_lives),
        cmocka_unit_test(test_character_dies),
    };

    return cmocka_run_group_tests(tests, NULL, NULL);
}
