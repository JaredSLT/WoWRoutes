#ifndef SERVICE_H
#define SERVICE_H

/* Vendor, train, repair, auction, and mail are one module. */
typedef enum ServiceKind {
    SERVICE_VENDOR,
    SERVICE_TRAIN,
    SERVICE_REPAIR,
    SERVICE_AH,
    SERVICE_MAIL
} ServiceKind;

typedef struct ServiceWalk {
    double x0;
    double y0;
    double x1;
    double y1;
    double speed;
} ServiceWalk;

typedef struct Service {
    ServiceKind kind;
    double seconds;
} Service;

const char *service_kind_name(ServiceKind kind);

/* Record one service. Vendor, train, repair, and mail have no walk.
 * An auction substitute adds the walk to the auctioneer and then the
 * walk to the mailbox. Both walks use travel_seconds. Those walk
 * pointers are required only for SERVICE_AH, and each speed must be
 * greater than zero. Returns 0 on success, -1 on error.
 */
int service_record(Service *out, ServiceKind kind,
                   const ServiceWalk *to_auctioneer,
                   const ServiceWalk *to_mailbox);

#endif
