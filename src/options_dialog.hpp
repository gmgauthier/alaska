/* SPDX-License-Identifier: Unlicense */

#pragma once

#include "game.hpp"

#include <gtkmm.h>

namespace alaska {

class OptionsDialog : public Gtk::Dialog {
 public:
  OptionsDialog(Gtk::Window& parent, const Options& options);
  bool edit(Options& options);

 private:
  void sync_keep();

  Gtk::RadioButton one_;
  Gtk::RadioButton three_;
  Gtk::RadioButton standard_;
  Gtk::RadioButton vegas_;
  Gtk::RadioButton none_;
  Gtk::CheckButton keep_;
  Gtk::CheckButton timed_;
  Gtk::CheckButton status_;
  Gtk::CheckButton outline_;
};

}  // namespace alaska
