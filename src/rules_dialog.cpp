/* SPDX-License-Identifier: Unlicense */

#include "rules_dialog.hpp"

namespace alaska {
namespace {

const char* kRules =
    "Alaska deals one deck into seven columns. Column n receives n cards. The last card of each "
    "column is face up. Twenty-four cards remain in the stock. The waste and the four foundations "
    "start empty.\n\n"
    "Build a column down by rank, alternating colours. A face-up run moves as a group. An empty "
    "column takes a king.\n\n"
    "Build a foundation up by suit, from ace to king, one card at a time. The slots run hearts, "
    "diamonds, clubs, spades from left to right, and an empty slot takes the ace of that suit. The "
    "top waste card is "
    "the only waste card that plays. Draw Three turns three cards, and only the top of that group "
    "can move. Playing the last card of that group uncovers the card underneath, when one remains. "
    "A click on the empty stock turns the waste back into the stock. Double-click sends "
    "a card to a foundation when the move is legal. Holding Ctrl, Alt, and Shift while clicking "
    "the stock draws one card. Outline dragging draws the carry as an outline and marks a legal "
    "pile.\n\n"
    "Tab, Left, and Right move among the stock, the waste, the columns, and the foundations. On a "
    "column, Up moves toward the buried card and Down moves back toward the top. Enter or Space "
    "draws, picks up the selection, or drops it. Enter or Space again on the same card puts the "
    "carry back. From the stock, Tab moves a carry toward the foundations and the columns.\n\n"
    "A win bounces the cards down the felt. The clock stays stopped while they bounce. Deal, or a "
    "click on the felt, starts a new game. Undo reverses the last draw, recycle, or move.\n\n"
    "Standard scoring starts at 0 and does not go below 0. A card moved to a foundation scores 10. "
    "A card moved from the waste to a column scores 5. Turning a column card face up scores 5. "
    "Moving a card from a foundation back to a column costs 15. Draw Three costs 20 for each "
    "recycle after three passes. Draw One costs 100 for each recycle after one pass. A timed game "
    "loses 2 points every 10 seconds, and a win adds 700000 divided by the number of seconds.\n\n"
    "Vegas scoring antes 52 dollars and pays 5 dollars for each card moved to a foundation. Draw "
    "Three allows three passes. Draw One allows one. Keep score carries the total from game to "
    "game. None leaves the score blank.";

}  // namespace

RulesDialog::RulesDialog(Gtk::Window& parent)
    : Gtk::Dialog("Rules", parent, true)
{
  set_default_size(460, 420);
  add_button("_Close", Gtk::RESPONSE_CLOSE);
  set_default_response(Gtk::RESPONSE_CLOSE);

  auto* label = Gtk::manage(new Gtk::Label(kRules));
  label->set_line_wrap(true);
  label->set_max_width_chars(54);
  label->set_xalign(0.0f);
  label->set_margin_start(12);
  label->set_margin_end(12);
  label->set_margin_top(12);
  label->set_margin_bottom(12);

  auto* scroll = Gtk::manage(new Gtk::ScrolledWindow());
  scroll->set_policy(Gtk::POLICY_NEVER, Gtk::POLICY_AUTOMATIC);
  scroll->add(*label);

  get_content_area()->pack_start(*scroll, Gtk::PACK_EXPAND_WIDGET);
  show_all_children();
}

}  // namespace alaska
