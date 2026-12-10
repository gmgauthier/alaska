/* SPDX-License-Identifier: Unlicense */

#pragma once

#include "layout.hpp"

#include <algorithm>
#include <cmath>

namespace alaska {

struct BounceSpot {
  double x = 0;
  double y = 0;
  bool gone = false;
  bool resting = false;
};

/* Card `index` leaves its foundation `index * 0.07` seconds in, falls, bounces once, and rests. */
inline BounceSpot bounce_spot(int index, double elapsed, double origin_x, double origin_y,
                              double floor_y, double table_w)
{
  BounceSpot spot;
  spot.x = origin_x;
  spot.y = origin_y;
  const double delay = index * 0.07;
  const double t = elapsed - delay;
  if (t <= 0)
    return spot;

  spot.gone = true;
  const double g = 1600.0;
  const double drop = std::max(0.0, floor_y - origin_y);
  const double t_fall = std::sqrt(2.0 * drop / g);
  const double rebound = g * t_fall * 0.42;
  const double t_up = rebound / g;
  if (t < t_fall) {
    spot.y = origin_y + 0.5 * g * t * t;
  } else if (t < t_fall + 2.0 * t_up) {
    const double tb = t - t_fall;
    spot.y = floor_y - (rebound * tb - 0.5 * g * tb * tb);
  } else {
    spot.y = floor_y;
    spot.resting = true;
  }

  const double spread = ((index % 9) - 4) * 20.0;
  const double slide = std::min(1.0, t / 0.85);
  spot.x = origin_x + spread * slide;
  const double limit = std::max(4.0, table_w - kCardW - 4.0);
  if (spot.x < 4.0)
    spot.x = 4.0;
  if (spot.x > limit)
    spot.x = limit;
  return spot;
}

inline bool bounce_finished(double elapsed)
{
  return elapsed > 51 * 0.07 + 3.0;
}

}  // namespace alaska
