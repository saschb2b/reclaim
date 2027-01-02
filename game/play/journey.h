#pragma once

#include <functional>

#include "game/rules/rules.h"
#include "system/input.h"

namespace reclaim {

enum class EveningRun { kAll, kStay, kRun, kTwitch, kMorning, kGrounds, kBlows, kSnores, kDry, kHills, kBelow, kDusk };  // kMorning stays by the fire and then in the autumn, kGrounds walks over each ground of the heath, kBlows is a short fight, kDry goes from straw over bare earth into heather, kSnores goes up to the sleeping pack, kHills is the dusk at the camp, kBelow stands at night below the bridge of the old channel, kDusk goes down there while the six walk to the mud, and back by the road

// Each step goes through Hand. What the screen sees is exactly what the player sees after that step.
using Picture = std::function<bool(const Rules&, const Input&, int)>;
void press(beyond::Input& devices, bool keys, Input in);
bool turns(beyond::Input& devices, Rules& state, const Picture& picture);
bool run_to_fenna(beyond::Input& devices, Rules& state, const Picture& picture);
bool journey(beyond::Input& devices, bool keys, int seed, const Picture& picture, int hold_skill = 19, EveningRun visit = EveningRun::kAll);

}  // namespace reclaim
