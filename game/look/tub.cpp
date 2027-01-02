#include "game/look/tub.h"

#include <algorithm>
#include <cmath>

#include "game/rules/numbers.h"
#include "view/paint_box.h"
#include "view/solids.h"

namespace reclaim {

using namespace beyond;

namespace {

using Box = PaintBox;
using Paint = Modeller::Paint;
constexpr int kStaves = 22;
constexpr double kFoot = 8.2, kRim = 9.4, kHigh = 6.6, kThick = 0.9;
constexpr double kFull = 2.7, kLeft = 1.5;  // how high its water stands before she takes some, and after that

Paint wood(Box::Colour colour, double light, double foot = 1) {
    Paint paint = painted(colour, Matter::kWood, light, foot);
    paint.fibres = Modeller::kAlongSecond;
    return paint;
}

// A place on the wall. The angle 0 is in the east, and a quarter of a turn is in the south, where the viewer is.
Vector on_wall(double angle, double z, double in = 0) {
    const double far = lerp(kFoot, kRim, z / kHigh) - in;
    return {std::cos(angle) * far, std::sin(angle) * far, z};
}

// Each stave has its own grey, and no two of them end at the same height.
double own(int stave) { return hash(stave, 7, 771); }
double top_of(int stave) { return kHigh - 0.35 * hash(stave, 8, 771); }
Paint of_stave(int stave, double light, double foot) { return wood(own(stave) < 0.3 ? Box::kDrift : own(stave) < 0.8 ? Box::kDriftDark : Box::kGreyWood, light * (0.86 + 0.24 * hash(stave, 9, 771)), foot); }

// Two staves stand out above the others, and each has a hole through which a hand or a stick goes.
void add_handle(double angle, bool from_inside, Modeller& to) {
    constexpr double kHalf = 0.23, kUp = 3.3;
    const auto at = [&](double across, double z, double in) { return on_wall(angle + kHalf * (from_inside ? 1 - 2 * across : 2 * across - 1) * (from_inside ? 1 : -1), z, in); };
    const auto upper = [](double across) { return kHigh - 0.4 + kUp * (1 - 0.35 * std::pow(std::fabs(2 * across - 1), 3)); };
    to.surface(4, 3, wood(Box::kDriftDark, from_inside ? 0.86 : 1.0), [&](double across, double down) { return at(across, lerp(upper(across), kHigh - 1.0, down), from_inside ? kThick : 0); });
    // Its upper edge, which one sees from above
    to.surface(4, 1, wood(Box::kDrift, 1.05), [&](double across, double down) { return at(across, upper(across), from_inside == (down > 0.5) ? kThick : 0); });
    Paint hole = painted(Box::kUmber, Matter::kEarth, 0.34, 1, kLies);
    const double in = from_inside ? kThick + 0.05 : -0.05;
    to.surface(6, 2, hole, [&](double across, double down) {
        const double side = 2 * across - 1, high = 0.62 * std::sqrt(std::max(1 - side * side, 0.02));
        return at(0.5 + 0.24 * side, kHigh + 1.05 + lerp(high, -high, down), in);
    });
}

}  // namespace

void add_tub(double taken, bool fine, Modeller& to) {
    const double level = lerp(kFull, kLeft, taken), turn = kTau / kStaves;
    const int across_stave = fine ? 2 : 1;
    // What is added later covers what was there: the far wall from the inside, the water, and then the near wall with its rim. The wood stays dark as high as the water has been.
    const auto inside = [&](int stave, double from, double until, double light, double foot) {
        to.surface(across_stave, 1, of_stave(stave, light, foot), [&](double across, double down) { return on_wall((stave + across) * turn, lerp(from, until, down), kThick); });
    };
    for (int stave = kStaves / 2; stave < kStaves; stave++) {
        inside(stave, top_of(stave), kFull + 0.5, 0.80, 0.80);
        inside(stave, kFull + 0.5, level - 0.1, 0.44, 0.9);
    }
    add_handle(-0.42 * kPi, true, to);
    // Washing water is dull: soap and dust are in it, and light does not get to its bottom.
    const double wide = lerp(kFoot, kRim, level / kHigh) - kThick + 0.12;
    const int around = fine ? 20 : 12;
    to.lit_surface(around, 3, painted(Box::kAsh, Matter::kGlass, 1, 1, kLies), false, [&](int column, int row) {
        const double far = wide * (1 - row / 3.0), angle = kTau * column / around;
        // The near wall keeps some of the sky from it.
        return Modeller::Lit{{std::cos(angle) * far, std::sin(angle) * far, level}, 0.60 - 0.14 * std::max(std::sin(angle), 0.0) * (1 - row / 3.0)};
    });
    for (int stave = 0; stave < kStaves / 2; stave++) {
        // Seen from the south its left end is in the west. A narrow gap between two of them is dark.
        to.surface(across_stave, 2, of_stave(stave, 1.0, 0.62), [&](double across, double down) { return on_wall((stave + 0.96 - 0.92 * across) * turn, lerp(top_of(stave), 0, down)); });
    }
    for (int stave = 0; stave < kStaves; stave++) {
        to.surface(across_stave, 1, of_stave(stave, 1.12, 1), [&](double across, double down) { return on_wall((stave + 0.04 + 0.92 * across) * turn, top_of(stave), kThick * down); });
    }
    // Two bands of iron hold it together. Rust has made them brown and dull.
    for (const double z : {1.1, 4.5}) {
        to.surface(fine ? 14 : 8, 1, painted(Box::kRust, Matter::kRough, 0.62, 1, kLies), [&](double across, double down) { return on_wall(kPi * (1 - across), z + 0.45 - 0.9 * down, -0.12); });
    }
    add_handle(0.58 * kPi, false, to);
}

}  // namespace reclaim
