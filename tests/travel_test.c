#include "travel.h"

#include <cmocka.h>
#include <stdio.h>

static void test_straight_walk(void **state)
{
    double seconds;
    char line[64];

    (void)state;
    seconds = travel_seconds(0.0, 0.0, 3.0, 4.0, 1.0);
    assert_true(seconds > 4.995 && seconds < 5.005);
    snprintf(line, sizeof line, "time %.2f", seconds);
    assert_string_equal(line, "time 5.00");
    printf("%s\n", line);
}

int main(void)
{
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_straight_walk),
    };

    return cmocka_run_group_tests(tests, NULL, NULL);
}
