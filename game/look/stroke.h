// The way of the blade in a sweep, for the picture: when it gets to a place, and what that does to something light. How far it reaches the rules say (skills.cpp),
// and how it goes one sees on Taper: from one side of her to the other, and down on the picture whenever she looks to the side.
#pragma once

#include "game/rules/numbers.h"
#include "view/vector.h"

namespace reclaim {

struct Stroke {
    static constexpr double kReach = 32, kHalf = 1.3, kLasts = 0.2, kWaits = 0.03;  // pixels, radians to each side, and seconds
    // 1: as the hands of a clock go. The same line as in Taper::moment
    static double side(double dir) { return std::fabs(std::cos(dir)) > std::fabs(std::sin(dir)) && std::cos(dir) > 0 ? 1 : -1; }
    // Where it points after so many seconds, from the way that she looks
    static double angle(double dir, double after) { return side(dir) * kHalf * (2 * smooth(0, 1, (after - kWaits) / kLasts) - 1); }
    struct Meets {
        double after = -1;     // seconds, or below 0: it does not
        beyond::Vector blow;   // pixels in a second
    };
    static Meets meets(double x, double y, double dir, double at_x, double at_y, double reach) {
        const double far = length(at_x - x, at_y - y), aside = turn(dir, std::atan2(at_y - y, at_x - x)), way_round = side(dir);
        if (far > reach || (far > 12 && std::fabs(aside) > kHalf + 0.25 && reach < 1e6)) return {};
        const double part = clamp(aside * way_round / kHalf, -1, 1) * 0.5 + 0.5, way = dir + aside + way_round * kPi / 2;
        // Along with the blade, and more and more out to where she looks
        return {kWaits + kLasts * part, {std::cos(way) * 88 + std::cos(dir) * 150, std::sin(way) * 88 + std::sin(dir) * 150, 165}};
    }
};

}  // namespace reclaim
