// What people leave where they live: a fireplace, wood under the eaves, a broom that leans at the wall. All of it is seen only, and nothing of it is in the way.
#pragma once

#include "game/look/things.h"
#include "view/modeller.h"

namespace reclaim {

void add_fireplace(const Look& look, bool has_kettle, beyond::Modeller& to);
void add_her_things(const Look& look, double half, beyond::Modeller& to);  // before the front of her house, which is so wide to both sides

}  // namespace reclaim
