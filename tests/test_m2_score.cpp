/* SPDX-License-Identifier: Unlicense */

#include "check.hpp"
#include "game.hpp"
#include "position.hpp"

namespace {

void fill_suit(std::vector<alaska::Card>& pile, alaska::Suit suit, alaska::Rank last)
{
  for (int r = 1; r <= static_cast<int>(last); ++r)
    pile.push_back(alaska::card(suit, static_cast<alaska::Rank>(r), true));
}

std::vector<alaska::Card> hearts_stock(int n)
{
  std::vector<alaska::Card> stock;
  for (int i = 0; i < n; ++i)
    stock.push_back(alaska::card(alaska::Suit::Hearts, static_cast<alaska::Rank>((i % 13) + 1)));
  return stock;
}

void empty_stock(alaska::Game& game, int draws)
{
  for (int i = 0; i < draws; ++i)
    CHECK(game.draw(false));
  CHECK(game.stock().empty());
}

}  // namespace

int main()
{
  using alaska::Place;
  using alaska::Rank;
  using alaska::Scoring;
  using alaska::Suit;
  using alaska::Where;
  using alaska_test::Piles;

  {
    Piles piles;
    piles.waste.push_back(alaska::card(Suit::Hearts, Rank::Nine, true));
    piles.columns[0].push_back(alaska::card(Suit::Clubs, Rank::Ten, true));
    alaska::Game game;
    alaska_test::load(game, piles, 1, 0, 0);
    CHECK(game.move(Place{Where::Waste, 0}, 0, Place{Where::Column, 0}));
    CHECK(game.score() == 5);
  }

  {
    Piles piles;
    piles.waste.push_back(alaska::card(Suit::Hearts, Rank::Ace, true));
    alaska::Game game;
    alaska_test::load(game, piles, 1, 0, 0);
    CHECK(game.move(Place{Where::Waste, 0}, 0, Place{Where::Foundation, 0}));
    CHECK(game.score() == 10);
  }

  {
    Piles piles;
    piles.columns[0].push_back(alaska::card(Suit::Clubs, Rank::Five, false));
    piles.columns[0].push_back(alaska::card(Suit::Hearts, Rank::Ace, true));
    alaska::Game game;
    alaska_test::load(game, piles, 0, 0, 0);
    CHECK(game.double_click(Place{Where::Column, 0}, 1));
    CHECK(game.column(0).back().up);
    CHECK(game.score() == 15);
  }

  {
    Piles piles;
    piles.columns[0].push_back(alaska::card(Suit::Clubs, Rank::Five, false));
    piles.columns[0].push_back(alaska::card(Suit::Hearts, Rank::Eight, true));
    piles.columns[1].push_back(alaska::card(Suit::Spades, Rank::Nine, true));
    alaska::Game game;
    alaska_test::load(game, piles, 0, 0, 0);
    CHECK(game.move(Place{Where::Column, 0}, 1, Place{Where::Column, 1}));
    CHECK(game.score() == 5);
  }

  {
    Piles piles;
    piles.foundations[0].push_back(alaska::card(Suit::Hearts, Rank::Ace, true));
    piles.columns[0].push_back(alaska::card(Suit::Clubs, Rank::Two, true));
    alaska::Game game;
    alaska_test::load(game, piles, 0, 0, 10);
    CHECK(game.move(Place{Where::Foundation, 0}, 0, Place{Where::Column, 0}));
    CHECK(game.score() == 0);
    alaska_test::load(game, piles, 0, 0, 30);
    CHECK(game.move(Place{Where::Foundation, 0}, 0, Place{Where::Column, 0}));
    CHECK(game.score() == 15);
  }

  {
    Piles piles;
    piles.stock = hearts_stock(9);
    alaska::Game game;
    alaska_test::load(game, piles, 0, 0, 40);
    empty_stock(game, 3);
    CHECK(game.passes() == 1);
    CHECK(game.draw(false));
    CHECK(game.score() == 40);
    CHECK(game.stock().size() == 9);
    empty_stock(game, 3);
    CHECK(game.passes() == 2);
    CHECK(game.draw(false));
    CHECK(game.score() == 40);
    empty_stock(game, 3);
    CHECK(game.passes() == 3);
    CHECK(game.score() == 40);
    CHECK(game.draw(false));
    CHECK(game.score() == 20);
    CHECK(game.stock().size() == 9);
    CHECK(game.undo());
    CHECK(game.score() == 40);
    CHECK(game.waste().size() == 9);
  }

  {
    alaska::Options options;
    options.draw = alaska::DrawCount::One;
    alaska::Game game;
    game.set_options(options);
    Piles piles;
    piles.stock = hearts_stock(1);
    alaska_test::load(game, piles, 0, 0, 200);
    CHECK(game.draw(false));
    CHECK(game.passes() == 1);
    CHECK(game.score() == 200);
    CHECK(game.draw(false));
    CHECK(game.score() == 100);
    CHECK(game.draw(false));
    CHECK(game.passes() == 2);
    CHECK(game.draw(false));
    CHECK(game.score() == 0);
    CHECK(game.draw(false));
    CHECK(game.draw(false));
    CHECK(game.score() == 0);
  }

  {
    alaska::Options options;
    options.scoring = Scoring::Vegas;
    alaska::Game game;
    game.set_options(options);
    Piles piles;
    piles.stock = hearts_stock(9);
    alaska_test::load(game, piles, 0, 0, -52);
    empty_stock(game, 3);
    CHECK(game.draw(false));
    CHECK(game.passes() == 1);
    empty_stock(game, 3);
    CHECK(game.draw(false));
    CHECK(game.passes() == 2);
    empty_stock(game, 3);
    CHECK(game.passes() == 3);
    const int score = game.score();
    CHECK(!game.draw(false));
    CHECK(game.passes() == 3);
    CHECK(game.score() == score);
    CHECK(game.waste().size() == 9);
    CHECK(game.can_undo());
    CHECK(game.undo());
    CHECK(game.stock().size() == 3);
    CHECK(game.passes() == 2);
  }

  {
    alaska::Options options;
    options.scoring = Scoring::Vegas;
    options.draw = alaska::DrawCount::One;
    alaska::Game game;
    game.set_options(options);
    Piles piles;
    piles.stock = hearts_stock(1);
    alaska_test::load(game, piles, 0, 0, -52);
    CHECK(game.draw(false));
    CHECK(game.passes() == 1);
    CHECK(game.can_undo());
    CHECK(!game.draw(false));
    CHECK(game.passes() == 1);
    CHECK(game.waste().size() == 1);
    CHECK(game.stock().empty());
    CHECK(game.score() == -52);
    CHECK(game.undo());
    CHECK(game.stock().size() == 1);
    CHECK(game.waste().empty());
    CHECK(game.passes() == 0);
  }

  {
    alaska::Options options;
    options.scoring = Scoring::Vegas;
    options.keep_score = false;
    alaska::Game game;
    game.set_options(options);
    CHECK(game.score() == -52);
    Piles piles;
    piles.waste.push_back(alaska::card(Suit::Hearts, Rank::Ace, true));
    alaska_test::load(game, piles, 1, 0, -52);
    CHECK(game.move(Place{Where::Waste, 0}, 0, Place{Where::Foundation, 0}));
    CHECK(game.score() == -47);
    game.deal(3);
    CHECK(game.score() == -52);
  }

  {
    alaska::Options options;
    options.scoring = Scoring::Vegas;
    options.keep_score = true;
    alaska::Game game;
    game.set_options(options);
    CHECK(game.score() == -52);
    Piles piles;
    piles.waste.push_back(alaska::card(Suit::Hearts, Rank::Ace, true));
    alaska_test::load(game, piles, 1, 0, -52);
    CHECK(game.move(Place{Where::Waste, 0}, 0, Place{Where::Foundation, 0}));
    CHECK(game.score() == -47);
    game.deal(8);
    CHECK(game.score() == -99);

    alaska::Options standard;
    standard.keep_score = true;
    game.set_options(standard);
    CHECK(game.score() == 0);
    alaska::Options vegas = options;
    game.set_options(vegas);
    CHECK(game.score() == -52);
  }

  {
    alaska::Options options;
    options.scoring = Scoring::Vegas;
    alaska::Game game;
    game.set_options(options);
    Piles piles;
    piles.foundations[0].push_back(alaska::card(Suit::Hearts, Rank::King, true));
    alaska_test::load(game, piles, 0, 0, -52);
    CHECK(game.move(Place{Where::Foundation, 0}, 0, Place{Where::Column, 0}));
    CHECK(game.score() == -52);
    alaska_test::load(game, piles, 0, 0, -47);
    CHECK(game.move(Place{Where::Foundation, 0}, 0, Place{Where::Column, 0}));
    CHECK(game.score() == -52);
    alaska_test::load(game, piles, 0, 0, -100);
    CHECK(game.move(Place{Where::Foundation, 0}, 0, Place{Where::Column, 0}));
    CHECK(game.score() == -105);
  }

  {
    alaska::Options options;
    options.scoring = Scoring::None;
    alaska::Game game;
    game.set_options(options);
    Piles piles;
    piles.waste.push_back(alaska::card(Suit::Hearts, Rank::Ace, true));
    piles.stock = hearts_stock(3);
    alaska_test::load(game, piles, 1, 0, 7);
    CHECK(game.move(Place{Where::Waste, 0}, 0, Place{Where::Foundation, 0}));
    CHECK(game.score() == 7);
    for (int i = 0; i < 6; ++i)
      CHECK(game.draw(false));
    CHECK(game.score() == 7);
    CHECK(game.passes() >= 3);
  }

  {
    alaska::Game game;
    game.deal(1);
    game.tick();
    CHECK(game.seconds() == 0);
    CHECK(!game.clock_running());
    Piles piles;
    piles.stock = hearts_stock(3);
    alaska_test::load(game, piles, 0, 0, 40);
    CHECK(game.draw(false));
    CHECK(game.clock_running());
    for (int i = 0; i < 9; ++i)
      game.tick();
    CHECK(game.seconds() == 9);
    CHECK(game.score() == 40);
    game.tick();
    CHECK(game.seconds() == 10);
    CHECK(game.score() == 38);
    CHECK(game.undo());
    CHECK(game.score() == 40);
    CHECK(game.seconds() == 10);
    CHECK(!game.clock_running());
    game.tick();
    CHECK(game.seconds() == 10);
  }

  {
    Piles piles;
    fill_suit(piles.foundations[0], Suit::Hearts, Rank::Queen);
    fill_suit(piles.foundations[1], Suit::Diamonds, Rank::King);
    fill_suit(piles.foundations[2], Suit::Clubs, Rank::King);
    fill_suit(piles.foundations[3], Suit::Spades, Rank::Queen);
    piles.columns[0].push_back(alaska::card(Suit::Hearts, Rank::King, true));
    piles.waste.push_back(alaska::card(Suit::Spades, Rank::King, true));
    alaska::Game game;
    alaska_test::load(game, piles, 1, 0, 0);
    CHECK(game.move(Place{Where::Column, 0}, 0, Place{Where::Column, 1}));
    CHECK(game.clock_running());
    CHECK(!game.won());
    game.tick();
    CHECK(game.seconds() == 1);
    CHECK(game.move(Place{Where::Waste, 0}, 0, Place{Where::Foundation, 3}));
    CHECK(game.score() == 10);
    CHECK(!game.won());
    CHECK(game.move(Place{Where::Column, 1}, 0, Place{Where::Foundation, 0}));
    CHECK(game.won());
    CHECK(game.score() == 700020);
    CHECK(!game.clock_running());
    CHECK(!game.can_undo());
    game.tick();
    CHECK(game.seconds() == 1);
  }

  {
    Piles piles;
    fill_suit(piles.foundations[0], Suit::Hearts, Rank::Queen);
    fill_suit(piles.foundations[1], Suit::Diamonds, Rank::King);
    fill_suit(piles.foundations[2], Suit::Clubs, Rank::King);
    fill_suit(piles.foundations[3], Suit::Spades, Rank::Queen);
    piles.columns[0].push_back(alaska::card(Suit::Hearts, Rank::King, true));
    piles.waste.push_back(alaska::card(Suit::Spades, Rank::King, true));
    alaska::Game game;
    alaska_test::load(game, piles, 1, 0, 0);
    CHECK(game.move(Place{Where::Waste, 0}, 0, Place{Where::Foundation, 3}));
    CHECK(game.move(Place{Where::Column, 0}, 0, Place{Where::Foundation, 0}));
    CHECK(game.won());
    CHECK(game.seconds() == 0);
    CHECK(game.score() == 20);
  }

  {
    alaska::Options options;
    options.scoring = Scoring::Vegas;
    alaska::Game game;
    game.set_options(options);
    Piles piles;
    fill_suit(piles.foundations[0], Suit::Hearts, Rank::Queen);
    fill_suit(piles.foundations[1], Suit::Diamonds, Rank::King);
    fill_suit(piles.foundations[2], Suit::Clubs, Rank::King);
    fill_suit(piles.foundations[3], Suit::Spades, Rank::Queen);
    piles.waste.push_back(alaska::card(Suit::Spades, Rank::King, true));
    piles.columns[0].push_back(alaska::card(Suit::Hearts, Rank::King, true));
    alaska_test::load(game, piles, 1, 0, -52);
    CHECK(game.move(Place{Where::Waste, 0}, 0, Place{Where::Foundation, 3}));
    CHECK(game.move(Place{Where::Column, 0}, 0, Place{Where::Foundation, 0}));
    CHECK(game.won());
    CHECK(game.score() == -42);
  }

  {
    alaska::Options options;
    options.scoring = Scoring::Vegas;
    options.keep_score = true;
    alaska::Game game;
    game.restore_vegas(-47);
    game.set_options(options, false);
    game.deal(4);
    CHECK(game.score() == -99);
    CHECK(game.stock().size() == 24);
  }

  {
    alaska::Game game;
    game.deal(4);
    const alaska::Card top = game.column(0).back();
    const std::size_t stock = game.stock().size();
    alaska::Options vegas;
    vegas.scoring = Scoring::Vegas;
    vegas.keep_score = true;
    game.set_options(vegas, false);
    CHECK(game.column(0).back() == top);
    CHECK(game.stock().size() == stock);
    CHECK(game.score() == 0);
    CHECK(game.options().scoring == Scoring::Vegas);
    CHECK(game.options().keep_score);
    game.deal(4);
    CHECK(game.score() == -52);
    CHECK(game.stock().size() == 24);
  }

  return suite_test::done("m2-score");
}
