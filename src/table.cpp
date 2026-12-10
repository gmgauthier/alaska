/* SPDX-License-Identifier: Unlicense */

#include "table.hpp"

#include "backs.hpp"
#include "bounce.hpp"
#include "card_back.hpp"
#include "layout.hpp"

#include <algorithm>
#include <cmath>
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
constexpr int kPiles = 13;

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

void paint_outline(const Cairo::RefPtr<Cairo::Context>& cr, double x, double y)
{
  rounded_rect(cr, x, y, kCardW, kCardH, kRadius);
  cr->set_source_rgba(0.90, 0.96, 0.92, 0.28);
  cr->fill_preserve();
  cr->set_source_rgb(0.93, 0.98, 0.95);
  cr->set_line_width(2.0);
  cr->stroke();
}

void stroke_mark(const Cairo::RefPtr<Cairo::Context>& cr, double x, double y, bool gold)
{
  rounded_rect(cr, x - 3, y - 3, kCardW + 6, kCardH + 6, kRadius + 2);
  if (gold)
    cr->set_source_rgb(0.98, 0.86, 0.28);
  else
    cr->set_source_rgb(0.89, 0.93, 1.0);
  cr->set_line_width(2.5);
  cr->stroke();
}

bool force_one(guint state)
{
  return (state & GDK_CONTROL_MASK) != 0 && (state & GDK_MOD1_MASK) != 0 &&
         (state & GDK_SHIFT_MASK) != 0;
}

int face_run(const std::vector<Card>& pile)
{
  int n = 0;
  for (int i = static_cast<int>(pile.size()) - 1; i >= 0; --i) {
    if (!pile[static_cast<std::size_t>(i)].up)
      break;
    ++n;
  }
  return n;
}

}  // namespace

Table::Table()
{
  set_hexpand(true);
  set_vexpand(true);
  set_can_focus(true);
  set_size_request(7 * kCardW + 6 * kGap + 2 * kMargin, kMargin * 2 + kCardH * 2 + kGap + 24);
  add_events(Gdk::BUTTON_PRESS_MASK | Gdk::BUTTON_RELEASE_MASK | Gdk::POINTER_MOTION_MASK |
             Gdk::KEY_PRESS_MASK);
  signal_map().connect([this] { grab_focus(); });
  load_back();
}

Table::~Table()
{
  if (motion_.connected())
    motion_.disconnect();
  if (bounce_timer_.connected())
    bounce_timer_.disconnect();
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
  back_ = load_seal();
}

