/* SPDX-License-Identifier: Unlicense */

#include "deck_dialog.hpp"

#include "backs.hpp"
#include "card_back.hpp"
#include "layout.hpp"

#include <glib.h>

namespace alaska {
namespace {

const char* kNames[] = {"LCOS",    "Ice",    "Salmon", "Birch",  "Compass", "Peaks",
                        "Lantern", "Spruce", "Ranger", "Aurora", "Denali",  "Hand"};

}  // namespace

struct BackPreview : public Gtk::DrawingArea {
  BackPreview(int index, const Cairo::RefPtr<Cairo::ImageSurface>& seal)
      : index_(index),
        seal_(seal)
  {
    set_size_request(68, 96);
    set_tooltip_text(kNames[index]);
    add_events(Gdk::BUTTON_PRESS_MASK);
  }

  void set_chosen(bool chosen)
  {
    chosen_ = chosen;
    queue_draw();
  }

  void set_seconds(double seconds)
  {
    seconds_ = seconds;
    queue_draw();
  }

  sigc::signal<void()>& signal_picked()
  {
    return picked_;
  }

 protected:
  bool on_draw(const Cairo::RefPtr<Cairo::Context>& cr) override
  {
    const double w = get_allocated_width();
    const double h = get_allocated_height();
    cr->save();
    cr->scale(w / kCardW, h / kCardH);
    cr->rectangle(0, 0, kCardW, kCardH);
    cr->clip();
    paint_back(cr, 0, 0, index_, seconds_, seal_);
    cr->restore();

    cr->set_line_width(chosen_ ? 3.0 : 1.0);
    if (chosen_)
      cr->set_source_rgb(0.95, 0.78, 0.22);
    else
      cr->set_source_rgb(0.25, 0.32, 0.28);
    cr->rectangle(1.5, 1.5, w - 3.0, h - 3.0);
    cr->stroke();
    return true;
  }

  bool on_button_press_event(GdkEventButton* event) override
  {
    if (event->button == 1)
      picked_.emit();
    return true;
  }

 private:
  int index_ = 0;
  bool chosen_ = false;
  double seconds_ = -1;
  Cairo::RefPtr<Cairo::ImageSurface> seal_;
  sigc::signal<void()> picked_;
};

DeckDialog::DeckDialog(Gtk::Window& parent, int back, bool timed)
    : Gtk::Dialog("Deck", parent, true),
      chosen_(back),
      timed_(timed)
{
  if (chosen_ < 0 || chosen_ > 11)
    chosen_ = 0;
  set_resizable(false);
  add_button("_OK", Gtk::RESPONSE_OK);
  add_button("_Cancel", Gtk::RESPONSE_CANCEL);
  set_default_response(Gtk::RESPONSE_OK);

  const Cairo::RefPtr<Cairo::ImageSurface> seal = load_seal();
  epoch_ = g_get_monotonic_time();
  auto* grid = Gtk::manage(new Gtk::Grid());
  grid->set_row_spacing(8);
  grid->set_column_spacing(8);
  for (int i = 0; i < 12; ++i) {
    auto* preview = Gtk::manage(new BackPreview(i, seal));
    preview->set_chosen(i == chosen_);
    preview->set_seconds(timed_ ? 0 : -1);
    preview->signal_picked().connect([this, i] { choose(i); });
    previews_[i] = preview;
    grid->attach(*preview, i % 4, i / 4, 1, 1);
  }

  auto* content = get_content_area();
  content->set_border_width(12);
  content->pack_start(*grid, Gtk::PACK_SHRINK);
  show_all_children();

  if (timed_)
    timer_ = Glib::signal_timeout().connect(sigc::mem_fun(*this, &DeckDialog::on_tick), 50);
}

DeckDialog::~DeckDialog()
{
  if (timer_.connected())
    timer_.disconnect();
}

void DeckDialog::choose(int back)
{
  chosen_ = back;
  for (int i = 0; i < 12; ++i)
    previews_[i]->set_chosen(i == chosen_);
  picked_.emit(chosen_);
}

bool DeckDialog::on_tick()
{
  const double seconds = (g_get_monotonic_time() - epoch_) / 1000000.0;
  for (int i = 0; i < 12; ++i) {
    if (back_animates(i))
      previews_[i]->set_seconds(seconds);
  }
  return true;
}

bool DeckDialog::edit(int& back)
{
  const int response = run();
  if (timer_.connected())
    timer_.disconnect();
  if (response != Gtk::RESPONSE_OK)
    return false;
  back = chosen_;
  return true;
}

}  // namespace alaska
