// What one hears of a hill that walks past in the evening. docs/research/counting.md says why there have to be boards.
#pragma once

#include "game/sound/noise.h"

namespace reclaim {

Wave hill_step(int k, bool hurries);
Wave hill_boards(int k, double pace);  // both of its ends on the boards over a dry ditch, at so many pixels a second
Wave hill_snorts(int k);

}  // namespace reclaim
