// The voice of the small one: that of the chick of a plover, nearly one pure tone. The owner chose it on 2 January 2027. docs/research/small-voice.md says what each call is made of, and when it comes.
#pragma once

#include "game/rules/small_one.h"
#include "game/sound/noise.h"

namespace reclaim {

constexpr int kCallsOfEach = 3;  // the same call, and never quite the same twice
Wave plover(SmallOne::Call call, int k);

}  // namespace reclaim
