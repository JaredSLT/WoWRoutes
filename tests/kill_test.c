#include "kill.h"

#include <cmocka.h>
#include <stdio.h>

static void test_kill_time(void **state)
{
    Kill kill;
    int seconds;
    char line[32];

    (void)state;
    kill.mob_name = "Kobold Vermin";
    kill.guide_order = 12;
    kill.health = 100;
    kill.damage_per_second = 25;

    seconds = kill_seconds(&kill);
    assert_int_equal(seconds, 4);
    assert_string_equal(kill.mob_name, "Kobold Vermin");
    assert_int_equal(kill.guide_order, 12);

    snprintf(line, sizeof line, "kill %ds", seconds);
    assert_string_equal(line, "kill 4s");
    printf("%s\n", line);
}

int main(void)
{
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_kill_time),
    };

    return cmocka_run_group_tests(tests, NULL, NULL);
}
