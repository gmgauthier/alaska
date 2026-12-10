/* SPDX-License-Identifier: Unlicense */

#include "settings.hpp"

#include <glib.h>
#include <glibmm/keyfile.h>
#include <glibmm/miscutils.h>

#include <sys/stat.h>

#include <exception>
#include <string>

namespace alaska {
namespace {

const char* kGroup = "alaska";

std::string config_dir()
{
  return Glib::build_filename(Glib::get_user_config_dir(), "alaska");
}

std::string config_path()
{
  return Glib::build_filename(config_dir(), "alaska.ini");
}

std::string file_of(const std::string& path)
{
  return path.empty() ? config_path() : path;
}

bool get_bool(Glib::KeyFile& kf, const char* key, bool fallback)
{
  try {
    if (kf.has_key(kGroup, key))
      return kf.get_boolean(kGroup, key);
  } catch (const Glib::Error&) {
  }
  return fallback;
}

std::string get_str(Glib::KeyFile& kf, const char* key)
{
  try {
    if (kf.has_key(kGroup, key))
      return kf.get_string(kGroup, key);
  } catch (const Glib::Error&) {
  }
  return {};
}

bool parse_int(const std::string& text, int& out)
{
  if (text.empty())
    return false;
  try {
    std::size_t used = 0;
    const int value = std::stoi(text, &used);
    if (used != text.size())
      return false;
    out = value;
    return true;
  } catch (const std::exception&) {
    return false;
  }
}

}  // namespace

void Settings::load(const std::string& path)
{
  options = Options();
  have_vegas = false;
  vegas_score = 0;
  have_size = false;
  width = 0;
  height = 0;
  have_position = false;
  x = 0;
  y = 0;

  Glib::KeyFile kf;
  try {
    kf.load_from_file(file_of(path));
  } catch (const Glib::Error&) {
    return;
  }
  if (!kf.has_group(kGroup))
    return;

  int draw = 3;
  if (!parse_int(get_str(kf, "draw"), draw) || (draw != 1 && draw != 3))
    draw = 3;
  options.draw = draw == 1 ? DrawCount::One : DrawCount::Three;

  const std::string scoring = get_str(kf, "scoring");
  if (scoring == "vegas")
    options.scoring = Scoring::Vegas;
  else if (scoring == "none")
    options.scoring = Scoring::None;
  else
    options.scoring = Scoring::Standard;

  options.timed = get_bool(kf, "timed", true);
  options.status_bar = get_bool(kf, "status_bar", true);
  options.keep_score = get_bool(kf, "keep_score", false);
  options.outline = get_bool(kf, "outline_dragging", false);

  int back = 0;
  if (!parse_int(get_str(kf, "back"), back) || back < 0 || back > 11)
    back = 0;
  options.back = back;

  int saved = 0;
  if (options.scoring == Scoring::Vegas && options.keep_score &&
      parse_int(get_str(kf, "vegas_score"), saved)) {
    have_vegas = true;
    vegas_score = saved;
  }

  int wide = 0;
  int high = 0;
  if (parse_int(get_str(kf, "width"), wide) && parse_int(get_str(kf, "height"), high) &&
      wide >= 480 && high >= 360 && wide <= 8000 && high <= 8000) {
    have_size = true;
    width = wide;
    height = high;
  }

  int left = 0;
  int top = 0;
  if (parse_int(get_str(kf, "x"), left) && parse_int(get_str(kf, "y"), top) && left >= -8000 &&
      left <= 16000 && top >= -8000 && top <= 16000) {
    have_position = true;
    x = left;
    y = top;
  }
}

void Settings::save(const std::string& path) const
{
  const std::string file = file_of(path);
  if (path.empty())
    g_mkdir_with_parents(config_dir().c_str(), 0700);

  Glib::KeyFile kf;
  kf.set_integer(kGroup, "draw", options.draw == DrawCount::One ? 1 : 3);
  const char* scoring = "standard";
  if (options.scoring == Scoring::Vegas)
    scoring = "vegas";
  else if (options.scoring == Scoring::None)
    scoring = "none";
  kf.set_string(kGroup, "scoring", scoring);
  kf.set_boolean(kGroup, "timed", options.timed);
  kf.set_boolean(kGroup, "status_bar", options.status_bar);
  kf.set_boolean(kGroup, "keep_score", options.keep_score);
  kf.set_boolean(kGroup, "outline_dragging", options.outline);
  kf.set_integer(kGroup, "back", options.back);
  if (have_vegas)
    kf.set_integer(kGroup, "vegas_score", vegas_score);
  else
    kf.set_string(kGroup, "vegas_score", "");
  if (have_size) {
    kf.set_integer(kGroup, "width", width);
    kf.set_integer(kGroup, "height", height);
  } else {
    kf.set_string(kGroup, "width", "");
    kf.set_string(kGroup, "height", "");
  }
  if (have_position) {
    kf.set_integer(kGroup, "x", x);
    kf.set_integer(kGroup, "y", y);
  } else {
    kf.set_string(kGroup, "x", "");
    kf.set_string(kGroup, "y", "");
  }

  try {
    kf.save_to_file(file);
    if (path.empty())
      ::chmod(file.c_str(), 0600);
  } catch (const Glib::Error&) {
  }
}

}  // namespace alaska
