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

/* 0 and *total set, 1 if the guide file is missing, -1 on error. */
static int measure(const char *path, const BaselineClock *clock, double *total)
{
    FILE *fp;
    Guide guide;

    if (!clock_ok(clock) || total == NULL) {
        return -1;
    }
    if (path == NULL) {
        return 1;
    }
    fp = fopen(path, "r");
    if (fp == NULL) {
        return 1;
    }
    fclose(fp);
    if (guide_parse_file(path, &guide) != 0) {
        return -1;
    }
    if (time_pins(&guide, clock, total) != 0) {
        guide_free(&guide);
        return -1;
    }
    guide_free(&guide);
    return 0;
}

static int print_clock(FILE *out, const char *label, double seconds)
{
    double rest;
    long hours;
    int minutes;

    if (seconds < 0.0) {
        return -1;
    }
    hours = (long)(seconds / 3600.0);
    rest = seconds - (double)hours * 3600.0;
    minutes = (int)(rest / 60.0);
    rest -= (double)minutes * 60.0;
    if (fprintf(out, "%s %ld hours %d minutes %.2f seconds\n", label, hours,
                minutes, rest) < 0) {
        return -1;
    }
    return 0;
}

int baseline_time(const char *path, const BaselineClock *clock, FILE *out)
{
    double total = 0.0;
    int rc;

    if (out == NULL) {
        return -1;
    }
    rc = measure(path, clock, &total);
    if (rc < 0) {
        return -1;
    }
    if (rc > 0) {
        return fprintf(out, "no baseline\n") < 0 ? -1 : 0;
    }
    return fprintf(out, "baseline %.2f\n", total) < 0 ? -1 : 0;
}

int baseline_compare(const char *path, const BaselineClock *clock,
                     double generated, FILE *out)
{
    double zygor = 0.0;
    int rc;
    const char *shorter;
    double diff;

    if (out == NULL || generated < 0.0) {
        return -1;
    }
    rc = measure(path, clock, &zygor);
    if (rc < 0) {
        return -1;
    }
    if (rc > 0) {
        return fprintf(out, "no baseline\n") < 0 ? -1 : 0;
    }
    if (print_clock(out, "zygor", zygor) != 0 ||
        print_clock(out, "generated", generated) != 0) {
        return -1;
    }
    if (zygor == generated) {
        return fprintf(out, "same 0 hours 0 minutes 0.00 seconds\n") < 0 ? -1
                                                                         : 0;
    }
    if (zygor < generated) {
        shorter = "shorter zygor";
        diff = generated - zygor;
    } else {
        shorter = "shorter generated";
        diff = zygor - generated;
    }
    return print_clock(out, shorter, diff);
}
