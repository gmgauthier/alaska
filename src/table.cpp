/* SPDX-License-Identifier: Unlicense */

#include "table.hpp"

#include <cmath>

namespace alaska {
namespace {

constexpr int kCardW = 80;
constexpr int kCardH = 112;
constexpr int kGap = 14;
constexpr int kMargin = 16;
constexpr double kRadius = 6.0;

const char* kSuits[] = {"♥", "♦", "♣", "♠"};

struct Slot {
  double x;
  double y;
  double w;
  double h;
};

void rounded_rect(const Cairo::RefPtr<Cairo::Context>& cr, double x, double y, double w, double h,
                  double r)
{
  cr->begin_new_sub_path();
  cr->arc(x + w - r, y + r, r, -M_PI / 2.0, 0);
  cr->arc(x + w - r, y + h - r, r, 0, M_PI / 2.0);
  cr->arc(x + r, y + h - r, r, M_PI / 2.0, M_PI);
  cr->arc(x + r, y + r, r, M_PI, 3.0 * M_PI / 2.0);
  cr->close_path();
}

void stroke_frame(const Cairo::RefPtr<Cairo::Context>& cr, const Slot& slot)
{
  rounded_rect(cr, slot.x + 0.5, slot.y + 0.5, slot.w - 1.0, slot.h - 1.0, kRadius);
  cr->set_source_rgb(0.86, 0.95, 0.88);
  cr->set_line_width(1.5);
  cr->stroke();
}

void layout(int width, Slot& stock, Slot& waste, Slot foundations[4], Slot columns[7])
{
  const double top = kMargin;
  stock = {kMargin, top, kCardW, kCardH};
  waste = {kMargin + kCardW + kGap, top, kCardW, kCardH};

  const double row_w = 4.0 * kCardW + 3.0 * kGap;
  double fx = width - kMargin - row_w;
  const double min_fx = waste.x + waste.w + kGap * 2;
  if (fx < min_fx)
    fx = min_fx;
  for (int i = 0; i < 4; ++i) {
    foundations[i] = {fx + i * (kCardW + kGap), top, kCardW, kCardH};
  }

  const double y = top + kCardH + kGap + 8;
  const double span = width - 2.0 * kMargin - kCardW;
  const double step = span > 0 ? span / 6.0 : kCardW + kGap;
  for (int i = 0; i < 7; ++i)
    columns[i] = {kMargin + i * step, y, kCardW, kCardH};
}

}  // namespace

Table::Table()
{
  set_hexpand(true);
  set_vexpand(true);
  set_size_request(7 * kCardW + 6 * kGap + 2 * kMargin, kMargin * 2 + kCardH * 2 + kGap + 24);
  add_events(Gdk::BUTTON_PRESS_MASK);
}

void Table::deal()
{
  queue_draw();
}

bool Table::on_button_press_event(GdkEventButton* /*event*/)
{
  return true;
}

bool Table::on_draw(const Cairo::RefPtr<Cairo::Context>& cr)
{
  const int width = get_allocated_width();
  const int height = get_allocated_height();

  cr->set_source_rgb(0.059, 0.478, 0.220);
  cr->rectangle(0, 0, width, height);
  cr->fill();

  Slot stock;
  Slot waste;
  Slot foundations[4];
  Slot columns[7];
  layout(width, stock, waste, foundations, columns);

  stroke_frame(cr, stock);
  cr->set_source_rgb(0.86, 0.95, 0.88);
  cr->set_line_width(1.5);
  cr->arc(stock.x + stock.w / 2.0, stock.y + stock.h / 2.0, 16.0, 0, 2.0 * M_PI);
  cr->stroke();

  stroke_frame(cr, waste);
  for (const Slot& slot : foundations)
    stroke_frame(cr, slot);
  for (const Slot& slot : columns)
    stroke_frame(cr, slot);

  auto layout_text = create_pango_layout("");
  for (int i = 0; i < 4; ++i) {
    layout_text->set_markup(std::string("<span foreground='#08381c' size='18432'>") + kSuits[i] +
                            "</span>");
    int tw = 0;
    int th = 0;
    layout_text->get_pixel_size(tw, th);
    cr->move_to(foundations[i].x + (foundations[i].w - tw) / 2.0,
                foundations[i].y + (foundations[i].h - th) / 2.0);
    layout_text->show_in_cairo_context(cr);
  }

  return true;
}

}  // namespace alaska
