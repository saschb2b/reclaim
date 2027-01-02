#include "game/rules/ditch.h"

namespace reclaim {

namespace {

// The land is level there, so whoever dug it had to go deeper on the way to let it run.
const Line& line() {
    static const Line kLine{{730, 768}, {676, 752}, {610, 770}, {540, 792}, {484, 800}, {452, 822}, {436, 862}, {434, 900}};
    return kLine;
}

// Its banks have crumbled, here more and there less.
double half_at(double x, double y) { return 10 + 2.4 * (noise(x / 21, y / 21, 611) - 0.5); }

}  // namespace

Ditch ditch_at(double x, double y) {
    constexpr double kBeginsDeep = 3, kEndsDeep = 6;
    if (x < 400 || x > 740 || y < 725 || y > 925) return {};
    const Beside here = beside(x, y, line());
    const double half = half_at(x, y);
    return {half - here.far, lerp(kBeginsDeep, kEndsDeep, here.along) * (1 - smooth(2.5, half + 1, here.far)), here.along};
}

double inside_ditch(double x, double y) {
    constexpr double kFar = 135;
    if (x < 434 - kFar || x > 730 + kFar || y < 752 - kFar || y > 900 + kFar) return -1e9;
    return half_at(x, y) - beside(x, y, line()).far;
}

}  // namespace reclaim
