// The way of the blade in a sweep, for the picture: when it gets to a place, and what that does to something light. How far it reaches the rules say (skills.cpp),
// and how it goes one sees on Taper: from one side of her to the other, and down on the picture whenever she looks to the side.
#pragma once

#include "game/rules/blade.h"
#include "view/vector.h"

namespace reclaim {

struct Stroke : Blade {
    struct Meets {
        double after = -1;     // seconds, or below 0: it does not
        beyond::Vector blow;   // pixels in a second
    };
    static Meets meets(double x, double y, double dir, double at_x, double at_y, double reach) {
        const double far = length(at_x - x, at_y - y), aside = turn(dir, std::atan2(at_y - y, at_x - x)), way_round = side(dir);
        if (far > reach || (far > 12 && std::fabs(aside) > kHalf + 0.25 && reach < 1e6)) return {};
        const double way = dir + aside + way_round * kPi / 2;
        // Along with the blade, and more and more out to where she looks
        return {arrives(dir, aside), {std::cos(way) * 88 + std::cos(dir) * 150, std::sin(way) * 88 + std::sin(dir) * 150, 165}};
    }
};

}  // namespace reclaim
