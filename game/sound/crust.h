// The dry earth on the small one, and how it comes off when somebody has given it a sip. docs/research/small-voice.md says why it is like this.
#pragma once

#include "game/sound/noise.h"

namespace reclaim {

constexpr double kCracksFor = 0.70;                   // seconds in which the cracks spread
constexpr double kLargeLands = 0.38, kSmallLands = 0.47;  // after a piece has come off, as it flies in the picture (look/deeds_hits.cpp)
Wave crust_cracks();
Wave crust_falls(int k);  // One piece comes off, a large clod lands, and a small one after it.
Wave crust_shakes();      // what is loose, when it shakes itself

}  // namespace reclaim
