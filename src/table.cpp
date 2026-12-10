/* SPDX-License-Identifier: Unlicense */

#include "table.hpp"

#include "layout.hpp"

#include <cmath>

namespace alaska {
namespace {

constexpr double kRadius = 6.0;

const char* kSuits[] = {"♥", "♦", "♣", "♠"};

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

  const TableLayout slots = place_slots(width);

  stroke_frame(cr, slots.stock);
  cr->set_source_rgb(0.86, 0.95, 0.88);
  cr->set_line_width(1.5);
  cr->arc(slots.stock.x + slots.stock.w / 2.0, slots.stock.y + slots.stock.h / 2.0, 16.0, 0,
          2.0 * M_PI);
  cr->stroke();

  stroke_frame(cr, slots.waste);
  for (const Slot& slot : slots.foundations)
    stroke_frame(cr, slot);
  for (const Slot& slot : slots.columns)
    stroke_frame(cr, slot);

  auto layout_text = create_pango_layout("");
  for (int i = 0; i < 4; ++i) {
    layout_text->set_markup(std::string("<span foreground='#08381c' size='18432'>") + kSuits[i] +
                            "</span>");
    int tw = 0;
    int th = 0;
    layout_text->get_pixel_size(tw, th);
    cr->move_to(slots.foundations[i].x + (slots.foundations[i].w - tw) / 2.0,
                slots.foundations[i].y + (slots.foundations[i].h - th) / 2.0);
    layout_text->show_in_cairo_context(cr);
  }

  return true;
}

}  // namespace alaska
