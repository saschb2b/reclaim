// South of the northwest house. The tub and the few beans kept alive with wash water.
#pragma once

#include "game/rules/numbers.h"

namespace reclaim {

struct Wash {
    static constexpr Point kTub{229, 800}, kBeans{176, 800};
    static constexpr double kPour = 2.4;  // seconds, the water runs from 35 to 80 percent of the movement
};

}  // namespace reclaim
