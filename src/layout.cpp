/* SPDX-License-Identifier: Unlicense */

#include "layout.hpp"

namespace alaska {

TableLayout place_slots(int width)
{
  TableLayout out;
  const double top = kMargin;
  out.stock = {kMargin, top, kCardW, kCardH};
  out.waste = {kMargin + kCardW + kGap, top, kCardW, kCardH};

  const double row_w = 4.0 * kCardW + 3.0 * kGap;
  double fx = width - kMargin - row_w;
  const double min_fx = out.waste.x + out.waste.w + kGap * 2;
  if (fx < min_fx)
    fx = min_fx;
  for (int i = 0; i < 4; ++i)
    out.foundations[i] = {fx + i * (kCardW + kGap), top, kCardW, kCardH};

  const double y = top + kCardH + kGap + 8;
  const double span = width - 2.0 * kMargin - kCardW;
  const double step = span > 0 ? span / 6.0 : static_cast<double>(kCardW + kGap);
  for (int i = 0; i < 7; ++i)
    out.columns[i] = {kMargin + i * step, y, kCardW, kCardH};
  return out;
}

}  // namespace alaska
