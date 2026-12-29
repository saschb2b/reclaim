#pragma once

#include <functional>

#include "game/rules/rules.h"
#include "system/input.h"

namespace reclaim {

enum class EveningRun { kAll, kStay, kRun, kTwitch };

// Each step goes through Hand. What the screen sees is exactly what the player sees after that step.
using Picture = std::function<bool(const Rules&, const Input&, int)>;
bool journey(beyond::Input& devices, bool keys, int seed, const Picture& picture, int hold_skill = 19, EveningRun visit = EveningRun::kAll);

}  // namespace reclaim
