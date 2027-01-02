// South of the northwest house. The tub and the few beans kept alive with wash water.
#pragma once

#include <cmath>

#include "game/rules/numbers.h"

namespace reclaim {

struct Wash {
    static constexpr Point kTub{229, 800}, kBeans{176, 800};
    static constexpr double kPour = 2.4;  // seconds, the water runs from 35 to 80 percent of the movement
    static constexpr double kWide = 43, kDeep = 15;  // of the bed below the beans, from west to east and from north to south
    static constexpr double kTubWide = 9.4;          // half of it
    // Where nothing else grows
    static bool has(double x, double y) {
        return (std::fabs(x - kBeans.x) < kWide / 2 - 3 && std::fabs(y - kBeans.y) < kDeep / 2 - 1) || length(x - kTub.x, y - kTub.y) < kTubWide + 1;
    }
};

}  // namespace reclaim
