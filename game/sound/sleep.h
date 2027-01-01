// What one hears of somebody large who is asleep. docs/research/snore.md says why it is like this.
#pragma once

#include "game/sound/noise.h"

namespace reclaim {

constexpr double kSnoreLasts = 5.3;  // seconds: in, a catch, and out
Wave snore(int k);

}  // namespace reclaim
