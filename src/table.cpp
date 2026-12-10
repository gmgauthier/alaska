/* SPDX-License-Identifier: Unlicense */

#include "table.hpp"

#include "layout.hpp"
#include "paths.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <random>
#include <string>

namespace alaska {
namespace {

constexpr double kRadius = 6.0;
constexpr double kFan = 18.0;
constexpr double kDownDy = 8.0;
constexpr double kFaceDy = 22.0;
constexpr double kMinFaceDy = 12.0;
constexpr double kDragSlop = 4.0;

const char* kSuits[] = {"♥", "♦", "♣", "♠"};

const char* suit_glyph(Suit suit)
{
  return kSuits[static_cast<int>(suit)];
}

std::string rank_text(Rank rank)
{
  static const char* kLabels[] = {"",  "A", "2", "3",  "4", "5", "6",
                                  "7", "8", "9", "10", "J", "Q", "K"};
  const int value = rank_value(rank);
  if (value < 1 || value > 13)
    return "?";
  return kLabels[value];
}

bool same_place(Place a, Place b)
{
  return a.where == b.where && a.index == b.index;
}

bool inside_card(double x, double y, double left, double top)
{
  return x >= left && y >= top && x < left + kCardW && y < top + kCardH;
}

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

bool force_one(guint state)
{
  return (state & GDK_CONTROL_MASK) != 0 && (state & GDK_MOD1_MASK) != 0 &&
         (state & GDK_SHIFT_MASK) != 0;
}

}  // namespace

Table::Table()
{
  set_hexpand(true);
  set_vexpand(true);
  set_size_request(7 * kCardW + 6 * kGap + 2 * kMargin, kMargin * 2 + kCardH * 2 + kGap + 24);
  add_events(Gdk::BUTTON_PRESS_MASK | Gdk::BUTTON_RELEASE_MASK | Gdk::POINTER_MOTION_MASK);
  load_back();
}

void Table::start(const Options& options, bool have_vegas, int vegas_score)
{
  if (have_vegas)
    game_.restore_vegas(vegas_score);
  game_.set_options(options, false);
  std::random_device rd;
  game_.deal(static_cast<std::uint32_t>(rd()));
  notify();
}

void Table::load_back()
{
  std::string path = find_data_file("backs/lcos.png");
  if (path.empty())
    path = find_data_file("brand/backs/lcos.png");
  if (path.empty())
    return;
  try {
    back_ = Cairo::ImageSurface::create_from_png(path);
  } catch (const std::exception& ex) {
    std::cerr << "alaska: card back: " << ex.what() << "\n";
  }
}

void Table::notify()
{
  queue_draw();
  changed_.emit();
}

void Table::end_drag()
{
  if (dragging_)
    remove_modal_grab();
  pressed_ = false;
  dragging_ = false;
}

void Table::deal()
{
  end_drag();
  std::random_device rd;
  game_.deal(static_cast<std::uint32_t>(rd()));
  notify();
}

void Table::undo()
{
  end_drag();
  if (game_.undo())
    notify();
}

void Table::tick()
{
  const int before = game_.seconds();
  game_.tick();
  if (game_.seconds() != before)
    notify();
}

void Table::apply_options(const Options& next)
{
  end_drag();
  game_.set_options(next);
  notify();
}

std::vector<Table::Drawn> Table::laid_out(int width, int height) const
{
  const TableLayout slots = place_slots(width);
  std::vector<Drawn> out;

  if (!game_.stock().empty()) {
    Drawn dealt;
    dealt.place = {Where::Stock, 0};
    dealt.index = static_cast<int>(game_.stock().size()) - 1;
    dealt.x = slots.stock.x;
    dealt.y = slots.stock.y;
    dealt.card = game_.stock().back();
    out.push_back(dealt);
  }

  const int waste_n = static_cast<int>(game_.waste().size());
  const int visible = std::max(0, std::min(game_.waste_visible(), waste_n));
  const int first = waste_n - visible;
  for (int i = first; i < waste_n; ++i) {
    Drawn dealt;
    dealt.place = {Where::Waste, 0};
    dealt.index = i;
    dealt.x = slots.waste.x + (i - first) * kFan;
    dealt.y = slots.waste.y;
    dealt.card = game_.waste()[static_cast<std::size_t>(i)];
    out.push_back(dealt);
  }

  for (int i = 0; i < 4; ++i) {
    if (game_.foundation(i).empty())
      continue;
    Drawn dealt;
    dealt.place = {Where::Foundation, i};
    dealt.index = static_cast<int>(game_.foundation(i).size()) - 1;
    dealt.x = slots.foundations[i].x;
    dealt.y = slots.foundations[i].y;
    dealt.card = game_.foundation(i).back();
    out.push_back(dealt);
  }

  for (int col = 0; col < 7; ++col) {
    const std::vector<Card>& pile = game_.column(col);
    const int n = static_cast<int>(pile.size());
    if (n == 0)
      continue;
    int hidden = 0;
    int open = 0;
    for (int i = 0; i < n - 1; ++i) {
      if (pile[static_cast<std::size_t>(i)].up)
        ++open;
      else
        ++hidden;
    }
    double face_dy = kFaceDy;
    const double need = hidden * kDownDy + open * face_dy + kCardH;
    const double room = static_cast<double>(height) - slots.columns[col].y - kMargin;
    if (open > 0 && need > room) {
      face_dy = (room - kCardH - hidden * kDownDy) / static_cast<double>(open);
      if (face_dy < kMinFaceDy)
        face_dy = kMinFaceDy;
    }
    double y = slots.columns[col].y;
    for (int i = 0; i < n; ++i) {
      Drawn dealt;
      dealt.place = {Where::Column, col};
      dealt.index = i;
      dealt.x = slots.columns[col].x;
      dealt.y = y;
      dealt.card = pile[static_cast<std::size_t>(i)];
      out.push_back(dealt);
      if (i + 1 < n)
        y += pile[static_cast<std::size_t>(i)].up ? face_dy : kDownDy;
    }
  }
  return out;
}

bool Table::drop_at(double x, double y, Place& dest) const
{
  const int width = get_allocated_width();
  const TableLayout slots = place_slots(width);
  if (y < slots.columns[0].y) {
    const double pad = kGap / 2.0;
    for (int i = 0; i < 4; ++i) {
      const Slot& slot = slots.foundations[i];
      if (x >= slot.x - pad && x < slot.x + slot.w + pad && y >= slot.y - pad &&
          y < slot.y + slot.h + pad) {
        dest = {Where::Foundation, i};
        return true;
      }
    }
    return false;
  }

  for (int i = 0; i < 7; ++i) {
    const double left = i == 0 ? 0.0 : (slots.columns[i - 1].x + slots.columns[i].x) / 2.0;
    const double right =
        i == 6 ? static_cast<double>(width) : (slots.columns[i].x + slots.columns[i + 1].x) / 2.0;
    if (x >= left && x < right) {
      dest = {Where::Column, i};
      return true;
    }
  }
  return false;
}

void Table::paint_card(const Cairo::RefPtr<Cairo::Context>& cr, double x, double y,
                       const Card& card)
{
  cr->save();
  rounded_rect(cr, x, y, kCardW, kCardH, kRadius);
  cr->clip();
  if (card.up) {
    cr->set_source_rgb(0.98, 0.98, 0.96);
    cr->paint();
  } else if (back_) {
    cr->save();
    cr->translate(x, y);
    const double sx = static_cast<double>(kCardW) / static_cast<double>(back_->get_width());
    const double sy = static_cast<double>(kCardH) / static_cast<double>(back_->get_height());
    cr->scale(sx, sy);
    cr->set_source(back_, 0, 0);
    cr->paint();
    cr->restore();
  } else {
    cr->set_source_rgb(0.0, 55.0 / 255.0, 230.0 / 255.0);
    cr->paint();
  }
  cr->restore();

  rounded_rect(cr, x + 0.5, y + 0.5, kCardW - 1.0, kCardH - 1.0, kRadius);
  cr->set_source_rgb(0.12, 0.18, 0.14);
  cr->set_line_width(1.0);
  cr->stroke();

  if (!card.up)
    return;

  const char* color = is_red(card.suit) ? "#c41220" : "#14181a";
  auto corner = create_pango_layout("");
  corner->set_markup(std::string("<span foreground='") + color + "' size='12288'><b>" +
                     rank_text(card.rank) + "</b></span>");
  cr->move_to(x + 6, y + 4);
  corner->show_in_cairo_context(cr);

  auto pip = create_pango_layout("");
  pip->set_markup(std::string("<span foreground='") + color + "' size='11264'>" +
                  suit_glyph(card.suit) + "</span>");
  int tw = 0;
  int th = 0;
  pip->get_pixel_size(tw, th);
  cr->move_to(x + 6, y + 20);
  pip->show_in_cairo_context(cr);

  auto center = create_pango_layout("");
  center->set_markup(std::string("<span foreground='") + color + "' size='28672'>" +
                     suit_glyph(card.suit) + "</span>");
  center->get_pixel_size(tw, th);
  cr->move_to(x + (kCardW - tw) / 2.0, y + (kCardH - th) / 2.0);
  center->show_in_cairo_context(cr);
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
  if (game_.stock().empty()) {
    cr->set_source_rgb(0.86, 0.95, 0.88);
    cr->set_line_width(1.5);
    cr->arc(slots.stock.x + slots.stock.w / 2.0, slots.stock.y + slots.stock.h / 2.0, 16.0, 0,
            2.0 * M_PI);
    cr->stroke();
  }
  stroke_frame(cr, slots.waste);
  for (const Slot& slot : slots.foundations)
    stroke_frame(cr, slot);
  for (const Slot& slot : slots.columns)
    stroke_frame(cr, slot);

  auto ghost = create_pango_layout("");
  for (int i = 0; i < 4; ++i) {
    if (!game_.foundation(i).empty())
      continue;
    ghost->set_markup(std::string("<span foreground='#08381c' size='18432'>") + kSuits[i] +
                      "</span>");
    int tw = 0;
    int th = 0;
    ghost->get_pixel_size(tw, th);
    cr->move_to(slots.foundations[i].x + (slots.foundations[i].w - tw) / 2.0,
                slots.foundations[i].y + (slots.foundations[i].h - th) / 2.0);
    ghost->show_in_cairo_context(cr);
  }

  const std::vector<Drawn> cards = laid_out(width, height);
  double lift_x = 0;
  double lift_y = 0;
  bool lifting = false;
  if (dragging_) {
    for (const Drawn& dealt : cards) {
      if (same_place(dealt.place, drag_from_) && dealt.index == drag_index_) {
        lift_x = pointer_x_ - grab_x_ - dealt.x;
        lift_y = pointer_y_ - grab_y_ - dealt.y;
        lifting = true;
        break;
      }
    }
  }

  auto held = [&](const Drawn& dealt) {
    return lifting && same_place(dealt.place, drag_from_) && dealt.index >= drag_index_;
  };
  for (const Drawn& dealt : cards) {
    if (held(dealt))
      continue;
    paint_card(cr, dealt.x, dealt.y, dealt.card);
  }
  if (lifting) {
    for (const Drawn& dealt : cards) {
      if (!held(dealt))
        continue;
      paint_card(cr, dealt.x + lift_x, dealt.y + lift_y, dealt.card);
    }
  }
  return true;
}

bool Table::on_button_press_event(GdkEventButton* event)
{
  if (event->button != 1 || game_.won())
    return true;

  const int width = get_allocated_width();
  const int height = get_allocated_height();
  const std::vector<Drawn> cards = laid_out(width, height);
  const TableLayout slots = place_slots(width);
  const bool stock_hit = inside_card(event->x, event->y, slots.stock.x, slots.stock.y);

  if (event->type == GDK_2BUTTON_PRESS) {
    end_drag();
    if (stock_hit) {
      game_.draw(force_one(event->state));
      notify();
      return true;
    }
    for (auto it = cards.rbegin(); it != cards.rend(); ++it) {
      if (!inside_card(event->x, event->y, it->x, it->y))
        continue;
      if (it->place.where == Where::Stock || !it->card.up)
        return true;
      game_.double_click(it->place, it->index);
      notify();
      return true;
    }
    return true;
  }

  for (auto it = cards.rbegin(); it != cards.rend(); ++it) {
    if (!inside_card(event->x, event->y, it->x, it->y))
      continue;
    if (it->place.where == Where::Stock)
      break;
    if (!it->card.up)
      return true;
    if (it->place.where == Where::Waste && it->index != static_cast<int>(game_.waste().size()) - 1)
      return true;
    pressed_ = true;
    dragging_ = false;
    drag_from_ = it->place;
    drag_index_ = it->index;
    press_x_ = event->x;
    press_y_ = event->y;
    grab_x_ = event->x - it->x;
    grab_y_ = event->y - it->y;
    pointer_x_ = event->x;
    pointer_y_ = event->y;
    return true;
  }

  if (stock_hit) {
    game_.draw(force_one(event->state));
    notify();
  }
  return true;
}

bool Table::on_button_release_event(GdkEventButton* event)
{
  if (event->button != 1 || !pressed_)
    return true;
  const bool moved = dragging_;
  const Place from = drag_from_;
  const int index = drag_index_;
  end_drag();
  if (!moved)
    return true;
  Place dest;
  if (drop_at(event->x, event->y, dest))
    game_.move(from, index, dest);
  notify();
  return true;
}

bool Table::on_motion_notify_event(GdkEventMotion* event)
{
  if (!pressed_ || game_.won())
    return true;
  pointer_x_ = event->x;
  pointer_y_ = event->y;
  if (!dragging_) {
    const double dx = pointer_x_ - press_x_;
    const double dy = pointer_y_ - press_y_;
    if (std::hypot(dx, dy) < kDragSlop)
      return true;
    dragging_ = true;
    add_modal_grab();
  }
  queue_draw();
  return true;
}

}  // namespace alaska
