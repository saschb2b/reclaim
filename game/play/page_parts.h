// What all pages have in common: the same edges, words low on the left, and the buttons always at the same place. Numbers are for a page of 400 x 300, and edges count from those of the
// screen (docs/research/pages.md).
#pragma once

#include <algorithm>
#include <initializer_list>
#include <string>
#include <string_view>
#include <vector>

#include "game/play/ink.h"

namespace reclaim {

struct PageSize {
    PageSize(int width, int height) : w(width), h(height), s(std::min(width / 400.0, height / 300.0)) {}
    double w, h, s;  // the screen, and how many of its pixels are one of the page
};

constexpr double kEdge = 27, kFoot = 17;     // from the left and right edge, and from the lower one to the middle of the buttons
constexpr double kWord = 8.4, kLine = 17.5, kLast = 43;  // words that one chooses: how high an H is, from one to the next, and the last one above the lower edge
constexpr double kSmall = 7.9, kButton = 11.5;  // how high an H is in a sentence and beside a button, and the button

struct Deed {
    std::initializer_list<Key> keys;
    std::string_view word;
};

// Dark comes in from the left, and the rest of the picture stays as it is.
void darken_aside(Ink& ink, const PageSize& page);
// Words below each other, of which one is chosen. Gives where the first of them stands.
double draw_words(Ink& ink, const PageSize& page, const std::vector<std::string_view>& words, int chosen);
// Of Taper's colour, and it runs out to the right.
void draw_line(Ink& ink, const PageSize& page, double left, double y, double wide, double alpha = 1);
// Words in lines that are at most so wide
std::vector<std::string> split(const Ink& ink, Face face, std::string_view words, double high, double wide);
// As many lines as it needs. Gives where the next one would be.
double draw_sentence(Ink& ink, const PageSize& page, std::string_view words, double left, double y, double wide);
// What a button does here: its sign and a word, around their middle. `hold`: so much of a long press is done. Gives how wide it is, also without light.
double draw_sign(Ink& ink, const PageSize& page, Key key, std::string_view word, double middle, double y, double alpha = 0, double hold = 0);
// The name of a place, low on the left
void draw_place(Ink& ink, const PageSize& page, std::string_view name, double alpha);
// Dark from below, and the buttons on it: going back on the left if there is a way back, and what else one can do on the right.
void draw_foot(Ink& ink, const PageSize& page, const Deed& back, std::initializer_list<Deed> others);

}  // namespace reclaim
