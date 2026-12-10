#include "service.h"

#include <cmocka.h>
#include <stdio.h>

static void test_five_services(void **state)
{
    static const ServiceKind kinds[] = {
        SERVICE_VENDOR,
        SERVICE_TRAIN,
        SERVICE_REPAIR,
        SERVICE_AH,
        SERVICE_MAIL,
    };
    /* Each auction walk is (0,0) to (3,4) at speed 1. */
    const ServiceWalk walk = {0.0, 0.0, 3.0, 4.0, 1.0};
    Service services[5];
    char line[64];
    size_t i;

    (void)state;
    for (i = 0; i < 5; i++) {
        const ServiceWalk *to_auctioneer = NULL;
        const ServiceWalk *to_mailbox = NULL;

        if (kinds[i] == SERVICE_AH) {
            to_auctioneer = &walk;
            to_mailbox = &walk;
        }
        assert_int_equal(
            service_record(&services[i], kinds[i], to_auctioneer, to_mailbox),
            0);
        assert_int_equal(services[i].kind, kinds[i]);
    }
    assert_true(services[3].seconds > 9.99 && services[3].seconds < 10.01);
    assert_true(services[0].seconds == 0.0 && services[1].seconds == 0.0 &&
                services[2].seconds == 0.0 && services[4].seconds == 0.0);

    snprintf(line, sizeof line, "services %s %s %s %s %s",
             service_kind_name(services[0].kind),
             service_kind_name(services[1].kind),
             service_kind_name(services[2].kind),
             service_kind_name(services[3].kind),
             service_kind_name(services[4].kind));
    assert_string_equal(line, "services vendor train repair ah mail");
    printf("%s\n", line);
}

int main(void)
{
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_five_services),
    };

    return cmocka_run_group_tests(tests, NULL, NULL);
}
