/* SPDX-License-Identifier: Unlicense */

#pragma once

#include "game.hpp"

#include <gtkmm.h>

namespace alaska {

/* Felt. Deal shuffles. A drag, a double-click, or the stock plays the hand. */
class Table : public Gtk::DrawingArea {
 public:
  Table();
  void start(const Options& options, bool have_vegas, int vegas_score);
  void deal();
  void undo();
  void tick();
  void apply_options(const Options& next);
  bool can_undo() const
  {
    return game_.can_undo();
  }
  int score() const
  {
    return game_.score();
  }
  int seconds() const
  {
    return game_.seconds();
  }
  bool clock_running() const
  {
    return game_.clock_running();
  }
  const Options& options() const
  {
    return game_.options();
  }
  sigc::signal<void()>& signal_changed()
  {
    return changed_;
  }

 protected:
  bool on_draw(const Cairo::RefPtr<Cairo::Context>& cr) override;
  bool on_button_press_event(GdkEventButton* event) override;
  bool on_button_release_event(GdkEventButton* event) override;
  bool on_motion_notify_event(GdkEventMotion* event) override;

 private:
  struct Drawn {
    Place place;
    int index = 0;
    double x = 0;
    double y = 0;
    Card card;
  };

  void load_back();
  void notify();
  void end_drag();
  std::vector<Drawn> laid_out(int width, int height) const;
  bool drop_at(double x, double y, Place& dest) const;
  void paint_card(const Cairo::RefPtr<Cairo::Context>& cr, double x, double y, const Card& card);

  Game game_;
  sigc::signal<void()> changed_;
  Cairo::RefPtr<Cairo::ImageSurface> back_;
  bool pressed_ = false;
  bool dragging_ = false;
  Place drag_from_{};
  int drag_index_ = 0;
  double press_x_ = 0;
  double press_y_ = 0;
  double grab_x_ = 0;
  double grab_y_ = 0;
  double pointer_x_ = 0;
  double pointer_y_ = 0;
};

}  // namespace alaska
