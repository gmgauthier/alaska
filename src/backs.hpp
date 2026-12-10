/* SPDX-License-Identifier: Unlicense */

#pragma once

#include <cairomm/context.h>
#include <cairomm/surface.h>

namespace alaska {

Cairo::RefPtr<Cairo::ImageSurface> load_seal();

/* Draws one back in an 80×112 card. `seconds` below 0 is the still pose. */
void paint_back(const Cairo::RefPtr<Cairo::Context>& cr, double x, double y, int back,
                double seconds, const Cairo::RefPtr<Cairo::ImageSurface>& seal);

}  // namespace alaska
