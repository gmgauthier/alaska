/* SPDX-License-Identifier: Unlicense */

#include "layout.hpp"
#include "check.hpp"

#include <cmath>

namespace {

bool near(double a, double b)
{
  return std::fabs(a - b) < 0.001;
}

}  // namespace

int main()
{
  using alaska::kCardH;
  using alaska::kCardW;
  using alaska::kGap;
  using alaska::kMargin;

  const alaska::TableLayout wide = alaska::place_slots(760);

  CHECK(near(wide.stock.w, kCardW));
  CHECK(near(wide.stock.h, kCardH));
  CHECK(near(wide.waste.w, kCardW));
  CHECK(near(wide.waste.h, kCardH));
  CHECK(near(wide.stock.x, kMargin));
  CHECK(near(wide.stock.y, kMargin));
  CHECK(near(wide.waste.x, kMargin + kCardW + kGap));
  CHECK(near(wide.waste.y, kMargin));
  CHECK(wide.stock.x + wide.stock.w + kGap <= wide.waste.x + 0.001);

  CHECK(near(wide.foundations[0].x, 382));
  CHECK(near(wide.foundations[1].x, 476));
  CHECK(near(wide.foundations[2].x, 570));
  CHECK(near(wide.foundations[3].x, 664));
  CHECK(near(wide.foundations[3].x + kCardW, 744));
  for (int i = 0; i < 4; ++i) {
    CHECK(near(wide.foundations[i].y, kMargin));
    CHECK(near(wide.foundations[i].w, kCardW));
    CHECK(near(wide.foundations[i].h, kCardH));
    CHECK(wide.foundations[i].x + 0.001 >= wide.waste.x + wide.waste.w + 2.0 * kGap);
  }
  CHECK(wide.foundations[0].x + kCardW <= wide.foundations[1].x + 0.001);

  const double column_y = kMargin + kCardH + kGap + 8;
  for (int i = 0; i < 7; ++i) {
    CHECK(near(wide.columns[i].x, kMargin + i * 108.0));
    CHECK(near(wide.columns[i].y, column_y));
    CHECK(near(wide.columns[i].w, kCardW));
    CHECK(near(wide.columns[i].h, kCardH));
  }
  CHECK(near(wide.columns[6].x + kCardW, 744));
  CHECK(wide.columns[6].x > wide.columns[0].x);

  const alaska::TableLayout narrow = alaska::place_slots(400);
  CHECK(narrow.foundations[0].x + 0.001 >= narrow.waste.x + narrow.waste.w + 2.0 * kGap);
  CHECK(narrow.stock.x + narrow.stock.w + kGap <= narrow.waste.x + 0.001);
  for (int i = 0; i < 7; ++i)
    CHECK(near(narrow.columns[i].w, kCardW));

  return suite_test::done("m0-layout");
}
