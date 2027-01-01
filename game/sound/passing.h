// What one hears of a hill that walks past in the evening. docs/research/counting.md says why there have to be boards.
#pragma once

#include "game/sound/noise.h"

namespace reclaim {

Wave hill_step(int k, bool hurries);
Wave hill_boards(int k, bool leaves);  // its front feet step on the boards over a dry ditch, or its hind feet leave them

Wave plank_step(int k, bool runs);       // she herself on them, light and quick

}  // namespace reclaim
