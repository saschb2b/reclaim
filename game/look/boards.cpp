#include "game/look/boards.h"

#include <cmath>

#include "game/rules/ditch.h"
#include "view/paint_box.h"
#include "view/solids.h"

namespace reclaim {

using namespace beyond;

namespace {

using Box = PaintBox;
using Paint = Modeller::Paint;
constexpr double kThick = 2.3;

// One of them, from its north end to its south end. Its own weight holds it, and no nail. Where all feet and wheels go it is hollow and pale.
struct Plank {
    double x, y, half, long_, turn, own, tips;  // its middle, half as wide, half as long, and so much its south end hangs lower than its north end
};
void add_plank(const Plank& one, Modeller& to) {
    const double top = kCrossing.high - 0.5 * hash(one.own, 1, 621), worn = 1.1 + 0.55 * hash(one.own, 2, 621), round = 0.55;
    const Box::Colour colour = one.own < 0.25 ? Box::kGreyWood : one.own < 0.52 ? Box::kAsh : one.own < 0.82 ? Box::kMauve : Box::kPaleIron;
    Paint side = painted(Box::kDarkGreyWood, Matter::kWood, 0.68, 1, kLies);
    Paint face = painted(colour, Matter::kWood, 0.94 + 0.14 * hash(one.own, 3, 621), 1, kLies);
    side.fibres = face.fibres = Modeller::kAlongSecond;
    const auto at = [&](double across, double along, double z) {  // across and along from -1 to 1
        const double bent = 0.35 * std::sin(3 * along + 9 * one.own), a = across * one.half + bent * (std::fabs(across) > 0.99 ? 1 : 0.8), b = along * (one.long_ + 0.8 * hash(one.own, across > 0, 622));
        return Vector{one.x + a * std::cos(one.turn) - b * std::sin(one.turn), one.y + a * std::sin(one.turn) + b * std::cos(one.turn), z - worn * std::exp(-5 * along * along) * (1 - 0.5 * across * across) - one.tips * (along + 1) / 2};
    };
    constexpr int kAlong = 8;
    const double inner = 1 - round / one.half;
    for (const double way : {-1.0, 1.0}) {  // its two sides, of which one sees only what the next one leaves
        to.surface(1, kAlong, side, [&](double x, double y) { return at(way, 2 * y - 1, top - round - (way < 0 ? 1 - x : x) * (kThick - round)); });
    }
    // The soft wood between two fibres has gone first. A split runs in from one end.
    constexpr int kStrips = 10;
    const int split = 2 + static_cast<int>(5 * hash(one.own, 4, 621));
    to.lit_surface(kStrips, kAlong, face, false, [&](int column, int row) {
        const double along = 2.0 * row / kAlong - 1;
        const bool edge = column == 0 || column == kStrips;
        const double across = edge ? (column ? 1 : -1) : inner * (2.0 * (column - 1) / (kStrips - 2) - 1);
        const double feet = std::exp(-4 * along * along);
        const double grain = hash(one.own, column, 623) - 0.5;
        const double crack = column == split ? smooth(0.14, 0.93, one.own < 0.5 ? along : -along) : 0;
        const double light = (edge ? 0.60 : 1) * (0.78 + 0.52 * feet + 0.4 * grain - 0.51 * crack);
        return Modeller::Lit{at(across, along, edge ? top - round : top + 0.18 * grain - 0.36 * crack), light};
    });
    // A streak follows the hollow of the plank. Its width goes to nothing at both ends.
    const auto streak = [&](double x, double from, double until, double half, Box::Colour ink) {
        Paint fibre = painted(ink, Matter::kWood, 0.86, 1, kLies);
        fibre.fibres = Modeller::kAlongSecond;
        to.surface(1, kAlong, fibre, [&](double side_of, double t) {
            const double along = std::min(from, until) + std::abs(until - from) * t;
            const double bend = 0.045 * std::sin(5 * along + 11 * x + one.own);
            const double across = x + bend + (2 * side_of - 1) * half * (0.05 + std::sin(kPi * t));
            return at(across, along, top + 0.16);
        });
    };
    for (int i = 0; i < 4; i++) {
        const double x = -0.55 + 0.36 * i + 0.15 * hash(one.own, i, 624);
        const double start = -0.92 + 0.63 * hash(one.own, i, 625);
        const double end = 0.3 + 0.63 * hash(one.own, i, 626);
        streak(x, start, end, 0.038 + 0.039 * hash(one.own, i, 627), i == 1 || i == 2 ? Box::kGreyLinen : Box::kDarkGreyWood);
    }
    const double end = one.own < 0.5 ? 1 : -1;
    streak(-0.54 + 0.17 * split, end * 0.36, end, 0.062, Box::kSootyStone);
    Paint cut = painted(Box::kDarkGreyWood, Matter::kWood, 0.8, 0.6, kLies);
    cut.fibres = Modeller::kCutEnd;
    to.surface(1, 1, cut, [&](double x, double y) { return at(2 * x - 1, 1, top - y * kThick - (y > 0 ? 0 : 0.2)); });
}

}  // namespace

void add_boards(const Thing& thing, Modeller& to) {
    constexpr int kCount = 8, kSlipped = 5;
    const double wide = thing.wide / kCount;
    const auto plank = [&](int i) {
        const double own = hash(i, 5, 620), two = hash(i, 6, 620);
        Plank one{(i + 0.5) * wide - thing.wide / 2, 2.6 * (two - 0.5), wide / 2 - 0.28 - 0.35 * own, thing.deep / 2 - 1.2 - 2 * own, 0.03 * (two - 0.5), own, 0};
        if (i == kSlipped) one.x += 0.8, one.y += 6.5, one.turn = 0.12, one.half -= 0.5, one.tips = 0.9;
        add_plank(one, to);
    };
    for (int i = 0; i < kCount; i++) if (i != kSlipped) plank(i);
    plank(kSlipped);
}

}  // namespace reclaim
