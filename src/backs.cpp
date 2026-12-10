/* SPDX-License-Identifier: Unlicense */

#include "backs.hpp"

#include "card_back.hpp"
#include "layout.hpp"
#include "paths.hpp"

#include <cmath>
#include <iostream>
#include <string>

namespace alaska {
namespace {

void rgb(const Cairo::RefPtr<Cairo::Context>& cr, int r, int g, int b)
{
  cr->set_source_rgb(r / 255.0, g / 255.0, b / 255.0);
}

void rgba(const Cairo::RefPtr<Cairo::Context>& cr, int r, int g, int b, double a)
{
  cr->set_source_rgba(r / 255.0, g / 255.0, b / 255.0, a);
}

void ice(const Cairo::RefPtr<Cairo::Context>& cr)
{
  rgb(cr, 214, 231, 245);
  cr->paint();
  rgb(cr, 27, 79, 138);
  cr->set_line_width(1.2);
  for (int row = -1; row < 9; ++row) {
    for (int col = -1; col < 6; ++col) {
      const double cx = col * 20.0 + ((row & 1) ? 10.0 : 0.0);
      const double cy = row * 16.0;
      cr->move_to(cx, cy - 7);
      cr->line_to(cx + 9, cy);
      cr->line_to(cx, cy + 7);
      cr->line_to(cx - 9, cy);
      cr->close_path();
    }
  }
  cr->stroke();
}

void fish(const Cairo::RefPtr<Cairo::Context>& cr, double x, double y, double dir, int r, int g,
          int b)
{
  cr->save();
  cr->translate(x, y);
  cr->scale(dir, 1);
  rgb(cr, r, g, b);
  cr->save();
  cr->scale(1.7, 0.72);
  cr->arc(0, 0, 6.5, 0, 2 * M_PI);
  cr->fill();
  cr->restore();
  cr->move_to(-9, 0);
  cr->line_to(-15, -5);
  cr->line_to(-15, 5);
  cr->close_path();
  cr->fill();
  rgb(cr, 14, 62, 70);
  cr->arc(6, -1.2, 1.1, 0, 2 * M_PI);
  cr->fill();
  cr->restore();
}

void salmon(const Cairo::RefPtr<Cairo::Context>& cr)
{
  rgb(cr, 14, 62, 70);
  cr->paint();
  const int rows = 5;
  for (int row = 0; row < rows; ++row) {
    const double y = 16.0 + row * 20.0;
    const bool flip = (row & 1) != 0;
    fish(cr, flip ? 22 : 18, y, flip ? -1 : 1, 224, 122, 61);
    fish(cr, flip ? 58 : 54, y, flip ? -1 : 1, 242, 193, 78);
  }
}

void birch(const Cairo::RefPtr<Cairo::Context>& cr)
{
  rgb(cr, 44, 90, 52);
  cr->paint();
  const double trunks[] = {12, 32, 50, 68};
  for (int i = 0; i < 4; ++i) {
    rgb(cr, 244, 241, 232);
    cr->rectangle(trunks[i], 0, 8, kCardH);
    cr->fill();
    rgb(cr, 28, 32, 28);
    for (double y = 8 + i * 3.0; y < kCardH; y += 14) {
      cr->rectangle(trunks[i] + 1.5, y, 5, 2.2);
      cr->fill();
    }
  }
}

void compass(const Cairo::RefPtr<Cairo::Context>& cr)
{
  rgb(cr, 16, 32, 51);
  cr->paint();
  cr->set_line_width(1.5);
  rgb(cr, 231, 215, 177);
  cr->arc(40, 56, 30, 0, 2 * M_PI);
  cr->stroke();
  for (int i = 0; i < 8; ++i) {
    const double ang = i * M_PI / 4.0 - M_PI / 2.0;
    const double len = (i & 1) ? 16.0 : 26.0;
    cr->move_to(40, 56);
    cr->line_to(40 + std::cos(ang) * len, 56 + std::sin(ang) * len);
    cr->line_to(40 + std::cos(ang + 0.22) * (len * 0.42), 56 + std::sin(ang + 0.22) * (len * 0.42));
    cr->close_path();
    if (i == 0)
      rgb(cr, 196, 18, 32);
    else if ((i & 1) == 0)
      rgb(cr, 231, 215, 177);
    else
      rgb(cr, 90, 112, 138);
    cr->fill();
  }
  rgb(cr, 16, 32, 51);
  cr->arc(40, 56, 4, 0, 2 * M_PI);
  cr->fill();
}

void peak(const Cairo::RefPtr<Cairo::Context>& cr, double x, double y, double w, double h, int r,
          int g, int b)
{
  cr->move_to(x, y + h);
  cr->line_to(x + w / 2.0, y);
  cr->line_to(x + w, y + h);
  cr->close_path();
  rgb(cr, r, g, b);
  cr->fill();
  cr->move_to(x + w / 2.0, y + 1);
  cr->line_to(x + w / 2.0 - w * 0.14, y + h * 0.24);
  cr->line_to(x + w / 2.0 + w * 0.14, y + h * 0.24);
  cr->close_path();
  rgb(cr, 248, 250, 252);
  cr->fill();
}

void peaks(const Cairo::RefPtr<Cairo::Context>& cr)
{
  rgb(cr, 230, 238, 244);
  cr->paint();
  for (int row = 0; row < 5; ++row) {
    const double y = row * 22.0 - 4;
    for (int col = 0; col < 5; ++col) {
      const double x = col * 20.0 - ((row & 1) ? 10.0 : 0.0) - 4;
      if ((row + col) & 1)
        peak(cr, x, y, 24, 26, 31, 78, 121);
      else
        peak(cr, x, y, 24, 26, 79, 134, 198);
    }
  }
}

void lantern(const Cairo::RefPtr<Cairo::Context>& cr)
{
  rgb(cr, 14, 26, 44);
  cr->paint();
  rgb(cr, 196, 161, 90);
  cr->set_line_width(2);
  cr->arc(40, 24, 8, M_PI, 2 * M_PI);
  cr->stroke();
  cr->rectangle(34, 24, 12, 4);
  cr->fill();
  rgb(cr, 243, 193, 90);
  cr->rectangle(26, 36, 28, 42);
  cr->fill();
  rgb(cr, 255, 241, 176);
  cr->rectangle(30, 42, 20, 28);
  cr->fill();
  rgb(cr, 196, 161, 90);
  cr->rectangle(24, 78, 32, 6);
  cr->fill();
  cr->rectangle(30, 84, 20, 4);
  cr->fill();
  rgb(cr, 232, 120, 42);
  cr->move_to(40, 48);
  cr->line_to(36, 58);
  cr->line_to(44, 58);
  cr->close_path();
  cr->fill();
  rgb(cr, 90, 62, 28);
  cr->set_line_width(1.4);
  cr->move_to(26, 36);
  cr->line_to(54, 36);
  cr->move_to(26, 78);
  cr->line_to(54, 78);
  cr->move_to(40, 36);
  cr->line_to(40, 78);
  cr->stroke();
}

void spruce(const Cairo::RefPtr<Cairo::Context>& cr, double x, double base)
{
  rgb(cr, 92, 64, 40);
  cr->rectangle(x - 1.4, base - 7, 2.8, 8);
  cr->fill();
  rgb(cr, 18, 82, 44);
  for (int i = 0; i < 3; ++i) {
    const double y = base - 8 - i * 8.0;
    const double hw = 11.0 - i * 2.4;
    cr->move_to(x, y - 9);
    cr->line_to(x - hw, y);
    cr->line_to(x + hw, y);
    cr->close_path();
    cr->fill();
  }
}

void spruces(const Cairo::RefPtr<Cairo::Context>& cr)
{
  rgb(cr, 242, 245, 247);
  cr->paint();
  for (int row = 0; row < 3; ++row) {
    for (int col = 0; col < 3; ++col)
      spruce(cr, 16.0 + col * 24.0, 36.0 + row * 34.0);
  }
}

void ranger(const Cairo::RefPtr<Cairo::Context>& cr, double t)
{
  rgb(cr, 169, 200, 222);
  cr->paint();
  rgb(cr, 232, 238, 242);
  cr->rectangle(0, 78, kCardW, 34);
  cr->fill();

  const double arm = std::sin(t * 2.4) * 0.55;
  const double beam = std::sin(t * 1.7) * 0.55;
  const double bob = std::sin(t * 3.1) * 3.0;

  cr->save();
  cr->translate(40, 30);
  cr->rotate(beam);
  rgba(cr, 255, 214, 90, 0.55);
  cr->move_to(0, 0);
  cr->line_to(-16, -28);
  cr->line_to(16, -28);
  cr->close_path();
  cr->fill();
  cr->restore();

  rgb(cr, 192, 57, 43);
  cr->rectangle(27, 48, 26, 32);
  cr->fill();
  rgb(cr, 244, 236, 220);
  cr->arc(40, 42, 11, 0, 2 * M_PI);
  cr->fill();
  rgb(cr, 214, 176, 140);
  cr->arc(40, 44, 6.5, 0, 2 * M_PI);
  cr->fill();
  rgb(cr, 40, 44, 52);
  cr->rectangle(34, 28, 12, 5);
  cr->fill();
  rgb(cr, 255, 214, 90);
  cr->arc(40, 30, 2.2, 0, 2 * M_PI);
  cr->fill();

  rgb(cr, 150, 42, 34);
  cr->set_line_width(6);
  cr->set_line_cap(Cairo::LINE_CAP_ROUND);
  cr->move_to(30, 54);
  cr->line_to(18, 66);
  cr->stroke();
  cr->save();
  cr->translate(52, 54);
  cr->rotate(arm);
  cr->move_to(0, 0);
  cr->line_to(16, 8 + bob * 0.15);
  cr->stroke();
  rgb(cr, 192, 57, 43);
  cr->arc(16, 8 + bob * 0.15, 3.2, 0, 2 * M_PI);
  cr->fill();
  cr->restore();

  rgb(cr, 36, 40, 48);
  cr->rectangle(30, 78, 8, 8);
  cr->fill();
  cr->rectangle(42, 78, 8, 8);
  cr->fill();
}

void aurora(const Cairo::RefPtr<Cairo::Context>& cr, double t)
{
  rgb(cr, 8, 18, 40);
  cr->paint();
  const double stars[][3] = {{12, 14, 0}, {28, 22, 1}, {50, 10, 2}, {66, 26, 3}, {18, 40, 1.4}};
  for (const auto& star : stars) {
    const double glow = 0.35 + 0.65 * (0.5 + 0.5 * std::sin(t * 2.2 + star[2]));
    rgba(cr, 244, 246, 255, glow);
    cr->arc(star[0], star[1], 1.15, 0, 2 * M_PI);
    cr->fill();
  }
  auto ribbon = [&](double y0, double amp, double speed, int r, int g, int b, double width) {
    rgba(cr, r, g, b, 0.82);
    cr->set_line_width(width);
    cr->set_line_cap(Cairo::LINE_CAP_ROUND);
    cr->move_to(0, y0);
    for (double x = 0; x <= kCardW; x += 3) {
      const double y = y0 + std::sin(x * 0.09 + t * speed) * amp + std::sin(t * 0.7 + y0) * 2.0;
      cr->line_to(x, y);
    }
    cr->stroke();
  };
  ribbon(34, 7, 1.3, 90, 230, 140, 5);
  ribbon(44, 5, 1.8, 170, 130, 255, 3.2);

  rgb(cr, 12, 20, 36);
  cr->move_to(0, kCardH);
  cr->line_to(0, 88);
  cr->line_to(18, 72);
  cr->line_to(36, 84);
  cr->line_to(54, 66);
  cr->line_to(72, 80);
  cr->line_to(80, 74);
  cr->line_to(80, kCardH);
  cr->close_path();
  cr->fill();
}

void denali(const Cairo::RefPtr<Cairo::Context>& cr, double gag)
{
  rgb(cr, 142, 200, 239);
  cr->paint();
  rgb(cr, 246, 248, 250);
  cr->move_to(8, 82);
  cr->line_to(40, 26);
  cr->line_to(72, 82);
  cr->close_path();
  cr->fill();
  rgb(cr, 190, 206, 216);
  cr->move_to(40, 26);
  cr->line_to(72, 82);
  cr->line_to(40, 82);
  cr->close_path();
  cr->fill();
  spruce(cr, 16, 90);
  spruce(cr, 66, 92);
  rgb(cr, 46, 112, 150);
  cr->rectangle(0, 96, kCardW, 16);
  cr->fill();

  if (gag < 0)
    return;
  const double fade = std::sin(gag * M_PI);
  rgba(cr, 255, 255, 255, 0.9 * fade);
  cr->arc(40 + gag * 26, 24 - std::sin(gag * M_PI) * 10, 2.4 + gag * 3.5, 0, 2 * M_PI);
  cr->fill();
  const double rx = -4 + gag * 88;
  const double ry = 18 + std::sin(gag * 2 * M_PI) * 2.5;
  rgba(cr, 20, 22, 28, fade);
  cr->move_to(rx, ry);
  cr->line_to(rx + 9, ry - 2);
  cr->line_to(rx + 3, ry + 1.5);
  cr->close_path();
  cr->fill();
}

void pip_heart(const Cairo::RefPtr<Cairo::Context>& cr, double x, double y)
{
  rgb(cr, 196, 18, 32);
  cr->arc(x - 2.2, y, 2.3, M_PI, 0);
  cr->arc(x + 2.2, y, 2.3, M_PI, 0);
  cr->line_to(x, y + 5);
  cr->close_path();
  cr->fill();
}

void pip_diamond(const Cairo::RefPtr<Cairo::Context>& cr, double x, double y)
{
  rgb(cr, 196, 18, 32);
  cr->move_to(x, y - 4);
  cr->line_to(x + 3.2, y);
  cr->line_to(x, y + 4);
  cr->line_to(x - 3.2, y);
  cr->close_path();
  cr->fill();
}

void pip_club(const Cairo::RefPtr<Cairo::Context>& cr, double x, double y)
{
  rgb(cr, 20, 24, 28);
  cr->arc(x - 2, y + 0.4, 2.1, 0, 2 * M_PI);
  cr->arc(x + 2, y + 0.4, 2.1, 0, 2 * M_PI);
  cr->arc(x, y - 2.2, 2.1, 0, 2 * M_PI);
  cr->fill();
}

void pip_spade(const Cairo::RefPtr<Cairo::Context>& cr, double x, double y)
{
  rgb(cr, 20, 24, 28);
  cr->move_to(x, y - 5);
  cr->line_to(x + 4, y + 1);
  cr->line_to(x - 4, y + 1);
  cr->close_path();
  cr->fill();
  cr->arc(x, y + 1.2, 2.2, 0, 2 * M_PI);
  cr->fill();
}

void mini_card(const Cairo::RefPtr<Cairo::Context>& cr, int which, bool show_back)
{
  cr->rectangle(-8, -14, 16, 26);
  if (show_back) {
    rgb(cr, 0, 55, 230);
    cr->fill();
    rgb(cr, 228, 236, 255);
    cr->set_line_width(1);
    cr->rectangle(-5, -10, 10, 18);
    cr->stroke();
    return;
  }
  rgb(cr, 250, 250, 248);
  cr->fill();
  rgb(cr, 40, 48, 52);
  cr->set_line_width(0.8);
  cr->rectangle(-8, -14, 16, 26);
  cr->stroke();
  if (which == 0)
    pip_heart(cr, 0, -1);
  else if (which == 1)
    pip_diamond(cr, 0, 0);
  else if (which == 2)
    pip_club(cr, 0, 0);
  else
    pip_spade(cr, 0, -1);
}

void hand(const Cairo::RefPtr<Cairo::Context>& cr, double gag)
{
  rgb(cr, 22, 58, 40);
  cr->paint();
  const double angles[] = {-0.55, -0.28, 0.0, 0.28, 0.55};
  for (int i = 0; i < 5; ++i) {
    cr->save();
    cr->translate(40, 62);
    cr->rotate(angles[i]);
    double scale = 1;
    if (i == 2 && gag >= 0) {
      const double turn = std::sin(gag * M_PI) * M_PI;
      scale = std::cos(turn);
      cr->translate(0, -std::sin(gag * M_PI) * 14);
    }
    const bool show_back = scale < 0;
    cr->scale(std::max(0.08, std::fabs(scale)), 1);
    mini_card(cr, i == 4 ? 3 : i, show_back && i == 2);
    cr->restore();
  }
  rgb(cr, 214, 176, 140);
  cr->rectangle(18, 78, 44, 22);
  cr->fill();
  rgb(cr, 150, 42, 34);
  cr->rectangle(18, 92, 44, 10);
  cr->fill();
  rgb(cr, 214, 176, 140);
  for (int i = 0; i < 4; ++i) {
    cr->rectangle(22.0 + i * 10.0, 70, 7, 14);
    cr->fill();
  }
}

void seal_back(const Cairo::RefPtr<Cairo::Context>& cr,
               const Cairo::RefPtr<Cairo::ImageSurface>& seal)
{
  if (!seal) {
    rgb(cr, 0, 55, 230);
    cr->paint();
    return;
  }
  const double sx = static_cast<double>(kCardW) / static_cast<double>(seal->get_width());
  const double sy = static_cast<double>(kCardH) / static_cast<double>(seal->get_height());
  cr->save();
  cr->scale(sx, sy);
  cr->set_source(seal, 0, 0);
  cr->paint();
  cr->restore();
}

}  // namespace

Cairo::RefPtr<Cairo::ImageSurface> load_seal()
{
  std::string path = find_data_file("backs/lcos.png");
  if (path.empty())
    path = find_data_file("brand/backs/lcos.png");
  if (path.empty())
    return {};
  try {
    return Cairo::ImageSurface::create_from_png(path);
  } catch (const std::exception& ex) {
    std::cerr << "alaska: card back: " << ex.what() << "\n";
    return {};
  }
}

void paint_back(const Cairo::RefPtr<Cairo::Context>& cr, double x, double y, int back,
                double seconds, const Cairo::RefPtr<Cairo::ImageSurface>& seal)
{
  const double t = seconds < 0 ? 0 : seconds;
  const int which = back < 0 || back > 11 ? 0 : back;
  cr->save();
  cr->translate(x, y);
  cr->rectangle(0, 0, kCardW, kCardH);
  cr->clip();
  switch (which) {
    case 1:
      ice(cr);
      break;
    case 2:
      salmon(cr);
      break;
    case 3:
      birch(cr);
      break;
    case 4:
      compass(cr);
      break;
    case 5:
      peaks(cr);
      break;
    case 6:
      lantern(cr);
      break;
    case 7:
      spruces(cr);
      break;
    case 8:
      ranger(cr, t);
      break;
    case 9:
      aurora(cr, t);
      break;
    case 10:
      denali(cr, seconds < 0 ? -1 : gag_unit(seconds, 30, 2));
      break;
    case 11:
      hand(cr, seconds < 0 ? -1 : gag_unit(seconds, 15, 1.5));
      break;
    default:
      seal_back(cr, seal);
      break;
  }
  cr->restore();
}

}  // namespace alaska
