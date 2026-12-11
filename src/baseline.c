#include "baseline.h"

#include "guide.h"
#include "kill.h"
#include "travel.h"

static int clock_ok(const BaselineClock *clock)
{
    return clock != NULL && clock->speed > 0.0 && clock->health >= 0 &&
           clock->damage_per_second > 0;
}

static int is_pinned(const GuideStep *step)
{
    return step->zone != NULL && step->zone[0] != '\0';
}

static int time_pins(const Guide *guide, const BaselineClock *clock, double *total)
{
    size_t i;
    int have = 0;
    double x = 0.0;
    double y = 0.0;
    double sum = 0.0;

    for (i = 0; i < guide->count; i++) {
        const GuideStep *step = &guide->steps[i];
        Kill kill;
        int seconds;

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
        seconds = kill_seconds(&kill);
        if (seconds < 0) {
            return -1;
        }
        sum += (double)seconds;
    }
    *total = sum;
    return 0;
}

int baseline_time(const char *path, const BaselineClock *clock, FILE *out)
{
    FILE *fp;
    Guide guide;
    double total = 0.0;

    if (!clock_ok(clock) || out == NULL) {
        return -1;
    }
    if (path == NULL) {
        return fprintf(out, "no baseline\n") < 0 ? -1 : 0;
    }
    fp = fopen(path, "r");
    if (fp == NULL) {
        return fprintf(out, "no baseline\n") < 0 ? -1 : 0;
    }
    fclose(fp);
    if (guide_parse_file(path, &guide) != 0) {
        return -1;
    }
    if (time_pins(&guide, clock, &total) != 0 ||
        fprintf(out, "baseline %.2f\n", total) < 0) {
        guide_free(&guide);
        return -1;
    }
    guide_free(&guide);
    return 0;
}
