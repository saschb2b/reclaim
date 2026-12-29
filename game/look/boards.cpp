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
    const double top = kCrossing.high - 0.5 * hash(one.own, 1, 621), worn = 0.9 + 0.5 * hash(one.own, 2, 621), round = 0.55;
    const Box::Colour colour = one.own < 0.2 ? Box::kGreyWood : one.own < 0.75 ? Box::kDrift : Box::kDriftDark;
    const Paint side = painted(colour, Matter::kWood, 0.62, 1, kLies | kGrownUp), face = painted(colour, Matter::kWood, 0.88 + 0.16 * hash(one.own, 3, 621), 1, kLies | kGrownUp);
    const auto at = [&](double across, double along, double z) {  // across and along from -1 to 1
        const double bent = 0.35 * std::sin(3 * along + 9 * one.own), a = across * one.half + bent * (std::fabs(across) > 0.99 ? 1 : 0.8), b = along * (one.long_ + 0.8 * hash(one.own, across > 0, 622));
        return Vector{one.x + a * std::cos(one.turn) - b * std::sin(one.turn), one.y + a * std::sin(one.turn) + b * std::cos(one.turn), z - worn * std::exp(-5 * along * along) * (1 - 0.5 * across * across) - one.tips * (along + 1) / 2};
    };
    constexpr int kAlong = 8;
    const double inner = 1 - round / one.half;
    for (const double way : {-1.0, 1.0}) {  // its two sides, of which one sees only what the next one leaves
        to.surface(1, kAlong, side, [&](double x, double y) { return at(way, 2 * y - 1, top - round - (way < 0 ? 1 - x : x) * (kThick - round)); });
    }
    to.lit_surface(5, kAlong, face, false, [&](int column, int row) {
        const double profile[] = {-1, -inner, -inner / 3, inner / 3, inner, 1}, along = 2.0 * row / kAlong - 1, across = profile[column];
        const bool is_edge = column == 0 || column == 5;
        const double feet = std::exp(-4 * along * along);
        return Modeller::Lit{at(across, along, is_edge ? top - round : top), (is_edge ? 0.72 : 1) * (0.90 + 0.24 * feet)};
    });
    Paint cut = painted(Box::kPlank, Matter::kWood, 0.72, 0.6, kLies);
    cut.fibres = Modeller::kCutEnd;
    to.surface(1, 1, cut, [&](double x, double y) { return at(2 * x - 1, 1, top - y * kThick - (y > 0 ? 0 : 0.2)); });
}

}  // namespace

void add_boards(const Thing& thing, Modeller& to) {
    // It is dark below them.
    to.block({-thing.wide / 2 + 1.5, -9, 0.1}, {thing.wide / 2 - 1.5, 9, 0.35}, 0.1, painted(Box::kHollow, Matter::kEarth, 0.5, 1, kLies));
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
