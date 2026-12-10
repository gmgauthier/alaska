/* SPDX-License-Identifier: Unlicense */

#include "check.hpp"
#include "game.hpp"
#include "position.hpp"

#include <set>
#include <utility>

namespace {

int pile_count(const alaska::Game& game)
{
  int n = static_cast<int>(game.stock().size() + game.waste().size());
  for (int i = 0; i < 7; ++i)
    n += static_cast<int>(game.column(i).size());
  for (int i = 0; i < 4; ++i)
    n += static_cast<int>(game.foundation(i).size());
  return n;
}

bool unique_deck(const alaska::Game& game)
{
  std::set<std::pair<int, int>> seen;
  auto take = [&](const std::vector<alaska::Card>& pile) {
    for (const alaska::Card& c : pile)
      seen.insert({static_cast<int>(c.suit), static_cast<int>(c.rank)});
  };
  take(game.stock());
  take(game.waste());
  for (int i = 0; i < 7; ++i)
    take(game.column(i));
  for (int i = 0; i < 4; ++i)
    take(game.foundation(i));
  return seen.size() == 52;
}

void fill_suit(std::vector<alaska::Card>& pile, alaska::Suit suit, alaska::Rank last)
{
  for (int r = 1; r <= static_cast<int>(last); ++r)
    pile.push_back(alaska::card(suit, static_cast<alaska::Rank>(r), true));
}

}  // namespace

