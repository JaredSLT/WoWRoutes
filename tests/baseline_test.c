#include "baseline.h"

#include "guide.h"
#include "kill.h"
#include "travel.h"

#include <cmocka.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int near(double a, double b)
{
    double d = a - b;

    if (d < 0) {
        d = -d;
    }
    return d < 0.001;
}

static int is_pinned(const GuideStep *step)
{
    return step->zone != NULL && step->zone[0] != '\0';
}

/* Same clocks as baseline_time: walk between pins, then kill_seconds. */
static double pinned_total(const Guide *guide, const BaselineClock *clock)
{
    size_t i;
    int have = 0;
    double x = 0.0;
    double y = 0.0;
    double sum = 0.0;

    for (i = 0; i < guide->count; i++) {
        const GuideStep *step = &guide->steps[i];
        Kill kill;

        if (!is_pinned(step)) {
            continue;
        }
        if (have) {
            sum += travel_seconds(x, y, step->x, step->y, clock->speed);
        }
        have = 1;
        x = step->x;
        y = step->y;
        if (step->kind != GUIDE_KIND_KILL) {
            continue;
        }
        kill.mob_name = step->text;
        kill.guide_order = step->id;
        kill.health = clock->health;
        kill.damage_per_second = clock->damage_per_second;
        sum += (double)kill_seconds(&kill);
    }
    return sum;
}

static char *slurp(FILE *fp)
{
    long n;
    char *buf;

    assert_int_equal(fseek(fp, 0, SEEK_END), 0);
    n = ftell(fp);
    assert_true(n >= 0);
    rewind(fp);
    buf = malloc((size_t)n + 1);
    assert_non_null(buf);
    assert_int_equal(fread(buf, 1, (size_t)n, fp), (size_t)n);
    buf[n] = '\0';
    return buf;
}

static void test_sample_and_missing_guide(void **state)
{
    const char *sample = "ZygorWoWForeverAllianceGuide.lua";
    const char *missing = "tests/fixtures/no-such-guide.lua";
    BaselineClock clock;
    Guide guide;
    const GuideStep *found = NULL;
    size_t i;
    char expect[64];
    char *text;
    FILE *fp;
    double total;

    (void)state;
    clock.speed = 1.0;
    clock.health = 100;
    clock.damage_per_second = 25;

    assert_int_equal(guide_parse_file(sample, &guide), 0);
    for (i = 0; i < guide.count; i++) {
        const GuideStep *step = &guide.steps[i];

        if (step->id == 783 && step->kind == GUIDE_KIND_QUEST && is_pinned(step) &&
            strcmp(step->zone, "Elwynn Forest") == 0 && near(step->x, 48.17) &&
            near(step->y, 42.95)) {
            found = step;
            break;
        }
    }
    assert_non_null(found);
    total = pinned_total(&guide, &clock);
    assert_true(total > 0.0);
    guide_free(&guide);

    snprintf(expect, sizeof expect, "baseline %.2f\n", total);
    fp = tmpfile();
    assert_non_null(fp);
    assert_int_equal(baseline_time(sample, &clock, fp), 0);
    text = slurp(fp);
    fclose(fp);
    assert_string_equal(text, expect);
    printf("%s", text);
    free(text);

    fp = tmpfile();
    assert_non_null(fp);
    assert_int_equal(baseline_time(missing, &clock, fp), 0);
    text = slurp(fp);
    fclose(fp);
    assert_string_equal(text, "no baseline\n");
    printf("%s", text);
    free(text);
}

int main(void)
{
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_sample_and_missing_guide),
    };

    return cmocka_run_group_tests(tests, NULL, NULL);
}
