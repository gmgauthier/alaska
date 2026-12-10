/* SPDX-License-Identifier: Unlicense */

#pragma once

#include <gtkmm.h>

namespace alaska {

/* Empty felt. Deal asks for a redraw. Clicks do nothing. */
class Table : public Gtk::DrawingArea {
 public:
  Table();
  void deal();

 protected:
  bool on_draw(const Cairo::RefPtr<Cairo::Context>& cr) override;
  bool on_button_press_event(GdkEventButton* event) override;
};

}  // namespace alaska
