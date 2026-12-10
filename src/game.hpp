/* SPDX-License-Identifier: Unlicense */

#pragma once

#include "card.hpp"

#include <cstdint>
#include <vector>

namespace alaska {

enum class Scoring { Standard, Vegas, None };
enum class DrawCount { One, Three };

enum class Where { Stock, Waste, Foundation, Column };

struct Place {
  Where where = Where::Stock;
  int index = 0;
};

struct Options {
  DrawCount draw = DrawCount::Three;
  Scoring scoring = Scoring::Standard;
  bool timed = true;
  bool status_bar = true;
  bool keep_score = false;
  bool outline = false;
  int back = 0;
};

/* Headless Klondike. The window draws this. It does not know about GTK. */
class Game {
 public:
  void deal(std::uint32_t seed);
  void load(const std::vector<Card>& stock, const std::vector<Card>& waste,
            const std::vector<Card> columns[7], const std::vector<Card> foundations[4],
            int waste_visible, int passes, int score);

  bool draw(bool force_one);
  bool can_move(Place from, int index, Place to) const;
  bool move(Place from, int index, Place to);
  bool double_click(Place from, int index);
  bool undo();

  void tick();
  void set_options(const Options& next, bool deal_now = true);
  void restore_vegas(int score);
  void set_back(int back);

  const std::vector<Card>& stock() const
  {
    return stock_;
  }
  const std::vector<Card>& waste() const
  {
    return waste_;
  }
  const std::vector<Card>& column(int index) const
  {
    return columns_[index];
  }
  const std::vector<Card>& foundation(int index) const
  {
    return foundations_[index];
  }
  int waste_visible() const
  {
    return waste_visible_;
  }
  int passes() const
  {
    return passes_;
  }
  int score() const
  {
    return score_;
  }
  int seconds() const
  {
    return seconds_;
  }
  bool clock_running() const
  {
    return clock_on_;
  }
  bool won() const
  {
    return won_;
  }
  bool can_undo() const
  {
    return undo_valid_;
  }
  const Options& options() const
  {
    return options_;
  }

 private:
  struct Snapshot {
    std::vector<Card> stock;
    std::vector<Card> waste;
    std::vector<Card> columns[7];
    std::vector<Card> foundations[4];
    int waste_visible = 0;
    int passes = 0;
    int score = 0;
    bool clock_on = false;
    bool won = false;
  };

  std::vector<Card>& pile(Place place);
  const std::vector<Card>& pile(Place place) const;
  Snapshot capture() const;
  void apply(const Snapshot& snap);
  void remember(const Snapshot& before);
  void arm_clock();
  void add_score(int delta);
  void finish_if_won();
  bool recycle();

  Options options_;
  std::vector<Card> stock_;
  std::vector<Card> waste_;
  std::vector<Card> columns_[7];
  std::vector<Card> foundations_[4];
  int waste_visible_ = 0;
  int passes_ = 0;
  int score_ = 0;
  int seconds_ = 0;
  bool clock_on_ = false;
  bool won_ = false;
  bool undo_valid_ = false;
  bool have_vegas_ = false;
  std::uint32_t next_seed_ = 1;
  Snapshot undo_;
};

}  // namespace alaska
