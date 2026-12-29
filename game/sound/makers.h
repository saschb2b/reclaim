// How each thing makes its noise. docs/research/sound.md says where the numbers come from.
#pragma once

#include <functional>
#include <vector>

#include "game/sound/noise.h"

namespace reclaim {

// Every sound of the game, as the mixer counts them. What has several after it is never the same twice.
enum Sounding {
    kLeavesSoft, kLeavesHard,    // a crown, from a breath of wind and from a strong one
    kBladesSoft, kBladesHard,    // the same for a meadow
    kTwigs,                      // what hums without leaves
    kAir,                        // at the ear that stands in the wind
    kFlames, kGlow,              // of a fire: what flutters, and what hisses
    kCatches,                    // it takes hold
    kDeepLeft, kDeepRight,       // one breath of what lies under the step, for each ear
    kCracks, kCracksEnd = kCracks + 10,
    kEarthSteps = kCracksEnd, kEarthEnd = kEarthSteps + 6,
    kGrassSteps = kEarthEnd, kGrassEnd = kGrassSteps + 6,
    kSoundings = kGrassEnd
};

Wave make_sound(int which);
const char* name_of_sound(int which);
constexpr bool is_loop(int which) { return which <= kGlow; }

}  // namespace reclaim
