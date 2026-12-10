/* SPDX-License-Identifier: Unlicense */

#include "config.hpp"
#include "check.hpp"

#include <fstream>
#include <iterator>
#include <string>

namespace {

bool regular_file(const std::string& path)
{
  std::ifstream in(path);
  return static_cast<bool>(in);
}

std::string read_all(const std::string& path)
{
  std::ifstream in(path);
  return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

}  // namespace

int main()
{
  CHECK(std::string(VERSION) == "0.1.0");
  CHECK(std::string(APP_ID) == "org.gmgauthier.Alaska");

  const std::string root = SOURCE_ROOT;
  CHECK(regular_file(root + "/meson.build"));
  CHECK(regular_file(root + "/scripts/lint.sh"));
  CHECK(regular_file(root + "/UNLICENSE"));
  CHECK(regular_file(root + "/data/alaska.desktop"));
  CHECK(regular_file(root + "/brand/backs/lcos.png"));

  const std::string changelog = root + "/debian/changelog";
  if (regular_file(changelog))
    CHECK(read_all(changelog).find(VERSION) != std::string::npos);

  return suite_test::done("m4-tree");
}
