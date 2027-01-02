#include "game/look/yard.h"

#include <cmath>

#include "view/paint_box.h"
#include "view/solids.h"
#include "view/village_models.h"

namespace reclaim {

using namespace beyond;

namespace {
using Box = PaintBox;
using Paint = Modeller::Paint;

Paint wood(Box::Colour colour, double light = 1) { return painted(colour, Matter::kWood, light, 0.75); }
Paint stone(Box::Colour colour, double light = 1) { return painted(colour, Matter::kRough, light, 0.62); }
}  // namespace

// A ring of field stones. While it burns the wood glows from below. When nobody lights it any more there is only grey ash in it, and what has not burned.
void add_fireplace(const Look& look, bool has_kettle, Modeller& to) {
    const auto place = [&](int i) {
        const double angle = -kPi / 2 + kTau * ((i % 2 ? 9 - i / 2 - 1 : i / 2) + 0.5) / 9;  // those behind first
        const double size = 2.7 + 1.1 * hash(i, 3, 211);
        to.ball({std::cos(angle) * 11, std::sin(angle) * 7 - 1, size * 0.45}, {size * 1.15, size * 0.95, size * 0.9}, stone(i % 3 ? Box::kBoulderDark : Box::kBoulder, 0.8 + 0.3 * hash(i, 5, 212)));
    };
    for (int i = 0; i < 5; i++) place(i);
    to.plate(oval({0, 1}, 9, 5.6, 14), {0, 1}, 0, 0.7, 0.4, look.lit ? painted(Box::kEmber, Matter::kFire, 0.9) : painted(look.autumn ? Box::kAsh : Box::kCoal, Matter::kEarth, look.autumn ? 1.15 : 0.9));
    const Paint burnt = wood(Box::kCoal), fresh = wood(Box::kDriftDark);
    to.rod({{{-7, -3, 1.2}, 1.7}, {{7, 0, 2.2}, 1.5}}, burnt);
    if (!look.autumn) {
        to.rod({{{-6, 1, 1.4}, 1.6}, {{6, -4, 2.6}, 1.4}}, fresh);
        to.rod({{{-1, 3, 1.2}, 1.5}, {{1, -5, 4.4}, 1.2}}, burnt);
    }
    for (int i = 5; i < 9; i++) place(i);
    if (!has_kettle) return;
    // Three sticks that lean on each other, and what hangs from them, so low that an old woman gets her spoon into it
    const Vector top{0, -2, 27};
    for (const Vector& foot : {Vector{-13, -7, 0}, Vector{13, -7, 0}, Vector{2, 9, 0}}) to.rod({{foot, 0.9}, {{top.x + (top.x - foot.x) * 0.12, top.y + (top.y - foot.y) * 0.12, top.z + 3}, 0.7}}, fresh);
    if (look.autumn) return;
    to.rod({{top, 0.35}, {{0, -2, 12}, 0.35}}, painted(Box::kDarkIron, Matter::kIron));
    to.ball({0, -2, 8.8}, {4.6, 4.2, 4.0}, painted(Box::kDarkIron, Matter::kIron));
    to.plate(oval({0, -2}, 4.0, 3.4, 12), {0, -2}, 11.4, 12.4, 0.4, painted(Box::kIron, Matter::kIron));
    // Two logs to sit on, below the places of Okka and Tjark (Rules::kSeats, and where Okka sits by day), and a stump for each of the other two. One has to see them beside a skirt, or nobody sees that she sits.
    constexpr double kHigh = 4.2, kThick = 2.3;
    for (const auto& [from, along] : {std::pair{Point{22.5, -12.3}, Point{33.7, 14.5}}, std::pair{Point{-33.6, -3.2}, Point{-23.9, 16.3}}}) {
        to.rod({{{from.x, from.y, kHigh - kThick}, kThick}, {{along.x, along.y, kHigh - kThick}, kThick * 1.06}}, wood(Box::kDriftDark, 0.95));
        to.ball({along.x, along.y, kHigh - kThick}, {kThick * 0.9, 0.5, kThick * 0.9}, wood(Box::kPlank, 1.05));
    }
    for (const Point& seat : {Point{-16, -28}, Point{15, -34}}) {
        to.rod({{{seat.x, seat.y, 0}, 3.3}, {{seat.x, seat.y, 3.0}, 2.9}}, wood(Box::kDriftDark, 0.9));
        to.plate(oval({seat.x, seat.y}, 2.9, 2.8, 14), {seat.x, seat.y}, 2.8, kHigh, 0.4, wood(Box::kPlank, 1.05));
    }
}

void add_her_things(const Look& look, double half, Modeller& to) {
    // Wood for the winter, with its cut ends to the front. In the autumn after her most of it is still there.
    constexpr int kAcross = 5;
    for (int row = 0; row < 4; row++) {
        for (int i = 0; i < kAcross - row % 2; i++) {
            const double own = hash(i, row, 213), x = -half * 0.58 + (i + 0.5 * (row % 2)) * 4.1, z = 1.9 + row * 3.4, thick = 1.75 + 0.4 * own, front = 6.4 + 1.6 * hash(i, row, 214);
            if (row == 3 && i > 1) continue;
            to.rod({{{x, 1, z}, thick}, {{x, front, z}, thick}}, wood(own > 0.5 ? Box::kDriftDark : Box::kDrift, 0.85));
            to.ball({x, front, z}, {thick * 0.86, 0.5, thick * 0.86}, wood(Box::kPlank, 1.0 + 0.2 * own));
        }
    }
    // Her broom beside the window, and a pail
    const double at = half * 0.30;
    to.rod({{{at, 5.4, 5}, 0.6}, {{at + 3.4, 1.8, 25}, 0.55}}, wood(Box::kDrift));
    for (int i = 0; i < 7; i++) to.rod({{{at + 0.2, 5.2, 6.6}, 0.8}, {{at - 3 + i, 6 + 0.6 * hash(i, 1, 215), 0.2}, 0.55}}, painted(i % 2 ? Box::kThatch : Box::kThatchDark, Matter::kSand, 0.95));
    const double pail = half * 0.50;
    to.tapered({pail - 2.6, 4, pail + 2.6, 8.6, 0}, {pail - 3.4, 3.4, pail + 3.4, 9.4, 6.2}, 2.4, wood(Box::kPlank, 0.95));
    to.plate(oval({pail, 6.4}, 2.7, 2.3, 12), {pail, 6.4}, 6.0, 6.5, 0.1, painted(look.autumn ? Box::kIndoors : Box::kDarkSlate, Matter::kGlass));
}

}  // namespace reclaim
