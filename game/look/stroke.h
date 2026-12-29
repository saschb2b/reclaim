// The way of the blade in a sweep, for the picture: when it gets to a place, and what that does to something light. How far it reaches the rules say (skills.cpp).
#pragma once

#include "game/rules/numbers.h"
#include "view/vector.h"

namespace reclaim {

struct Stroke {
    static constexpr double kReach = 32, kHalf = 1.25, kLasts = 0.15, kWaits = 0.03;  // pixels, radians to each side, and seconds
    static constexpr double kSide = 1;  // She is left-handed: it goes from her left to her right, as the hands of a clock do.
    // Where it points after so many seconds, from the way that she looks
    static double angle(double after) { return kSide * kHalf * (2 * smooth(0, 1, (after - kWaits) / kLasts) - 1); }
    struct Meets {
        double after = -1;     // seconds, or below 0: it does not
        beyond::Vector blow;   // pixels in a second
    };
    static Meets meets(double x, double y, double dir, double at_x, double at_y, double reach) {
        const double far = length(at_x - x, at_y - y), aside = turn(dir, std::atan2(at_y - y, at_x - x));
        if (far > reach || (far > 12 && std::fabs(aside) > kHalf + 0.25 && reach < 1e6)) return {};
        const double part = clamp(aside * kSide / kHalf, -1, 1) * 0.5 + 0.5, way = dir + aside + kSide * kPi / 2;
        // Along with the blade, and more and more out to where she looks
        return {kWaits + kLasts * part, {std::cos(way) * 62 + std::cos(dir) * 128, std::sin(way) * 62 + std::sin(dir) * 128, 88}};
    }
};

}  // namespace reclaim
