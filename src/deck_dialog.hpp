/* SPDX-License-Identifier: Unlicense */

#pragma once

#include <gtkmm.h>

namespace alaska {

struct BackPreview;

/* Twelve backs. The chosen one is marked. Picking one signals immediately. */
class DeckDialog : public Gtk::Dialog {
 public:
  DeckDialog(Gtk::Window& parent, int back, bool timed);
  ~DeckDialog() override;
  bool edit(int& back);
  sigc::signal<void(int)>& signal_picked()
  {
    return picked_;
  }

 private:
  void choose(int back);
  bool on_tick();

  BackPreview* previews_[12] = {};
  int chosen_ = 0;
  bool timed_ = true;
  gint64 epoch_ = 0;
  sigc::connection timer_;
  sigc::signal<void(int)> picked_;
};

}  // namespace alaska
