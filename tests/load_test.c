#include "load.h"

#include <cmocka.h>
#include <stdio.h>
#include <string.h>

static const LoadTable *creatures(const LoadSet *set)
{
    return load_find_table(set, "creature_template");
}

static void expect_column(const LoadSet *set, const char *column)
{
    const LoadTable *table = creatures(set);

    assert_non_null(table);
    assert_true(table->row_count > 0);
    assert_true(load_find_column(table, column) >= 0);
}

static void expect_no_column(const LoadSet *set, const char *column)
{
    const LoadTable *table = creatures(set);

    assert_non_null(table);
    assert_int_equal(load_find_column(table, column), -1);
}

static void expect_xp_rows(const LoadSet *set, const char *level, const char *xp_col)
{
    const LoadTable *xp = load_find_table(set, "player_xp_for_level");

    assert_non_null(xp);
    assert_true(xp->row_count > 0);
    assert_true(load_find_column(xp, level) >= 0);
    assert_true(load_find_column(xp, xp_col) >= 0);
    assert_null(load_xp_report(set));
}

static void expect_xp_header_only(const LoadSet *set)
{
    const LoadTable *xp = load_find_table(set, "player_xp_for_level");

    assert_non_null(xp);
    assert_int_equal(xp->row_count, 0);
    assert_true(load_find_column(xp, "Level") >= 0);
    assert_true(load_find_column(xp, "Experience") >= 0);
    assert_string_equal(load_xp_report(set), "no xp table");
}

static void expect_xp_missing(const LoadSet *set)
{
    assert_null(load_find_table(set, "player_xp_for_level"));
    assert_string_equal(load_xp_report(set), "no xp table");
}

static void test_excerpts(void **state)
{
    static const char *rulesets[] = {
        "alpha", "vanilla", "tbc", "wotlk", "cata", "mop", "wod",
        "legion", "bfa", "shadowlands", "dragonflight", "warwithin",
        "midnight"
    };
    LoadSet sets[sizeof rulesets / sizeof rulesets[0]];
    const LoadTable *vanilla_creatures;
    const char *name = NULL;
    const char *health = NULL;
    const char *xp;
    size_t i;
    size_t row;

    (void)state;
    for (i = 0; i < sizeof rulesets / sizeof rulesets[0]; i++) {
        char path[128];

        snprintf(path, sizeof path, "tests/fixtures/%s", rulesets[i]);
        assert_int_equal(load_directory(path, &sets[i]), 0);
    }

    expect_column(&sets[0], "level_min");
    expect_no_column(&sets[0], "MinLevelHealth");
    expect_xp_missing(&sets[0]);

    expect_column(&sets[1], "MinLevelHealth");
    expect_xp_rows(&sets[1], "lvl", "xp_for_next_level");

    expect_column(&sets[2], "MinLevelHealth");
    expect_xp_rows(&sets[2], "lvl", "xp_for_next_level");

    expect_column(&sets[3], "HealthModifier");
    expect_no_column(&sets[3], "MinLevelHealth");
    expect_xp_rows(&sets[3], "Level", "Experience");

    expect_column(&sets[4], "HealthScalingExpansion");
    expect_xp_rows(&sets[4], "Level", "Experience");

    expect_column(&sets[5], "Health_mod");
    expect_no_column(&sets[5], "femaleName");
    expect_xp_rows(&sets[5], "lvl", "xp_for_next_level");

    expect_column(&sets[6], "Health_mod");
    expect_column(&sets[6], "femaleName");
    expect_xp_missing(&sets[6]);

    expect_column(&sets[7], "HealthModifierExtra");
    expect_xp_header_only(&sets[7]);
    expect_xp_header_only(&sets[8]);
    expect_column(&sets[8], "HealthScalingExpansion");

    expect_column(&sets[9], "HealthScalingExpansion");
    expect_xp_header_only(&sets[9]);

    expect_column(&sets[10], "femaleName");
    expect_no_column(&sets[10], "minlevel");
    expect_xp_header_only(&sets[10]);
    expect_no_column(&sets[11], "minlevel");
    expect_column(&sets[11], "RegenHealth");
    expect_xp_header_only(&sets[11]);
    expect_no_column(&sets[12], "minlevel");
    expect_column(&sets[12], "femaleName");
    expect_xp_header_only(&sets[12]);

    vanilla_creatures = creatures(&sets[1]);
    assert_non_null(vanilla_creatures);
    for (row = 0; row < vanilla_creatures->row_count; row++) {
        const char *entry = load_cell(vanilla_creatures, row, "Entry");

        if (entry && strcmp(entry, "6") == 0) {
            name = load_cell(vanilla_creatures, row, "Name");
            health = load_cell(vanilla_creatures, row, "MinLevelHealth");
            assert_string_equal(load_cell(vanilla_creatures, row, "MinLevel"), "1");
            assert_string_equal(load_cell(vanilla_creatures, row, "MaxLevel"), "2");
            assert_string_equal(load_cell(vanilla_creatures, row, "SubName"), "");
            break;
        }
    }
    assert_non_null(name);
    assert_string_equal(name, "Kobold Vermin");
    assert_string_equal(health, "42");
    xp = load_xp_report(&sets[12]);
    assert_string_equal(xp, "no xp table");
    printf("%s %s %s\n", name, health, xp);

    for (i = 0; i < sizeof rulesets / sizeof rulesets[0]; i++) {
        load_set_free(&sets[i]);
    }
}

int main(void)
{
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_excerpts),
    };

    return cmocka_run_group_tests(tests, NULL, NULL);
}
