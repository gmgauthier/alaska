/* SPDX-License-Identifier: Unlicense */

#pragma once

#include "settings.hpp"
#include "table.hpp"

#include <gtkmm.h>

namespace alaska {

class MainWindow : public Gtk::Window {
 public:
  MainWindow();

 private:
  void load_css();
  void build_menu();
  void on_deal();
  void on_undo();
  void on_options();
  void on_table_changed();
  void refresh_undo();
  void refresh_status();
  void persist();
  bool on_tick();
  void on_quit();
  void on_rules();
  void on_about();

  Gtk::MenuItem* add_item(Gtk::Menu& menu, const Glib::ustring& label,
                          const sigc::slot<void()>& slot, guint key = 0,
                          Gdk::ModifierType mods = Gdk::ModifierType(0));

  Gtk::Box root_{Gtk::ORIENTATION_VERTICAL, 0};
  Gtk::MenuBar menubar_;
  Table table_;
  Gtk::Separator status_rule_{Gtk::ORIENTATION_HORIZONTAL};
  Gtk::Box status_{Gtk::ORIENTATION_HORIZONTAL, 0};
  Gtk::Label score_;
  Gtk::Label time_;
  Gtk::MenuItem* undo_ = nullptr;
  Glib::RefPtr<Gtk::AccelGroup> accel_;
  Settings settings_;
  sigc::connection timer_;
};

}  // namespace alaska
