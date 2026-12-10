/* SPDX-License-Identifier: Unlicense */

#include "check.hpp"
#include "settings.hpp"

#include <fstream>
#include <string>
#include <unistd.h>

namespace {

std::string temp_path(const char* name)
{
  return std::string("/tmp/alaska-m2-") + name + "-" + std::to_string(::getpid()) + ".ini";
}

void write_file(const std::string& path, const std::string& text)
{
  std::ofstream out(path);
  out << text;
}

}  // namespace

int main()
{
  using alaska::DrawCount;
  using alaska::Scoring;

  const std::string broken = temp_path("broken");
  write_file(broken,
             "[alaska]\n"
             "draw=9\n"
             "scoring=banana\n"
             "timed=maybe\n"
             "status_bar=true\n"
             "keep_score=false\n"
             "outline_dragging=false\n"
             "back=40\n"
             "vegas_score=nope\n");
  {
    alaska::Settings settings;
    settings.load(broken);
    CHECK(settings.options.draw == DrawCount::Three);
    CHECK(settings.options.scoring == Scoring::Standard);
    CHECK(settings.options.timed);
    CHECK(settings.options.status_bar);
    CHECK(!settings.options.keep_score);
    CHECK(!settings.options.outline);
    CHECK(settings.options.back == 0);
    CHECK(!settings.have_vegas);
  }

  const std::string saved = temp_path("saved");
  {
    alaska::Settings settings;
    settings.options.draw = DrawCount::One;
    settings.options.scoring = Scoring::Vegas;
    settings.options.timed = false;
    settings.options.status_bar = false;
    settings.options.keep_score = true;
    settings.options.outline = true;
    settings.options.back = 4;
    settings.have_vegas = true;
    settings.vegas_score = -99;
    settings.save(saved);
  }
  {
    alaska::Settings settings;
    settings.load(saved);
    CHECK(settings.options.draw == DrawCount::One);
    CHECK(settings.options.scoring == Scoring::Vegas);
    CHECK(!settings.options.timed);
    CHECK(!settings.options.status_bar);
    CHECK(settings.options.keep_score);
    CHECK(settings.options.outline);
    CHECK(settings.options.back == 4);
    CHECK(settings.have_vegas);
    CHECK(settings.vegas_score == -99);
    CHECK(!settings.have_size);
    CHECK(!settings.have_position);
  }

  const std::string idle = temp_path("idle");
  {
    alaska::Settings settings;
    settings.options.scoring = Scoring::Vegas;
    settings.options.keep_score = false;
    settings.have_vegas = false;
    settings.save(idle);
  }
  {
    alaska::Settings settings;
    settings.load(idle);
    CHECK(settings.options.scoring == Scoring::Vegas);
    CHECK(!settings.options.keep_score);
    CHECK(!settings.have_vegas);
  }

  const std::string none = temp_path("none");
  {
    alaska::Settings settings;
    settings.options.draw = DrawCount::One;
    settings.options.scoring = Scoring::None;
    settings.options.keep_score = true;
    settings.save(none);
  }
  {
    alaska::Settings settings;
    settings.load(none);
    CHECK(settings.options.draw == DrawCount::One);
    CHECK(settings.options.scoring == Scoring::None);
    CHECK(settings.options.keep_score);
    CHECK(!settings.have_vegas);
  }

  const std::string partial = temp_path("partial");
  write_file(partial, "[alaska]\ndraw=1\n");
  {
    alaska::Settings settings;
    settings.load(partial);
    CHECK(settings.options.draw == DrawCount::One);
    CHECK(settings.options.scoring == Scoring::Standard);
    CHECK(settings.options.timed);
    CHECK(settings.options.status_bar);
    CHECK(!settings.options.keep_score);
    CHECK(settings.options.back == 0);
    CHECK(!settings.have_vegas);
    CHECK(!settings.have_size);
    CHECK(!settings.have_position);
  }

  const std::string missing = temp_path("missing");
  {
    alaska::Settings settings;
    settings.load(missing);
    CHECK(settings.options.draw == DrawCount::Three);
    CHECK(settings.options.scoring == Scoring::Standard);
    CHECK(settings.options.timed);
    CHECK(!settings.have_vegas);
    CHECK(!settings.have_size);
    CHECK(!settings.have_position);
  }

  const std::string geometry = temp_path("geometry");
  {
    alaska::Settings settings;
    settings.have_size = true;
    settings.width = 800;
    settings.height = 600;
    settings.have_position = true;
    settings.x = 12;
    settings.y = -40;
    settings.save(geometry);
  }
  {
    alaska::Settings settings;
    settings.load(geometry);
    CHECK(settings.have_size);
    CHECK(settings.width == 800);
    CHECK(settings.height == 600);
    CHECK(settings.have_position);
    CHECK(settings.x == 12);
    CHECK(settings.y == -40);
  }

  const std::string broken_place = temp_path("place");
  write_file(broken_place,
             "[alaska]\n"
             "width=nope\n"
             "height=600\n"
             "x=10\n"
             "y=banana\n");
  {
    alaska::Settings settings;
    settings.load(broken_place);
    CHECK(!settings.have_size);
    CHECK(!settings.have_position);
  }

  return suite_test::done("m2-settings");
}
