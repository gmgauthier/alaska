/* SPDX-License-Identifier: Unlicense */

#include "options_dialog.hpp"

#include <string>

namespace alaska {
namespace {

Gtk::Label* heading(const char* text)
{
  auto* label = Gtk::manage(new Gtk::Label());
  label->set_markup(std::string("<b>") + text + "</b>");
  label->set_halign(Gtk::ALIGN_START);
  label->set_margin_top(6);
  return label;
}

}  // namespace

OptionsDialog::OptionsDialog(Gtk::Window& parent, const Options& options)
    : Gtk::Dialog("Options", parent, true),
      one_("One"),
      three_("Three"),
      standard_("Standard"),
      vegas_("Vegas"),
      none_("None"),
      keep_("Keep score"),
      timed_("Timed game"),
      status_("Status bar"),
      outline_("Outline dragging")
{
  set_resizable(false);
  add_button("_OK", Gtk::RESPONSE_OK);
  add_button("_Cancel", Gtk::RESPONSE_CANCEL);
  set_default_response(Gtk::RESPONSE_OK);

  three_.join_group(one_);
  vegas_.join_group(standard_);
  none_.join_group(standard_);

  if (options.draw == DrawCount::One)
    one_.set_active(true);
  else
    three_.set_active(true);
  if (options.scoring == Scoring::Vegas)
    vegas_.set_active(true);
  else if (options.scoring == Scoring::None)
    none_.set_active(true);
  else
    standard_.set_active(true);
  keep_.set_active(options.keep_score);
  timed_.set_active(options.timed);
  status_.set_active(options.status_bar);
  outline_.set_active(options.outline);

  standard_.signal_toggled().connect(sigc::mem_fun(*this, &OptionsDialog::sync_keep));
  vegas_.signal_toggled().connect(sigc::mem_fun(*this, &OptionsDialog::sync_keep));
  none_.signal_toggled().connect(sigc::mem_fun(*this, &OptionsDialog::sync_keep));
  sync_keep();

  auto* content = get_content_area();
  content->set_border_width(12);
  content->set_spacing(4);
  content->pack_start(*heading("Draw"), Gtk::PACK_SHRINK);

  auto* draw_row = Gtk::manage(new Gtk::Box(Gtk::ORIENTATION_HORIZONTAL, 16));
  draw_row->set_margin_start(12);
  draw_row->pack_start(one_, Gtk::PACK_SHRINK);
  draw_row->pack_start(three_, Gtk::PACK_SHRINK);
  content->pack_start(*draw_row, Gtk::PACK_SHRINK);

  content->pack_start(*heading("Scoring"), Gtk::PACK_SHRINK);
  auto* score_row = Gtk::manage(new Gtk::Box(Gtk::ORIENTATION_HORIZONTAL, 16));
  score_row->set_margin_start(12);
  score_row->pack_start(standard_, Gtk::PACK_SHRINK);
  score_row->pack_start(vegas_, Gtk::PACK_SHRINK);
  score_row->pack_start(none_, Gtk::PACK_SHRINK);
  content->pack_start(*score_row, Gtk::PACK_SHRINK);

  keep_.set_margin_start(28);
  content->pack_start(keep_, Gtk::PACK_SHRINK);
  content->pack_start(timed_, Gtk::PACK_SHRINK);
  content->pack_start(status_, Gtk::PACK_SHRINK);
  content->pack_start(outline_, Gtk::PACK_SHRINK);
  show_all_children();
}

void OptionsDialog::sync_keep()
{
  keep_.set_sensitive(vegas_.get_active());
}

bool OptionsDialog::edit(Options& options)
{
  if (run() != Gtk::RESPONSE_OK)
    return false;
  options.draw = one_.get_active() ? DrawCount::One : DrawCount::Three;
  if (vegas_.get_active())
    options.scoring = Scoring::Vegas;
  else if (none_.get_active())
    options.scoring = Scoring::None;
  else
    options.scoring = Scoring::Standard;
  options.keep_score = keep_.get_active();
  options.timed = timed_.get_active();
  options.status_bar = status_.get_active();
  options.outline = outline_.get_active();
  return true;
}

}  // namespace alaska
