/* SPDX-License-Identifier: Unlicense */

#pragma once

#include <gtkmm.h>

namespace alaska {

class RulesDialog : public Gtk::Dialog {
 public:
  explicit RulesDialog(Gtk::Window& parent);
};

}  // namespace alaska
