/* SPDX-License-Identifier: Unlicense */

#pragma once

namespace alaska {

constexpr int kCardW = 80;
constexpr int kCardH = 112;
constexpr int kGap = 14;
constexpr int kMargin = 16;

struct Slot {
  double x;
  double y;
  double w;
  double h;
};

struct TableLayout {
  Slot stock;
  Slot waste;
  Slot foundations[4];
  Slot columns[7];
};

TableLayout place_slots(int width);

}  // namespace alaska
