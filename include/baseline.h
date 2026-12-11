#ifndef BASELINE_H
#define BASELINE_H

#include <stdio.h>

/* Speed is yards per second. The guide has no mob stats, so every pinned
 * kill uses this health and damage per second with kill_seconds. */
typedef struct BaselineClock {
    double speed;
    int health;
    int damage_per_second;
} BaselineClock;

/* Time pinned steps in guide order. A pin is a step with a zone.
 * The first pin has no inbound walk. Each later pin adds travel_seconds
 * from the previous pin. Map points are not converted to world yards.
 * A pinned kill also adds kill_seconds. Other kinds add no action time.
 * Prints "baseline <seconds>" and returns 0.
 * A missing guide file prints "no baseline" and returns 0.
 * Returns -1 if the clock or stream is unusable or the file cannot be parsed.
 */
int baseline_time(const char *path, const BaselineClock *clock, FILE *out);

/* Compare the pinned Zygor total with one generated step.
 * Prints three lines: zygor, generated, then shorter <name> or same.
 * Each clock is whole hours, whole minutes, and leftover seconds
 * with two digits after the decimal.
 * A missing guide prints "no baseline" and returns 0.
 * Returns -1 if the clock, stream, or generated time is unusable,
 * or the file cannot be parsed.
 */
int baseline_compare(const char *path, const BaselineClock *clock,
                     double generated, FILE *out);

#endif
