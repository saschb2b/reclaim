#include "game/rules/ditch.h"

namespace reclaim {

Ditch ditch_at(double x, double y) {
    // The land is level there, so whoever dug it had to go deeper on the way to let it run.
    static const Line kLine{{712, 768}, {676, 752}, {610, 770}, {540, 792}, {484, 800}, {452, 822}, {436, 862}, {428, 900}};
    constexpr double kHalf = 10, kBeginsDeep = 3, kEndsDeep = 6, kFrom = 0.46, kTill = 0.69;
    if (x < 400 || x > 740 || y < 725 || y > 925) return {};
    const Beside here = beside(x, y, kLine);
    // Its banks have crumbled, here more and there less.
    const double half = kHalf + 2.4 * (noise(x / 21, y / 21, 611) - 0.5);
    return {half - here.far, lerp(kBeginsDeep, kEndsDeep, here.along) * (1 - smooth(2.5, half + 1, here.far)), lerp(kFrom, kTill, here.along)};
}

}  // namespace reclaim
