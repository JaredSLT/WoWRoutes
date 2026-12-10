#include "guide.h"

#include <cmocka.h>
#include <stdio.h>
#include <string.h>

static int near(double a, double b)
{
    double d = a - b;

    if (d < 0) {
        d = -d;
    }
    return d < 0.001;
}

static void test_pinned_step(void **state)
{
    Guide guide;
    const GuideStep *found = NULL;
    size_t i;
    char line[256];

    (void)state;
    assert_int_equal(guide_parse_file("ZygorWoWForeverAllianceGuide.lua", &guide), 0);
    for (i = 0; i < guide.count; i++) {
        const GuideStep *step = &guide.steps[i];

        if (step->id == 783 && step->kind == GUIDE_KIND_QUEST &&
            step->zone != NULL && strcmp(step->zone, "Elwynn Forest") == 0 &&
            near(step->x, 48.17) && near(step->y, 42.95)) {
            found = step;
            break;
        }
    }
    assert_non_null(found);
    snprintf(line, sizeof line, "step %d %s %s %.2f %.2f", found->id,
             guide_kind_name(found->kind), found->zone, found->x, found->y);
    assert_string_equal(line, "step 783 quest Elwynn Forest 48.17 42.95");
    printf("%s\n", line);
    guide_free(&guide);
}

int main(void)
{
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_pinned_step),
    };

    return cmocka_run_group_tests(tests, NULL, NULL);
}
