#include "quest.h"

#include <cmocka.h>
#include <stdio.h>

static void test_orders_783_before_7(void **state)
{
    /* 7 Kobold Camp Cleanup requires 783. 783 A Threat Within has none. */
    static const QuestRow rows[] = {
        {7, 783},
        {783, 0},
    };
    QuestEvent events[4];
    size_t n = 0;
    size_t i;
    int accept_783 = -1;
    int turnin_7 = -1;
    int first_783 = -1;
    int first_7 = -1;

    (void)state;
    assert_int_equal(quest_order(rows, 2, events, 4, &n), 0);
    assert_int_equal(n, 4);
    for (i = 0; i < n; i++) {
        if (events[i].id == 783 && first_783 < 0) {
            first_783 = (int)i;
        }
        if (events[i].id == 7 && first_7 < 0) {
            first_7 = (int)i;
        }
        if (events[i].id == 783 && events[i].action == QUEST_ACCEPT) {
            accept_783 = (int)i;
        }
        if (events[i].id == 7 && events[i].action == QUEST_TURNIN) {
            turnin_7 = (int)i;
        }
        if (events[i].action == QUEST_TURNIN) {
            size_t j;
            int saw_accept = 0;

            for (j = 0; j < i; j++) {
                if (events[j].id == events[i].id &&
                    events[j].action == QUEST_ACCEPT) {
                    saw_accept = 1;
                }
            }
            assert_int_equal(saw_accept, 1);
        }
    }
    assert_true(first_783 >= 0 && first_7 > first_783);
    assert_true(accept_783 >= 0 && turnin_7 > accept_783);
    printf("quest 783 before\n");
}

int main(void)
{
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_orders_783_before_7),
    };

    return cmocka_run_group_tests(tests, NULL, NULL);
}
