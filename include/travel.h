#ifndef TRAVEL_H
#define TRAVEL_H

/* Seconds to walk a straight line. Coordinates are world yards.
 * speed is yards per second and must be greater than zero.
 * Map points on a parsed step stay percentages until bound to a spawn.
 */
double travel_seconds(double x0, double y0, double x1, double y1, double speed);

#endif
