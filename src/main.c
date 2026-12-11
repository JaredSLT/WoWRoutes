#define _POSIX_C_SOURCE 200809L

#include "account.h"
#include "baseline.h"
#include "load.h"
#include "search.h"

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ROUTE_PATH "route.txt"
/* One greedy step, not a full route. */
#define MOB_CAP 64

static void print_help(void)
{
    fputs(
        "Usage: wowroutes [options]\n"
        "\n"
        "Run one goal for a race and class. mysqldump --tab output and\n"
        "extracted Zygor guides stay in WOWROUTES_DATA and are not committed.\n"
        "\n"
        "  --data DIR         Data directory. Overrides WOWROUTES_DATA.\n"
        "  --ruleset NAME     Ruleset subdirectory under the data directory.\n"
        "  --race RACE        Character race.\n"
        "  --class CLASS      Character class.\n"
        "  --level N          Level goal.\n"
        "  --rep FACTION      Reputation goal.\n"
        "  --zone ZONE        Zone goal.\n"
        "  --mount MOUNT      Mount goal.\n"
        "  --profession NAME  Profession goal.\n"
        "  --completionist    Plan characters for race or class gates.\n"
        "  --guide PATH       Compare a Zygor guide with the greedy step.\n"
        "  --help             Print this help, including WOWROUTES_DATA.\n"
        "\n"
        "Set WOWROUTES_DATA, or pass --data. --data overrides WOWROUTES_DATA.\n"
        "A greedy step is written to route.txt.\n"
        "With --guide, the printed clocks are hours, minutes, and seconds.\n",
        stdout);
}

static int text_ok(const char *s)
{
    return s != NULL && s[0] != '\0';
}

static int take_value(int argc, char **argv, int *index, const char **out)
{
    if (*index + 1 >= argc || !text_ok(argv[*index + 1])) {
        return -1;
    }
    *out = argv[++(*index)];
    return 0;
}

static int parse_level(const char *text, int *level)
{
    char *end;
    long value;

    errno = 0;
    value = strtol(text, &end, 10);
    if (end == text || *end != '\0' || errno == ERANGE || value <= 0 ||
        value > 10000) {
        return -1;
    }
    *level = (int)value;
    return 0;
}

static int cell_int(const LoadTable *table, size_t row, const char *column,
                    int fallback)
{
    const char *text = load_cell(table, row, column);
    char *end;
    long value;

    if (!text_ok(text)) {
        return fallback;
    }
    errno = 0;
    value = strtol(text, &end, 10);
    if (end == text || errno == ERANGE || value > 2147483647L || value < 0) {
        return fallback;
    }
    return (int)value;
}

static double cell_double(const LoadTable *table, size_t row, const char *column,
                          double fallback)
{
    const char *text = load_cell(table, row, column);
    char *end;
    double value;

    if (!text_ok(text)) {
        return fallback;
    }
    value = strtod(text, &end);
    if (end == text) {
        return fallback;
    }
    return value;
}

static const char *mob_name(const LoadTable *table, size_t row)
{
    const char *name = load_cell(table, row, "Name");

    if (!text_ok(name)) {
        name = load_cell(table, row, "name");
    }
    return text_ok(name) ? name : NULL;
}

/* creature_template has no zone column. The goal zone, or World, labels the step. */
static int fill_mobs(const LoadSet *rules, const char *zone, SearchMob *mobs,
                     size_t *count)
{
    const LoadTable *table = load_find_table(rules, "creature_template");
    size_t row;
    size_t n = 0;

    *count = 0;
    if (table == NULL) {
        return -1;
    }
    for (row = 0; row < table->row_count && n < MOB_CAP; row++) {
        const char *name = mob_name(table, row);
        int health;
        int id;

        if (name == NULL) {
            continue;
        }
        id = cell_int(table, row, "Entry", -1);
        if (id < 0) {
            id = cell_int(table, row, "entry", 1);
        }
        health = cell_int(table, row, "MinLevelHealth", 0);
        if (health <= 0) {
            health = cell_int(table, row, "HealthModifier", 0);
        }
        if (health <= 0) {
            health = 40;
        }
        mobs[n].name = name;
        mobs[n].id = id;
        mobs[n].x = cell_double(table, row, "position_x", 0.0);
        mobs[n].y = cell_double(table, row, "position_y", 0.0);
        mobs[n].zone = zone;
        mobs[n].health = health;
        mobs[n].damage_per_second = 10;
        n++;
    }
    *count = n;
    return n > 0 ? 0 : -1;
}