int main()
{
  using alaska::Card;
  using alaska::Place;
  using alaska::Rank;
  using alaska::Suit;
  using alaska::Where;
  using alaska_test::Piles;

  {
    alaska::Game game;
    game.deal(1);
    CHECK(pile_count(game) == 52);
    CHECK(unique_deck(game));
    CHECK(game.stock().size() == 24);
    CHECK(game.waste().empty());
    CHECK(game.waste_visible() == 0);
    CHECK(game.passes() == 0);
    CHECK(game.score() == 0);
    CHECK(game.seconds() == 0);
    CHECK(!game.clock_running());
    CHECK(!game.won());
    CHECK(!game.can_undo());
    int face_down = 0;
    for (int i = 0; i < 7; ++i) {
      CHECK(game.column(i).size() == static_cast<std::size_t>(i + 1));
      for (std::size_t row = 0; row < game.column(i).size(); ++row) {
        const bool expect_up = row + 1 == game.column(i).size();
        CHECK(game.column(i)[row].up == expect_up);
        if (!game.column(i)[row].up)
          ++face_down;
      }
    }
    CHECK(face_down == 21);
    for (int i = 0; i < 4; ++i)
      CHECK(game.foundation(i).empty());
    for (const Card& c : game.stock())
      CHECK(!c.up);

    alaska::Game again;
    again.deal(1);
    for (int i = 0; i < 7; ++i)
      CHECK(alaska_test::same_cards(game.column(i), again.column(i)));
    CHECK(alaska_test::same_cards(game.stock(), again.stock()));
  }

  {
    Piles piles;
    piles.columns[0].push_back(alaska::card(Suit::Hearts, Rank::Five, true));
    piles.columns[1].push_back(alaska::card(Suit::Spades, Rank::Six, true));
    alaska::Game game;
    alaska_test::load(game, piles, 0, 0, 0);
    CHECK(game.move(Place{Where::Column, 0}, 0, Place{Where::Column, 1}));
    CHECK(game.column(0).empty());
    CHECK(game.column(1).size() == 2);
    CHECK(game.column(1).back() == alaska::card(Suit::Hearts, Rank::Five));
    CHECK(game.can_undo());
    CHECK(game.undo());
    CHECK(game.column(0).size() == 1);
    CHECK(game.column(1).size() == 1);
    CHECK(game.can_undo());
    CHECK(game.undo());
    CHECK(game.column(1).size() == 2);
  }

  {
    Piles piles;
    piles.columns[1].push_back(alaska::card(Suit::Clubs, Rank::King, true));
    alaska::Game game;
    alaska_test::load(game, piles, 0, 0, 0);
    CHECK(game.move(Place{Where::Column, 1}, 0, Place{Where::Column, 0}));
    CHECK(game.column(0).size() == 1);
    CHECK(game.column(0).back().rank == Rank::King);
    CHECK(game.column(1).empty());
  }

  {
    Piles piles;
    piles.columns[1].push_back(alaska::card(Suit::Clubs, Rank::Queen, true));
    alaska::Game game;
    alaska_test::load(game, piles, 0, 0, 0);
    CHECK(!game.move(Place{Where::Column, 1}, 0, Place{Where::Column, 0}));
    CHECK(game.column(0).empty());
    CHECK(game.column(1).size() == 1);
    CHECK(!game.can_undo());
  }

  {
    Piles piles;
    piles.columns[0].push_back(alaska::card(Suit::Hearts, Rank::Seven, true));
    piles.columns[1].push_back(alaska::card(Suit::Hearts, Rank::Eight, true));
    alaska::Game game;
    alaska_test::load(game, piles, 0, 0, 0);
    CHECK(!game.move(Place{Where::Column, 0}, 0, Place{Where::Column, 1}));
    CHECK(!game.move(Place{Where::Column, 0}, 0, Place{Where::Column, 0}));
  }

  {
    Piles piles;
    piles.columns[0].push_back(alaska::card(Suit::Clubs, Rank::Eight, true));
    piles.columns[0].push_back(alaska::card(Suit::Hearts, Rank::Seven, true));
    piles.columns[1].push_back(alaska::card(Suit::Hearts, Rank::Nine, true));
    alaska::Game game;
    alaska_test::load(game, piles, 0, 0, 0);
    CHECK(game.move(Place{Where::Column, 0}, 0, Place{Where::Column, 1}));
    CHECK(game.column(0).empty());
    CHECK(game.column(1).size() == 3);
    CHECK(game.column(1).back() == alaska::card(Suit::Hearts, Rank::Seven));
  }

  {
    Piles piles;
    piles.columns[0].push_back(alaska::card(Suit::Clubs, Rank::Five, false));
    piles.columns[0].push_back(alaska::card(Suit::Hearts, Rank::Ace, true));
    alaska::Game game;
    alaska_test::load(game, piles, 0, 0, 0);
    CHECK(!game.move(Place{Where::Column, 0}, 0, Place{Where::Foundation, 0}));
    CHECK(game.double_click(Place{Where::Column, 0}, 1));
    CHECK(game.foundation(0).size() == 1);
    CHECK(game.foundation(0).back().rank == Rank::Ace);
    CHECK(game.column(0).size() == 1);
    CHECK(game.column(0).back().up);
  }

  {
    Piles piles;
    piles.stock.push_back(alaska::card(Suit::Hearts, Rank::Ace));
    piles.stock.push_back(alaska::card(Suit::Spades, Rank::Two));
    piles.stock.push_back(alaska::card(Suit::Clubs, Rank::King));
    alaska::Game game;
    alaska_test::load(game, piles, 0, 0, 0);
    CHECK(game.draw(false));
    CHECK(game.stock().empty());
    CHECK(game.waste().size() == 3);
    CHECK(game.waste_visible() == 3);
    CHECK(game.passes() == 1);
    CHECK(game.waste()[0] == alaska::card(Suit::Clubs, Rank::King));
    CHECK(game.waste()[1] == alaska::card(Suit::Spades, Rank::Two));
    CHECK(game.waste().back() == alaska::card(Suit::Hearts, Rank::Ace));
    CHECK(game.waste().back().up);
    CHECK(game.clock_running());

    CHECK(game.undo());
    CHECK(game.stock().size() == 3);
    CHECK(game.waste().empty());
    CHECK(game.waste_visible() == 0);
    CHECK(game.passes() == 0);
    CHECK(!game.clock_running());
    CHECK(game.undo());
    CHECK(game.waste().size() == 3);
    CHECK(game.waste().back() == alaska::card(Suit::Hearts, Rank::Ace));

    CHECK(game.draw(false));
    CHECK(game.stock().size() == 3);
    CHECK(game.waste().empty());
    CHECK(game.waste_visible() == 0);
    CHECK(game.stock().back() == alaska::card(Suit::Clubs, Rank::King));
    CHECK(!game.stock().back().up);
  }

  {
    Piles piles;
    piles.stock.push_back(alaska::card(Suit::Hearts, Rank::Ace));
    piles.stock.push_back(alaska::card(Suit::Spades, Rank::Two));
    alaska::Game game;
    alaska_test::load(game, piles, 0, 0, 0);
    CHECK(game.draw(false));
    CHECK(game.waste_visible() == 2);
    CHECK(game.passes() == 1);
    CHECK(game.waste().back() == alaska::card(Suit::Hearts, Rank::Ace));
  }

  {
    Piles piles;
    piles.waste.push_back(alaska::card(Suit::Hearts, Rank::Ace, true));
    alaska::Game game;
    alaska_test::load(game, piles, 1, 0, 0);
    CHECK(game.double_click(Place{Where::Waste, 0}, 0));
    CHECK(game.foundation(0).size() == 1);
    CHECK(game.waste().empty());
    CHECK(game.waste_visible() == 0);
    CHECK(game.undo());
    CHECK(game.waste().size() == 1);
    CHECK(game.foundation(0).empty());
  }

  {
    Piles piles;
    piles.stock.push_back(alaska::card(Suit::Hearts, Rank::Ace));
    piles.stock.push_back(alaska::card(Suit::Hearts, Rank::Two));
    piles.stock.push_back(alaska::card(Suit::Hearts, Rank::Three));
    piles.stock.push_back(alaska::card(Suit::Spades, Rank::King));
    piles.stock.push_back(alaska::card(Suit::Hearts, Rank::Four));
    piles.stock.push_back(alaska::card(Suit::Hearts, Rank::Five));
    alaska::Game game;
    alaska_test::load(game, piles, 0, 0, 0);
    CHECK(game.draw(false));
    CHECK(game.draw(false));
    CHECK(game.waste().size() == 6);
    CHECK(game.waste_visible() == 3);
    CHECK(game.waste()[2] == alaska::card(Suit::Spades, Rank::King));
    CHECK(!game.move(Place{Where::Waste, 0}, 2, Place{Where::Column, 0}));
    CHECK(game.column(0).empty());
    CHECK(game.waste().size() == 6);
  }

  {
    Piles piles;
    piles.columns[0].push_back(alaska::card(Suit::Spades, Rank::Ace, true));
    alaska::Game game;
    alaska_test::load(game, piles, 0, 0, 0);
    CHECK(!game.move(Place{Where::Column, 0}, 0, Place{Where::Foundation, 0}));
    CHECK(game.foundation(0).empty());
    CHECK(game.double_click(Place{Where::Column, 0}, 0));
    CHECK(game.foundation(0).empty());
    CHECK(game.foundation(3).size() == 1);
    CHECK(game.foundation(3).back() == alaska::card(Suit::Spades, Rank::Ace));
  }

  {
    Piles piles;
    fill_suit(piles.foundations[0], Suit::Hearts, Rank::King);
    fill_suit(piles.foundations[1], Suit::Diamonds, Rank::King);
    fill_suit(piles.foundations[2], Suit::Clubs, Rank::King);
    fill_suit(piles.foundations[3], Suit::Spades, Rank::Queen);
    piles.waste.push_back(alaska::card(Suit::Spades, Rank::King, true));
    alaska::Game game;
    alaska_test::load(game, piles, 1, 0, 0);
    CHECK(game.move(Place{Where::Waste, 0}, 0, Place{Where::Foundation, 3}));
    CHECK(game.won());
    CHECK(!game.can_undo());
    CHECK(!game.clock_running());
    CHECK(!game.draw(false));
    CHECK(!game.move(Place{Where::Foundation, 3}, 12, Place{Where::Column, 0}));
    CHECK(!game.double_click(Place{Where::Foundation, 3}, 12));
    CHECK(game.foundation(3).size() == 13);
  }

  {
    alaska::Game game;
    game.deal(4);
    CHECK(game.draw(false));
    CHECK(game.can_undo());
    game.deal(9);
    CHECK(!game.can_undo());
    CHECK(!game.clock_running());
    CHECK(game.seconds() == 0);
    CHECK(game.stock().size() == 24);
  }

  {
    alaska::Game game;
    CHECK(!game.draw(false));
    CHECK(!game.can_undo());
  }

  {
    Piles piles;
    piles.waste.push_back(alaska::card(Suit::Spades, Rank::King, true));
    piles.waste.push_back(alaska::card(Suit::Hearts, Rank::Ace, true));
    piles.waste.push_back(alaska::card(Suit::Spades, Rank::Two, true));
    piles.waste.push_back(alaska::card(Suit::Diamonds, Rank::Three, true));
    piles.columns[0].push_back(alaska::card(Suit::Clubs, Rank::Four, true));
    alaska::Game game;
    alaska_test::load(game, piles, 3, 0, 0);
    CHECK(game.move(Place{Where::Waste, 0}, 3, Place{Where::Column, 0}));
    CHECK(game.waste_visible() == 2);
    CHECK(game.move(Place{Where::Waste, 0}, 2, Place{Where::Column, 0}));
    CHECK(game.waste_visible() == 1);
    CHECK(game.move(Place{Where::Waste, 0}, 1, Place{Where::Column, 0}));
    CHECK(game.waste().size() == 1);
    CHECK(game.waste().back() == alaska::card(Suit::Spades, Rank::King));
    CHECK(game.waste_visible() == 1);
    CHECK(game.move(Place{Where::Waste, 0}, 0, Place{Where::Column, 1}));
    CHECK(game.waste().empty());
    CHECK(game.waste_visible() == 0);
  }

  {
    Piles piles;
    piles.waste.push_back(alaska::card(Suit::Spades, Rank::King, true));
    piles.waste.push_back(alaska::card(Suit::Clubs, Rank::Ace, true));
    piles.waste.push_back(alaska::card(Suit::Hearts, Rank::Two, true));
    piles.columns[0].push_back(alaska::card(Suit::Clubs, Rank::Three, true));
    alaska::Game game;
    alaska_test::load(game, piles, 2, 0, 0);
    CHECK(game.move(Place{Where::Waste, 0}, 2, Place{Where::Column, 0}));
    CHECK(game.move(Place{Where::Waste, 0}, 1, Place{Where::Column, 0}));
    CHECK(game.waste().size() == 1);
    CHECK(game.waste_visible() == 1);
    CHECK(game.undo());
    CHECK(game.waste().size() == 2);
    CHECK(game.waste().back() == alaska::card(Suit::Clubs, Rank::Ace));
    CHECK(game.waste_visible() == 1);
    CHECK(game.column(0).back() == alaska::card(Suit::Hearts, Rank::Two));
  }

  {
    Piles piles;
    piles.waste.push_back(alaska::card(Suit::Spades, Rank::King, true));
    piles.waste.push_back(alaska::card(Suit::Hearts, Rank::Ace, true));
    piles.waste.push_back(alaska::card(Suit::Spades, Rank::Two, true));
    piles.waste.push_back(alaska::card(Suit::Diamonds, Rank::Three, true));
    piles.columns[0].push_back(alaska::card(Suit::Clubs, Rank::Four, true));
    piles.stock.push_back(alaska::card(Suit::Hearts, Rank::Five));
    piles.stock.push_back(alaska::card(Suit::Clubs, Rank::Six));
    piles.stock.push_back(alaska::card(Suit::Diamonds, Rank::Seven));
    alaska::Game game;
    alaska_test::load(game, piles, 3, 0, 0);
    CHECK(game.move(Place{Where::Waste, 0}, 3, Place{Where::Column, 0}));
    CHECK(game.move(Place{Where::Waste, 0}, 2, Place{Where::Column, 0}));
    CHECK(game.move(Place{Where::Waste, 0}, 1, Place{Where::Column, 0}));
    CHECK(game.waste_visible() == 1);
    CHECK(game.draw(false));
    CHECK(game.waste().size() == 4);
    CHECK(game.waste_visible() == 3);
    CHECK(game.waste().back() == alaska::card(Suit::Hearts, Rank::Five));
    CHECK(game.stock().empty());
  }

  {
    Piles piles;
    piles.waste.push_back(alaska::card(Suit::Spades, Rank::King, true));
    piles.waste.push_back(alaska::card(Suit::Hearts, Rank::Ace, true));
    piles.waste.push_back(alaska::card(Suit::Spades, Rank::Two, true));
    alaska::Game game;
    alaska_test::load(game, piles, 1, 0, 0);
    CHECK(game.draw(false));
    CHECK(game.waste().empty());
    CHECK(game.waste_visible() == 0);
    CHECK(game.stock().size() == 3);
    CHECK(game.stock().back() == alaska::card(Suit::Spades, Rank::King));
    CHECK(game.passes() == 0);
  }

  {
    Piles piles;
    piles.waste.push_back(alaska::card(Suit::Spades, Rank::King, true));
    piles.waste.push_back(alaska::card(Suit::Hearts, Rank::Ace, true));
    piles.columns[0].push_back(alaska::card(Suit::Clubs, Rank::Two, true));
    alaska::Game hidden;
    alaska_test::load(hidden, piles, 0, 0, 0);
    CHECK(!hidden.move(Place{Where::Waste, 0}, 1, Place{Where::Column, 0}));
    CHECK(hidden.waste().size() == 2);
    CHECK(hidden.waste_visible() == 0);
    alaska::Game showing;
    alaska_test::load(showing, piles, 1, 0, 0);
    CHECK(showing.move(Place{Where::Waste, 0}, 1, Place{Where::Column, 0}));
    CHECK(showing.waste().size() == 1);
    CHECK(showing.waste_visible() == 1);
    CHECK(showing.waste().back() == alaska::card(Suit::Spades, Rank::King));
  }

  return suite_test::done("m1-play");
}
