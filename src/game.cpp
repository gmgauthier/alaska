/* SPDX-License-Identifier: Unlicense */

#include "game.hpp"

#include <algorithm>
#include <random>

namespace alaska {
namespace {

bool same_place(Place a, Place b)
{
  return a.where == b.where && a.index == b.index;
}

}  // namespace

std::vector<Card>& Game::pile(Place place)
{
  if (place.where == Where::Waste)
    return waste_;
  if (place.where == Where::Foundation)
    return foundations_[place.index];
  if (place.where == Where::Column)
    return columns_[place.index];
  return stock_;
}

const std::vector<Card>& Game::pile(Place place) const
{
  return const_cast<Game*>(this)->pile(place);
}

Game::Snapshot Game::capture() const
{
  Snapshot snap;
  snap.stock = stock_;
  snap.waste = waste_;
  for (int i = 0; i < 7; ++i)
    snap.columns[i] = columns_[i];
  for (int i = 0; i < 4; ++i)
    snap.foundations[i] = foundations_[i];
  snap.waste_visible = waste_visible_;
  snap.passes = passes_;
  snap.score = score_;
  snap.clock_on = clock_on_;
  snap.won = won_;
  return snap;
}

void Game::apply(const Snapshot& snap)
{
  stock_ = snap.stock;
  waste_ = snap.waste;
  for (int i = 0; i < 7; ++i)
    columns_[i] = snap.columns[i];
  for (int i = 0; i < 4; ++i)
    foundations_[i] = snap.foundations[i];
  waste_visible_ = snap.waste_visible;
  passes_ = snap.passes;
  score_ = snap.score;
  clock_on_ = snap.clock_on;
  won_ = snap.won;
}

void Game::remember(const Snapshot& before)
{
  undo_ = before;
  undo_valid_ = true;
}

void Game::arm_clock()
{
  if (options_.timed && !won_)
    clock_on_ = true;
}

void Game::add_score(int delta)
{
  if (options_.scoring == Scoring::None || delta == 0)
    return;
  if (options_.scoring == Scoring::Standard) {
    if (delta < 0)
      score_ = std::max(0, score_ + delta);
    else
      score_ += delta;
    return;
  }
  if (delta < 0 && score_ >= -52)
    score_ = std::max(-52, score_ + delta);
  else
    score_ += delta;
}

void Game::finish_if_won()
{
  for (int i = 0; i < 4; ++i) {
    if (foundations_[i].size() != 13)
      return;
  }
  won_ = true;
  if (options_.timed && options_.scoring == Scoring::Standard && seconds_ > 0)
    score_ += 700000 / seconds_;
  clock_on_ = false;
  undo_valid_ = false;
}

void Game::deal(std::uint32_t seed)
{
  next_seed_ = seed + 1;
  std::vector<Card> deck;
  deck.reserve(52);
  for (int s = 0; s < 4; ++s) {
    for (int r = 1; r <= 13; ++r)
      deck.push_back(card(static_cast<Suit>(s), static_cast<Rank>(r)));
  }
  std::mt19937 rng(seed);
  std::shuffle(deck.begin(), deck.end(), rng);

  stock_.clear();
  waste_.clear();
  for (int i = 0; i < 7; ++i)
    columns_[i].clear();
  for (int i = 0; i < 4; ++i)
    foundations_[i].clear();

  for (int col = 0; col < 7; ++col) {
    for (int row = 0; row <= col; ++row) {
      Card dealt = deck.back();
      deck.pop_back();
      dealt.up = row == col;
      columns_[col].push_back(dealt);
    }
  }
  while (!deck.empty()) {
    stock_.push_back(deck.back());
    deck.pop_back();
  }

  waste_visible_ = 0;
  passes_ = 0;
  seconds_ = 0;
  clock_on_ = false;
  won_ = false;
  undo_valid_ = false;

  if (options_.scoring == Scoring::Vegas) {
    if (options_.keep_score && have_vegas_)
      score_ -= 52;
    else
      score_ = -52;
    have_vegas_ = true;
  } else {
    score_ = 0;
  }
}

void Game::load(const std::vector<Card>& stock, const std::vector<Card>& waste,
                const std::vector<Card> columns[7], const std::vector<Card> foundations[4],
                int waste_visible, int passes, int score)
{
  stock_ = stock;
  waste_ = waste;
  for (int i = 0; i < 7; ++i)
    columns_[i] = columns[i];
  for (int i = 0; i < 4; ++i)
    foundations_[i] = foundations[i];
  waste_visible_ = waste_visible;
  passes_ = passes;
  score_ = score;
  seconds_ = 0;
  clock_on_ = false;
  won_ = false;
  undo_valid_ = false;
}

bool Game::recycle()
{
  if (won_ || waste_.empty())
    return false;
  if (options_.scoring == Scoring::Vegas) {
    const int limit = options_.draw == DrawCount::Three ? 3 : 1;
    if (passes_ >= limit)
      return false;
  }

  const Snapshot before = capture();
  if (options_.scoring == Scoring::Standard) {
    if (options_.draw == DrawCount::Three && passes_ >= 3)
      add_score(-20);
    else if (options_.draw == DrawCount::One && passes_ >= 1)
      add_score(-100);
  }

  while (!waste_.empty()) {
    Card taken = waste_.back();
    waste_.pop_back();
    taken.up = false;
    stock_.push_back(taken);
  }
  waste_visible_ = 0;
  remember(before);
  arm_clock();
  return true;
}

bool Game::draw(bool force_one)
{
  if (won_)
    return false;
  if (stock_.empty())
    return recycle();

  const Snapshot before = capture();
  const int want = (force_one || options_.draw == DrawCount::One) ? 1 : 3;
  const int n = std::min(want, static_cast<int>(stock_.size()));
  for (int i = 0; i < n; ++i) {
    Card taken = stock_.back();
    stock_.pop_back();
    taken.up = true;
    waste_.push_back(taken);
  }
  waste_visible_ = n;
  if (stock_.empty())
    ++passes_;
  remember(before);
  arm_clock();
  return true;
}

bool Game::can_move(Place from, int index, Place to) const
{
  if (won_ || same_place(from, to))
    return false;
  if (from.where == Where::Stock || to.where == Where::Stock || to.where == Where::Waste)
    return false;
  if (from.where == Where::Foundation && (from.index < 0 || from.index > 3))
    return false;
  if (from.where == Where::Column && (from.index < 0 || from.index > 6))
    return false;
  if (to.where == Where::Foundation && (to.index < 0 || to.index > 3))
    return false;
  if (to.where == Where::Column && (to.index < 0 || to.index > 6))
    return false;

  const std::vector<Card>& src = pile(from);
  const std::vector<Card>& dst = pile(to);
  if (index < 0 || index >= static_cast<int>(src.size()))
    return false;

  const int count = static_cast<int>(src.size()) - index;
  if (from.where == Where::Waste) {
    if (waste_visible_ <= 0 || index != static_cast<int>(src.size()) - 1)
      return false;
  }
  if (from.where == Where::Foundation && index != static_cast<int>(src.size()) - 1)
    return false;
  if (from.where == Where::Column) {
    for (int i = index; i < static_cast<int>(src.size()); ++i) {
      if (!src[static_cast<std::size_t>(i)].up)
        return false;
    }
  }
  if (count != 1 && (from.where != Where::Column || to.where != Where::Column))
    return false;

  const Card& lead = src[static_cast<std::size_t>(index)];
  if (to.where == Where::Foundation) {
    if (dst.empty()) {
      if (lead.rank != Rank::Ace || lead.suit != static_cast<Suit>(to.index))
        return false;
    } else {
      const Card& top = dst.back();
      if (top.suit != lead.suit || rank_value(lead.rank) != rank_value(top.rank) + 1)
        return false;
    }
  } else if (dst.empty()) {
    if (lead.rank != Rank::King)
      return false;
  } else {
    const Card& top = dst.back();
    if (is_red(top.suit) == is_red(lead.suit) || rank_value(lead.rank) != rank_value(top.rank) - 1)
      return false;
  }
  return true;
}

bool Game::move(Place from, int index, Place to)
{
  if (!can_move(from, index, to))
    return false;

  std::vector<Card>& src = pile(from);
  std::vector<Card>& dst = pile(to);
  const Snapshot before = capture();
  std::vector<Card> moving(src.begin() + index, src.end());
  src.erase(src.begin() + index, src.end());
  if (from.where == Where::Waste) {
    waste_visible_ = std::max(0, waste_visible_ - 1);
    // The fan is gone, but older waste cards are still there. Show that top card.
    if (waste_visible_ == 0 && !waste_.empty())
      waste_visible_ = 1;
  }

  bool flipped = false;
  if (from.where == Where::Column && !src.empty() && !src.back().up) {
    src.back().up = true;
    flipped = true;
  }
  dst.insert(dst.end(), moving.begin(), moving.end());

  if (options_.scoring == Scoring::Standard) {
    if (from.where == Where::Waste && to.where == Where::Column)
      add_score(5);
    if (to.where == Where::Foundation)
      add_score(10);
    if (from.where == Where::Foundation && to.where == Where::Column)
      add_score(-15);
    if (flipped)
      add_score(5);
  } else if (options_.scoring == Scoring::Vegas) {
    if (to.where == Where::Foundation)
      add_score(5);
    if (from.where == Where::Foundation && to.where == Where::Column)
      add_score(-5);
  }

  remember(before);
  arm_clock();
  finish_if_won();
  return true;
}

bool Game::double_click(Place from, int index)
{
  if (from.where != Where::Waste && from.where != Where::Column && from.where != Where::Foundation)
    return false;
  const std::vector<Card>& src = pile(from);
  if (index < 0 || index != static_cast<int>(src.size()) - 1)
    return false;
  const Card& lead = src.back();
  for (int i = 0; i < 4; ++i) {
    Place to{Where::Foundation, i};
    if (same_place(from, to))
      continue;
    const std::vector<Card>& dst = foundations_[i];
    const bool legal = dst.empty() ? lead.rank == Rank::Ace && lead.suit == static_cast<Suit>(i)
                                   : dst.back().suit == lead.suit &&
                                         rank_value(lead.rank) == rank_value(dst.back().rank) + 1;
    if (legal)
      return move(from, index, to);
  }
  return false;
}

bool Game::undo()
{
  if (!undo_valid_ || won_)
    return false;
  const Snapshot current = capture();
  apply(undo_);
  undo_ = current;
  return true;
}

void Game::tick()
{
  if (!clock_on_ || won_)
    return;
  ++seconds_;
  if (options_.timed && options_.scoring == Scoring::Standard && seconds_ % 10 == 0)
    add_score(-2);
}

void Game::set_options(const Options& next, bool deal_now)
{
  Options incoming = next;
  if (incoming.back < 0 || incoming.back > 11)
    incoming.back = 0;
  const bool redeal = incoming.draw != options_.draw || incoming.timed != options_.timed ||
                      incoming.scoring != options_.scoring;
  if (options_.scoring == Scoring::Vegas && incoming.scoring != Scoring::Vegas)
    have_vegas_ = false;
  options_ = incoming;
  if (redeal && deal_now)
    deal(next_seed_);
}

void Game::restore_vegas(int score)
{
  score_ = score;
  have_vegas_ = true;
}

void Game::set_back(int back)
{
  if (back < 0 || back > 11)
    back = 0;
  options_.back = back;
}

}  // namespace alaska
