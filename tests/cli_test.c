#include <cmocka.h>

static void test_compiles(void **state)
{
    (void)state;
}

int main(void)
{
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_compiles),
    };

    return cmocka_run_group_tests(tests, NULL, NULL);
}
