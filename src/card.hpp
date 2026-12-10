/* SPDX-License-Identifier: Unlicense */

#pragma once

#include <cstdint>

namespace alaska {

enum class Suit : std::uint8_t { Hearts, Diamonds, Clubs, Spades };
enum class Rank : std::uint8_t {
  Ace = 1,
  Two,
  Three,
  Four,
  Five,
  Six,
  Seven,
  Eight,
  Nine,
  Ten,
  Jack,
  Queen,
  King
};

struct Card {
  Suit suit = Suit::Hearts;
  Rank rank = Rank::Ace;
  bool up = false;

  bool operator==(const Card& other) const
  {
    return suit == other.suit && rank == other.rank;
  }
};

inline bool is_red(Suit suit)
{
  return suit == Suit::Hearts || suit == Suit::Diamonds;
}

inline int rank_value(Rank rank)
{
  return static_cast<int>(rank);
}

inline Card card(Suit suit, Rank rank, bool up = false)
{
  return Card{suit, rank, up};
}

}  // namespace alaska
