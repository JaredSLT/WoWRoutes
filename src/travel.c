#include "travel.h"

/* CMake does not link libm, so this is hypot without a libcall. */
static double straight_yards(double dx, double dy)
{
    double sum = dx * dx + dy * dy;
    double guess;
    int i;

    if (sum == 0.0) {
        return 0.0;
    }
    guess = sum;
    for (i = 0; i < 32; i++) {
        guess = 0.5 * (guess + sum / guess);
    }
    return guess;
}

double travel_seconds(double x0, double y0, double x1, double y1, double speed)
{
    return straight_yards(x1 - x0, y1 - y0) / speed;
}
