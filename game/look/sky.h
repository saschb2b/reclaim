// The light over the land. What a time of the day looks like, and what a shower does to that, is all the engine's (view/hours.h): this only says what the
// land is like at noon, what time it is, and what the weather of the rules is.
#pragma once

#include "game/rules/rules.h"
#include "view/hours.h"
#include "view/mood.h"

namespace reclaim {

struct Sky {
    beyond::Mood noon;
    beyond::Hour hour;
};
Sky sky_of(const Rules& state);
Sky sky_of_map(const Rules& state);  // for a picture of all of the land: always the same afternoon, and dry

// The clock of the rules, from 0 to 1, as the engine counts the hours of a day. The day of the rules begins at a quarter past six.
constexpr float kCloudsWide = 1000;  // pixels of the land that the picture of their shadows goes over. A cloud is wider than a fight

double hours_of(double clock);

}  // namespace reclaim
