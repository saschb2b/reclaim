// What her blade does, as sounds. docs/research/strikes.md says why they are like this.
#pragma once

#include "game/sound/noise.h"

namespace reclaim {

Wave miss(int k);
Wave peat(int k, bool ends);
Wave clink(int k);

}  // namespace reclaim
