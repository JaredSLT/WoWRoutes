#ifndef GUIDE_H
#define GUIDE_H

#include <stddef.h>

typedef enum GuideKind {
    GUIDE_KIND_QUEST,
    GUIDE_KIND_KILL,
    GUIDE_KIND_TRAIN,
    GUIDE_KIND_VENDOR,
    GUIDE_KIND_REPAIR,
    GUIDE_KIND_AH,
    GUIDE_KIND_MAIL,
    GUIDE_KIND_TRAVEL
} GuideKind;

typedef struct GuideStep {
    int id;
    char *text;
    double x;
    double y;
    char *zone;
    GuideKind kind;
} GuideStep;

typedef struct Guide {
    GuideStep *steps;
    size_t count;
} Guide;

/* Parse a Zygor guide file. Returns 0 on success, -1 on error. */
int guide_parse_file(const char *path, Guide *guide);

void guide_free(Guide *guide);

const char *guide_kind_name(GuideKind kind);

#endif
