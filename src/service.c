#include "service.h"

#include "travel.h"

#include <stddef.h>

const char *service_kind_name(ServiceKind kind)
{
    switch (kind) {
    case SERVICE_VENDOR:
        return "vendor";
    case SERVICE_TRAIN:
        return "train";
    case SERVICE_REPAIR:
        return "repair";
    case SERVICE_AH:
        return "ah";
    case SERVICE_MAIL:
        return "mail";
    }
    return NULL;
}

static int walk_ok(const ServiceWalk *walk)
{
    return walk != NULL && walk->speed > 0.0;
}

int service_record(Service *out, ServiceKind kind,
                   const ServiceWalk *to_auctioneer,
                   const ServiceWalk *to_mailbox)
{
    if (out == NULL || service_kind_name(kind) == NULL) {
        return -1;
    }
    out->kind = kind;
    out->seconds = 0.0;
    if (kind != SERVICE_AH) {
        return 0;
    }
    if (!walk_ok(to_auctioneer) || !walk_ok(to_mailbox)) {
        return -1;
    }
    out->seconds = travel_seconds(to_auctioneer->x0, to_auctioneer->y0,
                                  to_auctioneer->x1, to_auctioneer->y1,
                                  to_auctioneer->speed);
    out->seconds += travel_seconds(to_mailbox->x0, to_mailbox->y0,
                                   to_mailbox->x1, to_mailbox->y1,
                                   to_mailbox->speed);
    return 0;
}
