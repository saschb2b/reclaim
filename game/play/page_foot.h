// What all pages have in common: the same edges, and the buttons always at the same place. Numbers are for a page of 400 x 300, and edges count from those of the
// screen (docs/research/pages.md).
#pragma once

#include <algorithm>
#include <initializer_list>
#include <string_view>

#include "game/play/ink.h"

namespace reclaim {

struct PageSize {
    PageSize(int width, int height) : w(width), h(height), s(std::min(width / 400.0, height / 300.0)) {}
    double w, h, s;  // the screen, and how many of its pixels are one of the page
};

constexpr double kEdge = 27, kFoot = 17;     // from the left and right edge, and from the lower one to the middle of the buttons
constexpr double kSmall = 7.9, kButton = 11.5;  // how high an H is in a sentence and beside a button, and the button

struct Deed {
    std::initializer_list<Key> keys;
    std::string_view word;
};

// Dark from below, and the buttons on it: going back on the left, and what else one can do on the right.
void draw_foot(Ink& ink, const PageSize& page, const Deed& back, std::initializer_list<Deed> others);

}  // namespace reclaim
