/* SPDX-License-Identifier: Unlicense */

#pragma once

#include <cmath>

namespace alaska {

/* 0 LCOS seal. 1 ice, 2 salmon, 3 birch, 4 compass, 5 peaks, 6 lantern, 7 spruce.
   Those eight sit still. 8 ranger and 9 aurora keep moving while Timed game is on.
   10 Denali and 11 a hand of cards each play one short gag on a timer. */

inline bool back_animates(int back)
{
  return back >= 8 && back <= 11;
}

inline bool back_continuous(int back)
{
  return back == 8 || back == 9;
}

/* -1 is the resting picture. 0..1 is the gag, from its start through its end. */
inline double gag_unit(double seconds, double period, double length)
{
  if (!(period > 0) || !(length > 0))
    return -1;
  double at = std::fmod(seconds, period);
  if (at < 0)
    at += period;
  if (at >= length)
    return -1;
  return at / length;
}

}  // namespace alaska
