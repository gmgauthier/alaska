/* SPDX-License-Identifier: Unlicense */

#include "main_window.hpp"
#include "about_dialog.hpp"
#include "options_dialog.hpp"
#include "paths.hpp"
#include "rules_dialog.hpp"

#include <iostream>
#include <string>

namespace alaska {
namespace {

std::string score_text(const Options& options, int score)
{
  if (options.scoring == Scoring::None)
    return "Score:";
  if (options.scoring == Scoring::Vegas) {
    if (score < 0)
      return "Score: -$" + std::to_string(-score);
    return "Score: $" + std::to_string(score);
  }
  return "Score: " + std::to_string(score);
}

std::string time_text(const Options& options, int seconds)
{
  if (!options.timed)
    return "Time:";
  return "Time: " + std::to_string(seconds);
}

}  // namespace

MainWindow::MainWindow()
{
  set_title("Alaska");
  set_default_size(760, 540);
  set_border_width(0);
  get_style_context()->add_class("alaska-window");

  accel_ = Gtk::AccelGroup::create();
  add_accel_group(accel_);

  settings_.load();
  load_css();
  build_menu();

  score_.set_margin_start(10);
  score_.set_margin_top(4);
  score_.set_margin_bottom(4);
  time_.set_margin_end(10);
  time_.set_margin_top(4);
  time_.set_margin_bottom(4);
  status_.pack_start(score_, Gtk::PACK_SHRINK);
  status_.pack_end(time_, Gtk::PACK_SHRINK);

  root_.pack_start(menubar_, Gtk::PACK_SHRINK);
  root_.pack_start(table_, Gtk::PACK_EXPAND_WIDGET);
  root_.pack_start(status_rule_, Gtk::PACK_SHRINK);
  root_.pack_start(status_, Gtk::PACK_SHRINK);
  add(root_);

  table_.start(settings_.options, settings_.have_vegas, settings_.vegas_score);
  show_all();
  refresh_status();
}

void MainWindow::load_css()
{
  const std::string css_path = find_data_file("skin/lcos/lcos.css");
  if (css_path.empty()) {
    std::cerr << "alaska: lcos.css not found\n";
    return;
  }
  try {
    auto css = Gtk::CssProvider::create();
    css->load_from_path(css_path);
    Gtk::StyleContext::add_provider_for_screen(Gdk::Screen::get_default(), css,
                                               GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
  } catch (const Glib::Error& e) {
    std::cerr << "alaska: CSS: " << e.what() << "\n";
  }
}

Gtk::MenuItem* MainWindow::add_item(Gtk::Menu& menu, const Glib::ustring& label,
                                    const sigc::slot<void()>& slot, guint key,
                                    Gdk::ModifierType mods)
{
  auto* item = Gtk::manage(new Gtk::MenuItem(label, true));
  item->signal_activate().connect(slot);
  if (key != 0)
    item->add_accelerator("activate", accel_, key, mods, Gtk::ACCEL_VISIBLE);
  menu.append(*item);
  return item;
}

void MainWindow::build_menu()
{
  auto add_menu = [this](const Glib::ustring& label, Gtk::Menu& menu) {
    auto* top = Gtk::manage(new Gtk::MenuItem(label, true));
    top->set_submenu(menu);
    menubar_.append(*top);
  };

  auto* game = Gtk::manage(new Gtk::Menu());
  add_item(*game, "_Deal", sigc::mem_fun(*this, &MainWindow::on_deal));
  undo_ = add_item(*game, "_Undo", sigc::mem_fun(*this, &MainWindow::on_undo));
  undo_->set_sensitive(table_.can_undo());
  table_.signal_changed().connect(sigc::mem_fun(*this, &MainWindow::on_table_changed));
  game->append(*Gtk::manage(new Gtk::SeparatorMenuItem()));
  add_item(*game, "_Deck…", [] {})->set_sensitive(false);
  add_item(*game, "_Options…", sigc::mem_fun(*this, &MainWindow::on_options));
  game->append(*Gtk::manage(new Gtk::SeparatorMenuItem()));
  add_item(*game, "E_xit", sigc::mem_fun(*this, &MainWindow::on_quit));
  add_menu("_Game", *game);

  auto* help = Gtk::manage(new Gtk::Menu());
  add_item(*help, "_Rules…", sigc::mem_fun(*this, &MainWindow::on_rules), GDK_KEY_F1,
           Gdk::ModifierType(0));
  add_item(*help, "_About Alaska", sigc::mem_fun(*this, &MainWindow::on_about));
  add_menu("_Help", *help);
}

void MainWindow::on_deal()
{
  table_.deal();
}

void MainWindow::on_undo()
{
  table_.undo();
}

void MainWindow::on_options()
{
  Options next = table_.options();
  OptionsDialog dialog(*this, next);
  if (!dialog.edit(next))
    return;
  table_.apply_options(next);
  persist();
}

void MainWindow::on_table_changed()
{
  refresh_undo();
  refresh_status();
  if (table_.clock_running()) {
    if (!timer_.connected())
      timer_ =
          Glib::signal_timeout().connect_seconds(sigc::mem_fun(*this, &MainWindow::on_tick), 1);
  } else if (timer_.connected()) {
    timer_.disconnect();
  }
  const Options& options = table_.options();
  if (options.scoring == Scoring::Vegas && options.keep_score &&
      !(settings_.have_vegas && settings_.vegas_score == table_.score() &&
        settings_.options.keep_score && settings_.options.scoring == Scoring::Vegas))
    persist();
}

void MainWindow::refresh_undo()
{
  if (undo_ != nullptr)
    undo_->set_sensitive(table_.can_undo());
}

void MainWindow::refresh_status()
{
  const Options& options = table_.options();
  score_.set_text(score_text(options, table_.score()));
  time_.set_text(time_text(options, table_.seconds()));
  if (options.status_bar) {
    status_rule_.show();
    status_.show();
  } else {
    status_rule_.hide();
    status_.hide();
  }
}

void MainWindow::persist()
{
  settings_.options = table_.options();
  if (settings_.options.scoring == Scoring::Vegas && settings_.options.keep_score) {
    settings_.have_vegas = true;
    settings_.vegas_score = table_.score();
  } else {
    settings_.have_vegas = false;
    settings_.vegas_score = 0;
  }
  settings_.save();
}

bool MainWindow::on_tick()
{
  if (!table_.clock_running())
    return false;
  table_.tick();
  return table_.clock_running();
}

void MainWindow::on_quit()
{
  close();
}

void MainWindow::on_rules()
{
  RulesDialog dialog(*this);
  dialog.run();
}

void MainWindow::on_about()
{
  AboutDialog dialog(*this);
  dialog.run();
}

}  // namespace alaska