static int resolve_dir(const char *data, const char *ruleset, char *out,
                       size_t cap)
{
    int n;

    if (ruleset == NULL) {
        n = snprintf(out, cap, "%s", data);
    } else {
        n = snprintf(out, cap, "%s/%s", data, ruleset);
    }
    if (n < 0 || (size_t)n >= cap) {
        return -1;
    }
    return 0;
}

int main(int argc, char **argv)
{
    const char *data_flag = NULL;
    const char *ruleset = NULL;
    const char *race = NULL;
    const char *class_name = NULL;
    const char *rep = NULL;
    const char *zone = NULL;
    const char *mount = NULL;
    const char *profession = NULL;
    const char *guide = NULL;
    const char *data;
    int level = 0;
    int completionist = 0;
    int help = 0;
    int i;

    for (i = 1; i < argc; i++) {
        const char *arg = argv[i];

        if (strcmp(arg, "--help") == 0) {
            help = 1;
        } else if (strcmp(arg, "--completionist") == 0) {
            completionist = 1;
        } else if (strcmp(arg, "--data") == 0) {
            if (take_value(argc, argv, &i, &data_flag) != 0) {
                fprintf(stderr, "missing value for --data\n");
                return 2;
            }
        } else if (strcmp(arg, "--ruleset") == 0) {
            if (take_value(argc, argv, &i, &ruleset) != 0) {
                fprintf(stderr, "missing value for --ruleset\n");
                return 2;
            }
        } else if (strcmp(arg, "--race") == 0) {
            if (take_value(argc, argv, &i, &race) != 0) {
                fprintf(stderr, "missing value for --race\n");
                return 2;
            }
        } else if (strcmp(arg, "--class") == 0) {
            if (take_value(argc, argv, &i, &class_name) != 0) {
                fprintf(stderr, "missing value for --class\n");
                return 2;
            }
        } else if (strcmp(arg, "--level") == 0) {
            const char *text = NULL;

            if (take_value(argc, argv, &i, &text) != 0 ||
                parse_level(text, &level) != 0) {
                fprintf(stderr, "missing or bad value for --level\n");
                return 2;
            }
        } else if (strcmp(arg, "--rep") == 0) {
            if (take_value(argc, argv, &i, &rep) != 0) {
                fprintf(stderr, "missing value for --rep\n");
                return 2;
            }
        } else if (strcmp(arg, "--zone") == 0) {
            if (take_value(argc, argv, &i, &zone) != 0) {
                fprintf(stderr, "missing value for --zone\n");
                return 2;
            }
        } else if (strcmp(arg, "--mount") == 0) {
            if (take_value(argc, argv, &i, &mount) != 0) {
                fprintf(stderr, "missing value for --mount\n");
                return 2;
            }
        } else if (strcmp(arg, "--profession") == 0) {
            if (take_value(argc, argv, &i, &profession) != 0) {
                fprintf(stderr, "missing value for --profession\n");
                return 2;
            }
        } else if (strcmp(arg, "--guide") == 0) {
            if (take_value(argc, argv, &i, &guide) != 0) {
                fprintf(stderr, "missing value for --guide\n");
                return 2;
            }
        } else {
            fprintf(stderr, "unknown argument %s\n", arg);
            return 2;
        }
    }

    if (help) {
        print_help();
        return 0;
    }

    if (!text_ok(race) || !text_ok(class_name)) {
        fprintf(stderr, "a goal needs --race and --class\n");
        return 2;
    }

    {
        SearchGoal goal;
        AccountCharacter start;
        AccountNeed needs[3];
        size_t need_count = 0;
        int wants = 0;

        memset(&goal, 0, sizeof goal);
        memset(needs, 0, sizeof needs);
        goal.race = race;
        goal.class_name = class_name;
        if (level > 0) {
            goal.wants |= SEARCH_WANT_LEVEL;
            goal.level = level;
            wants = 1;
        }
        if (text_ok(rep)) {
            goal.wants |= SEARCH_WANT_REPUTATION;
            goal.reputation = rep;
            needs[need_count].kind = ACCOUNT_NEED_REPUTATION;
            needs[need_count].label = rep;
            need_count++;
            wants = 1;
        }
        if (text_ok(zone)) {
            goal.wants |= SEARCH_WANT_ZONE;
            goal.zone = zone;
            wants = 1;
        }
        if (text_ok(mount)) {
            goal.wants |= SEARCH_WANT_MOUNT;
            goal.mount = mount;
            needs[need_count].kind = ACCOUNT_NEED_MOUNT;
            needs[need_count].label = mount;
            need_count++;
            wants = 1;
        }
        if (text_ok(profession)) {
            goal.wants |= SEARCH_WANT_PROFESSION;
            goal.profession = profession;
            needs[need_count].kind = ACCOUNT_NEED_PROFESSION;
            needs[need_count].label = profession;
            need_count++;
            wants = 1;
        }
        if (!wants && !completionist) {
            fprintf(stderr, "name a goal, or pass --completionist\n");
            return 2;
        }

        data = text_ok(data_flag) ? data_flag : getenv("WOWROUTES_DATA");
        if (!text_ok(data)) {
            fprintf(stderr, "set WOWROUTES_DATA or pass --data\n");
            return 1;
        }

        {
            char load_dir[PATH_MAX];
            LoadSet rules;
            SearchMob mobs[MOB_CAP];
            SearchWorld world;
            SearchResult result;
            AccountPlan plan;
            const char *mob_zone = text_ok(zone) ? zone : "World";
            int failed = 0;

            if (resolve_dir(data, ruleset, load_dir, sizeof load_dir) != 0) {
                fprintf(stderr, "data path is too long\n");
                return 1;
            }
            memset(&rules, 0, sizeof rules);
            if (load_directory(load_dir, &rules) != 0) {
                fprintf(stderr, "cannot read %s\n", load_dir);
                return 1;
            }
            memset(&world, 0, sizeof world);
            world.speed = 7.0;
            world.health = 100;
            world.mana = 100;
            world.durability = 100;
            world.rules = &rules;
            if (fill_mobs(&rules, mob_zone, mobs, &world.mob_count) != 0) {
                fprintf(stderr, "creature_template has no usable rows\n");
                load_set_free(&rules);
                return 1;
            }
            world.mobs = mobs;

            start.race = race;
            start.class_name = class_name;
            if (wants) {
                memset(&result, 0, sizeof result);
                if (search_greedy(&goal, &world, ROUTE_PATH, &result) != 0) {
                    fprintf(stderr, "search failed\n");
                    failed = 1;
                } else {
                    if (text_ok(guide)) {
                        BaselineClock clock;

                        clock.speed = world.speed;
                        clock.health = world.health;
                        clock.damage_per_second = 10;
                        if (baseline_compare(guide, &clock, result.seconds,
                                             stdout) != 0) {
                            fprintf(stderr, "guide compare failed\n");
                            failed = 1;
                        }
                    }
                    if (result.chosen != NULL) {
                        printf("chosen %s\n", result.chosen);
                    }
                }
            }
            if (completionist) {
                memset(&plan, 0, sizeof plan);
                if (account_plan(&start, need_count ? needs : NULL, need_count,
                                 &world, ROUTE_PATH, &plan) != 0) {
                    fprintf(stderr, "account plan failed\n");
                    failed = 1;
                } else {
                    printf("characters %zu\n", plan.count);
                }
            }
            load_set_free(&rules);
            if (failed) {
                return 1;
            }
        }
    }

    printf("route %s\n", ROUTE_PATH);
    return 0;
}
