/* SPDX-License-Identifier: Unlicense */

#include "bounce.hpp"
#include "card_back.hpp"
#include "check.hpp"
#include "game.hpp"

#include <vector>

int main()
{
  using alaska::Card;
  using alaska::Place;
  using alaska::Rank;
  using alaska::Suit;
  using alaska::Where;

  CHECK(!alaska::back_animates(0));
  CHECK(!alaska::back_animates(7));
  CHECK(alaska::back_animates(8));
  CHECK(alaska::back_animates(9));
  CHECK(alaska::back_animates(10));
  CHECK(alaska::back_animates(11));
  CHECK(!alaska::back_animates(12));
  CHECK(alaska::back_continuous(8));
  CHECK(alaska::back_continuous(9));
  CHECK(!alaska::back_continuous(10));
  CHECK(!alaska::back_continuous(11));

  CHECK(alaska::gag_unit(0, 30, 2) == 0);
  CHECK(alaska::gag_unit(1, 30, 2) == 0.5);
  CHECK(alaska::gag_unit(2, 30, 2) == -1);
  CHECK(alaska::gag_unit(5, 30, 2) == -1);
  CHECK(alaska::gag_unit(31, 30, 2) == 0.5);
  CHECK(alaska::gag_unit(0, 15, 1.5) == 0);
  CHECK(alaska::gag_unit(1.5, 15, 1.5) == -1);
  CHECK(alaska::gag_unit(16.5, 15, 1.5) == -1);

  const alaska::BounceSpot parked = alaska::bounce_spot(0, 0, 100, 40, 400, 760);
  CHECK(!parked.gone);
  CHECK(!parked.resting);
  CHECK(parked.x == 100);
  CHECK(parked.y == 40);

  const alaska::BounceSpot falling = alaska::bounce_spot(0, 0.05, 100, 40, 400, 760);
  CHECK(falling.gone);
  CHECK(!falling.resting);
  CHECK(falling.y > 40);
  CHECK(falling.y < 400);

  const alaska::BounceSpot later = alaska::bounce_spot(10, 0.2, 100, 40, 400, 760);
  CHECK(!later.gone);
  CHECK(later.y == 40);

  const alaska::BounceSpot rested = alaska::bounce_spot(0, 2, 100, 40, 400, 760);
  CHECK(rested.gone);
  CHECK(rested.resting);
  CHECK(rested.y == 400);
  CHECK(rested.x >= 4);
  CHECK(rested.x <= 760 - alaska::kCardW - 4);

  const alaska::BounceSpot last = alaska::bounce_spot(51, 8, 400, 40, 400, 760);
  CHECK(last.gone);
  CHECK(last.resting);
  CHECK(last.y == 400);
  CHECK(last.x >= 4);
  CHECK(last.x <= 760 - alaska::kCardW - 4);

  CHECK(!alaska::bounce_finished(1));
  CHECK(alaska::bounce_finished(7));

  std::vector<Card> columns[7];
  std::vector<Card> foundations[4];
  columns[0].push_back(alaska::card(Suit::Spades, Rank::King, true));
  columns[1].push_back(alaska::card(Suit::Hearts, Rank::Queen, true));
  foundations[0].push_back(alaska::card(Suit::Hearts, Rank::Ace, true));
  alaska::Game game;
  game.load({}, {}, columns, foundations, 0, 0, 0);
  const Place king{Where::Column, 0};
  const Place queen{Where::Column, 1};
  const Place hearts{Where::Foundation, 0};
  const Place diamonds{Where::Foundation, 1};
  CHECK(game.can_move(queen, 0, king));
  CHECK(!game.can_move(king, 0, queen));
  CHECK(!game.can_move(king, 0, king));
  CHECK(!game.can_move(queen, 0, hearts));
  CHECK(game.column(0).size() == 1);
  CHECK(game.column(1).size() == 1);
  CHECK(game.score() == 0);
  CHECK(!game.can_undo());

  std::vector<Card> waste;
  waste.push_back(alaska::card(Suit::Hearts, Rank::Two, true));
  alaska::Game from_waste;
  std::vector<Card> empty_columns[7];
  std::vector<Card> aces[4];
  aces[0].push_back(alaska::card(Suit::Hearts, Rank::Ace, true));
  from_waste.load({}, waste, empty_columns, aces, 1, 0, 0);
  CHECK(from_waste.can_move(Place{Where::Waste, 0}, 0, hearts));
  CHECK(!from_waste.can_move(Place{Where::Waste, 0}, 0, diamonds));
  CHECK(from_waste.waste().size() == 1);
  CHECK(!from_waste.can_undo());

  return suite_test::done("m3-finish");
}
