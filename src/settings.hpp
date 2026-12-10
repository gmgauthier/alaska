/* SPDX-License-Identifier: Unlicense */

#pragma once

#include "game.hpp"

#include <string>

namespace alaska {

/* ~/.config/alaska/alaska.ini. A missing file is the defaults. A broken value falls back per key. */
struct Settings {
  Options options;
  bool have_vegas = false;
  int vegas_score = 0;
  bool have_size = false;
  int width = 0;
  int height = 0;
  bool have_position = false;
  int x = 0;
  int y = 0;

  void load(const std::string& path = {});
  void save(const std::string& path = {}) const;
};

}  // namespace alaska