void Table::notify()
{
  if (game_.won()) {
    end_keyboard();
    start_bounce();
  } else if (bouncing_) {
    stop_bounce();
  }
  sync_motion();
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

void Table::end_keyboard()
{
  carrying_ = false;
  keys_ = false;
  depth_ = 0;
}

void Table::sync_motion()
{
  const bool run =
      !bouncing_ && !game_.won() && game_.options().timed && back_animates(game_.options().back);
  const unsigned ms = back_continuous(game_.options().back) ? 40 : 70;
  if (!run) {
    if (motion_.connected())
      motion_.disconnect();
    return;
  }
  if (motion_epoch_ == 0)
    motion_epoch_ = g_get_monotonic_time();
  if (motion_.connected() && motion_ms_ == ms)
    return;
  if (motion_.connected())
    motion_.disconnect();
  motion_ms_ = ms;
  motion_ = Glib::signal_timeout().connect(
      [this] {
        queue_draw();
        return true;
      },
      ms);
}

void Table::start_bounce()
{
  if (bouncing_)
    return;
  bouncing_ = true;
  bounce_epoch_ = g_get_monotonic_time();
  if (motion_.connected())
    motion_.disconnect();
  if (bounce_timer_.connected())
    bounce_timer_.disconnect();
  bounce_timer_ = Glib::signal_timeout().connect(
      [this] {
        queue_draw();
        const double elapsed = (g_get_monotonic_time() - bounce_epoch_) / 1000000.0;
        return !bounce_finished(elapsed);
      },
      20);
}

void Table::stop_bounce()
{
  bouncing_ = false;
  if (bounce_timer_.connected())
    bounce_timer_.disconnect();
}

double Table::motion_seconds() const
{
  if (!game_.options().timed || !back_animates(game_.options().back))
    return -1;
  if (motion_epoch_ == 0)
    return 0;
  return (g_get_monotonic_time() - motion_epoch_) / 1000000.0;
}

void Table::deal()
{
  end_drag();
  end_keyboard();
  std::random_device rd;
  game_.deal(static_cast<std::uint32_t>(rd()));
  notify();
}

void Table::undo()
{
  end_drag();
  end_keyboard();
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
  end_keyboard();
  game_.set_options(next);
  notify();
}

void Table::set_back(int back)
{
  game_.set_back(back);
  sync_motion();
  queue_draw();
}

Place Table::focus_place() const
{
  if (focus_ <= 0)
    return {Where::Stock, 0};
  if (focus_ == 1)
    return {Where::Waste, 0};
  if (focus_ < 6)
    return {Where::Foundation, focus_ - 2};
  return {Where::Column, focus_ - 6};
}

int Table::selected_index() const
{
  if (focus_ == 1) {
    if (game_.waste().empty() || game_.waste_visible() <= 0)
      return -1;
    return static_cast<int>(game_.waste().size()) - 1;
  }
  if (focus_ >= 2 && focus_ <= 5) {
    const std::vector<Card>& pile = game_.foundation(focus_ - 2);
    if (pile.empty())
      return -1;
    return static_cast<int>(pile.size()) - 1;
  }
  if (focus_ >= 6) {
    const std::vector<Card>& pile = game_.column(focus_ - 6);
    const int run = face_run(pile);
    if (run <= 0)
      return -1;
    const int depth = std::min(depth_, run - 1);
    return static_cast<int>(pile.size()) - 1 - depth;
  }
  return -1;
}

bool Table::on_carry_pile() const
{
  if (!carrying_)
    return false;
  const Place here = focus_place();
  return here.where == carry_from_.where && here.index == carry_from_.index;
}

bool Table::same_card() const
{
  if (!on_carry_pile())
    return false;
  if (carry_from_.where != Where::Column)
    return true;
  return selected_index() == carry_index_;
}

void Table::step_focus(int dir, bool tab)
{
  const bool deck_carry =
      carrying_ && tab && (carry_from_.where == Where::Waste || carry_from_.where == Where::Stock);
  if (!deck_carry) {
    focus_ = (focus_ + dir + kPiles) % kPiles;
  } else {
    int cur = focus_;
    if (cur < 2)
      cur = dir > 0 ? 1 : 13;
    cur += dir;
    if (cur > 12)
      cur = 2;
    if (cur < 2)
      cur = 12;
    focus_ = cur;
  }
  depth_ = 0;
  if (carrying_ && carry_from_.where == Where::Column && on_carry_pile())
    depth_ = origin_depth_;
}

void Table::activate_key(guint state)
{
  if (!carrying_) {
    if (focus_ == 0) {
      game_.draw(force_one(state));
      notify();
      return;
    }
    const int index = selected_index();
    if (index < 0) {
      queue_draw();
      return;
    }
    carrying_ = true;
    carry_from_ = focus_place();
    carry_index_ = index;
    origin_depth_ = depth_;
    queue_draw();
    return;
  }
  if (same_card()) {
    carrying_ = false;
    queue_draw();
    return;
  }
  if (game_.move(carry_from_, carry_index_, focus_place())) {
    carrying_ = false;
    depth_ = 0;
    notify();
    return;
  }
  carrying_ = false;
  queue_draw();
}

bool Table::carried(const Drawn& dealt) const
{
  if (!carrying_)
    return false;
  if (!same_place(dealt.place, carry_from_))
    return false;
  if (carry_from_.where == Where::Column)
    return dealt.index >= carry_index_;
  return dealt.index == carry_index_;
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
  } else {
    paint_back(cr, x, y, game_.options().back, motion_seconds(), back_);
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

void Table::paint_bounce(const Cairo::RefPtr<Cairo::Context>& cr, int width, int height)
{
  const TableLayout slots = place_slots(width);
  const double elapsed = (g_get_monotonic_time() - bounce_epoch_) / 1000000.0;
  const double floor_y = static_cast<double>(height) - kCardH - 8.0;

  for (int suit = 0; suit < 4; ++suit) {
    int launched = 0;
    for (int i = suit; i < 52; i += 4) {
      const BounceSpot spot = bounce_spot(i, elapsed, slots.foundations[suit].x,
                                          slots.foundations[suit].y, floor_y, width);
      if (spot.gone)
        ++launched;
    }
    const std::vector<Card>& pile = game_.foundation(suit);
    if (launched >= static_cast<int>(pile.size()))
      continue;
    const int index = static_cast<int>(pile.size()) - 1 - launched;
    paint_card(cr, slots.foundations[suit].x, slots.foundations[suit].y,
               pile[static_cast<std::size_t>(index)]);
  }

  for (int i = 0; i < 52; ++i) {
    const int suit = i % 4;
    const std::vector<Card>& pile = game_.foundation(suit);
    const int from_top = i / 4;
    const int index = static_cast<int>(pile.size()) - 1 - from_top;
    if (index < 0 || index >= static_cast<int>(pile.size()))
      continue;
    const BounceSpot spot = bounce_spot(i, elapsed, slots.foundations[suit].x,
                                        slots.foundations[suit].y, floor_y, width);
    if (!spot.gone)
      continue;
    paint_card(cr, spot.x, spot.y, pile[static_cast<std::size_t>(index)]);
  }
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
  if (game_.stock().empty() && !bouncing_) {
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

  if (!bouncing_) {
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
  }

  const std::vector<Drawn> cards = laid_out(width, height);
  double lift_x = 0;
  double lift_y = 0;
  bool lifting = false;
  const bool outline = game_.options().outline;
  if (dragging_) {
    for (const Drawn& dealt : cards) {
      if (same_place(dealt.place, drag_from_) && dealt.index == drag_index_) {
        lift_x = pointer_x_ - grab_x_ - dealt.x;
        lift_y = pointer_y_ - grab_y_ - dealt.y;
        lifting = true;
        break;
      }
    }
  } else if (carrying_) {
    const Drawn* lead = nullptr;
    for (const Drawn& dealt : cards) {
      if (same_place(dealt.place, carry_from_) && dealt.index == carry_index_)
        lead = &dealt;
    }
    if (lead != nullptr) {
      double tx = lead->x;
      double ty = lead->y - 8;
      const Place dest = focus_place();
      const bool origin = dest.where == carry_from_.where && dest.index == carry_from_.index;
      if (!origin && dest.where == Where::Foundation) {
        tx = slots.foundations[dest.index].x;
        ty = slots.foundations[dest.index].y;
      } else if (!origin && dest.where == Where::Column) {
        const Drawn* top = nullptr;
        for (const Drawn& dealt : cards) {
          if (dealt.place.where == Where::Column && dealt.place.index == dest.index)
            top = &dealt;
        }
        if (top != nullptr) {
          tx = top->x;
          ty = top->y + (top->card.up ? kFaceDy : kDownDy);
        } else {
          tx = slots.columns[dest.index].x;
          ty = slots.columns[dest.index].y;
        }
      }
      lift_x = tx - lead->x;
      lift_y = ty - lead->y;
      lifting = true;
    }
  }

  auto held = [&](const Drawn& dealt) {
    if (!lifting)
      return false;
    if (dragging_)
      return same_place(dealt.place, drag_from_) && dealt.index >= drag_index_;
    return carried(dealt);
  };

  for (const Drawn& dealt : cards) {
    if (held(dealt))
      continue;
    if (bouncing_ && dealt.place.where == Where::Foundation)
      continue;
    paint_card(cr, dealt.x, dealt.y, dealt.card);
  }
  if (bouncing_)
    paint_bounce(cr, width, height);

  if (lifting && dragging_ && outline) {
    Place dest;
    if (drop_at(pointer_x_, pointer_y_, dest) && game_.can_move(drag_from_, drag_index_, dest)) {
      const Drawn* top = nullptr;
      for (const Drawn& dealt : cards) {
        if (dealt.place.where == dest.where && dealt.place.index == dest.index)
          top = &dealt;
      }
      double mx = 0;
      double my = 0;
      if (top != nullptr) {
        mx = top->x;
        my = top->y;
      } else if (dest.where == Where::Foundation) {
        mx = slots.foundations[dest.index].x;
        my = slots.foundations[dest.index].y;
      } else if (dest.where == Where::Column) {
        mx = slots.columns[dest.index].x;
        my = slots.columns[dest.index].y;
      }
      stroke_mark(cr, mx, my, true);
    }
  }

  if (lifting) {
    for (const Drawn& dealt : cards) {
      if (!held(dealt))
        continue;
      const double x = dealt.x + lift_x;
      const double y = dealt.y + lift_y;
      if (outline)
        paint_outline(cr, x, y);
      else
        paint_card(cr, x, y, dealt.card);
    }
  }

  if (keys_ && !bouncing_) {
    double rx = slots.stock.x;
    double ry = slots.stock.y;
    bool found = false;
    if (lifting) {
      const Drawn* lead = nullptr;
      const Place from = dragging_ ? drag_from_ : carry_from_;
      const int index = dragging_ ? drag_index_ : carry_index_;
      for (const Drawn& dealt : cards) {
        if (same_place(dealt.place, from) && dealt.index == index)
          lead = &dealt;
      }
      if (lead != nullptr) {
        rx = lead->x + lift_x;
        ry = lead->y + lift_y;
        found = true;
      }
    }
    if (!found) {
      const int index = selected_index();
      const Place here = focus_place();
      for (const Drawn& dealt : cards) {
        if (same_place(dealt.place, here) && dealt.index == index) {
          rx = dealt.x;
          ry = dealt.y;
          found = true;
        }
      }
      if (!found) {
        if (here.where == Where::Waste) {
          rx = slots.waste.x;
          ry = slots.waste.y;
        } else if (here.where == Where::Foundation) {
          rx = slots.foundations[here.index].x;
          ry = slots.foundations[here.index].y;
        } else if (here.where == Where::Column) {
          rx = slots.columns[here.index].x;
          ry = slots.columns[here.index].y;
        }
      }
    }
    const bool gold =
        carrying_ && !same_card() && game_.can_move(carry_from_, carry_index_, focus_place());
    stroke_mark(cr, rx, ry, gold);
  }
  return true;
}

bool Table::on_button_press_event(GdkEventButton* event)
{
  if (swallow_)
    return true;
  if (event->button != 1)
    return true;
  if (game_.won()) {
    if (event->type == GDK_BUTTON_PRESS)
      deal();
    swallow_ = true;
    return true;
  }

  grab_focus();
  keys_ = false;
  if (carrying_) {
    carrying_ = false;
    queue_draw();
  }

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
  if (swallow_) {
    swallow_ = false;
    return true;
  }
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

bool Table::on_key_press_event(GdkEventKey* event)
{
  if (game_.won() || bouncing_)
    return true;

  const guint key = event->keyval;
  const bool alt = (event->state & GDK_MOD1_MASK) != 0;
  const bool ctrl = (event->state & GDK_CONTROL_MASK) != 0;
  const bool activate = key == GDK_KEY_Return || key == GDK_KEY_KP_Enter ||
                        key == GDK_KEY_ISO_Enter || key == GDK_KEY_space;
  if ((alt || ctrl) && !activate)
    return false;

  const bool shift = (event->state & GDK_SHIFT_MASK) != 0;
  const bool tab = key == GDK_KEY_Tab || key == GDK_KEY_ISO_Left_Tab || key == GDK_KEY_KP_Tab;
  const bool left = key == GDK_KEY_Left || key == GDK_KEY_KP_Left;
  const bool right = key == GDK_KEY_Right || key == GDK_KEY_KP_Right;
  const bool up = key == GDK_KEY_Up || key == GDK_KEY_KP_Up;
  const bool down = key == GDK_KEY_Down || key == GDK_KEY_KP_Down;
  if (!tab && !left && !right && !up && !down && !activate)
    return false;

  if (pressed_)
    end_drag();
  keys_ = true;
  if (tab || left || right) {
    const bool back = left || (tab && (shift || key == GDK_KEY_ISO_Left_Tab));
    step_focus(back ? -1 : 1, tab);
    queue_draw();
    return true;
  }
  if (up || down) {
    if (!carrying_ && focus_ >= 6) {
      const int run = face_run(game_.column(focus_ - 6));
      if (up && depth_ + 1 < run)
        ++depth_;
      if (down && depth_ > 0)
        --depth_;
    }
    queue_draw();
    return true;
  }
  activate_key(event->state);
  return true;
}

}  // namespace alaska
