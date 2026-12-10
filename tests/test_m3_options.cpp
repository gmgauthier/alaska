/* SPDX-License-Identifier: Unlicense */

#include "check.hpp"
#include "game.hpp"
#include "position.hpp"

namespace {

bool dealt_shape(const alaska::Game& game)
{
  if (game.stock().size() != 24 || !game.waste().empty())
    return false;
  for (int i = 0; i < 7; ++i) {
    if (game.column(i).size() != static_cast<std::size_t>(i + 1))
      return false;
  }
  for (int i = 0; i < 4; ++i) {
    if (!game.foundation(i).empty())
      return false;
  }
  return true;
}

bool same_deal(const alaska::Game& a, const alaska::Game& b)
{
  if (!alaska_test::same_cards(a.stock(), b.stock()))
    return false;
  for (int i = 0; i < 7; ++i) {
    if (!alaska_test::same_cards(a.column(i), b.column(i)))
      return false;
  }
  return true;
}

}  // namespace

int main()
{
  using alaska::DrawCount;
  using alaska::Scoring;
  using alaska_test::Piles;

  {
    Piles piles;
    for (int i = 0; i < 5; ++i)
      piles.stock.push_back(alaska::card(alaska::Suit::Hearts, static_cast<alaska::Rank>(i + 1)));
    alaska::Game game;
    alaska_test::load(game, piles, 0, 0, 0);
    CHECK(game.options().draw == DrawCount::Three);
    CHECK(game.draw(true));
    CHECK(game.waste().size() == 1);
    CHECK(game.waste_visible() == 1);
    CHECK(game.stock().size() == 4);
    CHECK(game.passes() == 0);
    CHECK(game.waste().back() == alaska::card(alaska::Suit::Hearts, alaska::Rank::Five));
  }

  {
    Piles piles;
    piles.columns[0].push_back(alaska::card(alaska::Suit::Clubs, alaska::Rank::Ace, true));
    alaska::Game game;
    alaska_test::load(game, piles, 0, 0, 11);
    game.set_back(4);
    CHECK(game.options().back == 4);
    CHECK(game.column(0).size() == 1);
    CHECK(game.score() == 11);
    CHECK(!dealt_shape(game));
    game.set_back(99);
    CHECK(game.options().back == 0);
    CHECK(game.column(0).size() == 1);
    game.set_back(-3);
    CHECK(game.options().back == 0);
    CHECK(game.score() == 11);
  }

  {
    Piles piles;
    piles.columns[0].push_back(alaska::card(alaska::Suit::Clubs, alaska::Rank::Ace, true));
    alaska::Game game;
    alaska_test::load(game, piles, 0, 0, 11);
    alaska::Options next = game.options();
    next.outline = true;
    next.status_bar = false;
    next.keep_score = true;
    next.back = 6;
    game.set_options(next);
    CHECK(game.column(0).size() == 1);
    CHECK(game.score() == 11);
    CHECK(game.options().outline);
    CHECK(!game.options().status_bar);
    CHECK(game.options().keep_score);
    CHECK(game.options().back == 6);
    CHECK(!game.can_undo());
  }

  {
    alaska::Game game;
    game.deal(7);
    alaska::Options next = game.options();
    next.timed = false;
    game.set_options(next);
    CHECK(dealt_shape(game));
    CHECK(!game.options().timed);
    alaska::Game expected;
    expected.deal(8);
    CHECK(same_deal(game, expected));
    CHECK(game.draw(false));
    CHECK(!game.clock_running());
    game.tick();
    CHECK(game.seconds() == 0);
  }

  {
    Piles piles;
    piles.columns[3].push_back(alaska::card(alaska::Suit::Diamonds, alaska::Rank::King, true));
    alaska::Game game;
    alaska_test::load(game, piles, 0, 0, 4);
    alaska::Options next = game.options();
    next.draw = DrawCount::One;
    game.set_options(next);
    CHECK(dealt_shape(game));
    CHECK(game.score() == 0);
    CHECK(game.options().draw == DrawCount::One);
    alaska::Game expected;
    expected.deal(1);
    CHECK(same_deal(game, expected));
  }

  {
    alaska::Game game;
    alaska::Options next = game.options();
    next.scoring = Scoring::Vegas;
    next.back = 40;
    game.set_options(next);
    CHECK(game.options().back == 0);
    CHECK(game.options().scoring == Scoring::Vegas);
    CHECK(game.score() == -52);
    CHECK(dealt_shape(game));
  }

  return suite_test::done("m3-options");
}
