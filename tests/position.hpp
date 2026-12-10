/* SPDX-License-Identifier: Unlicense */

#pragma once

#include "card.hpp"
#include "game.hpp"

#include <vector>

namespace alaska_test {

struct Piles {
  std::vector<alaska::Card> stock;
  std::vector<alaska::Card> waste;
  std::vector<alaska::Card> columns[7];
  std::vector<alaska::Card> foundations[4];
};

inline void load(alaska::Game& game, const Piles& piles, int waste_visible, int passes, int score)
{
  game.load(piles.stock, piles.waste, piles.columns, piles.foundations, waste_visible, passes,
            score);
}

inline bool same_cards(const std::vector<alaska::Card>& a, const std::vector<alaska::Card>& b)
{
  if (a.size() != b.size())
    return false;
  for (std::size_t i = 0; i < a.size(); ++i) {
    if (!(a[i] == b[i]) || a[i].up != b[i].up)
      return false;
  }
  return true;
}

}  // namespace alaska_test
