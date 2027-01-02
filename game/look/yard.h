// What people leave where they live: a fireplace, wood under the eaves, a broom that leans at the wall. All of it is seen only, and nothing of it is in the way.
#pragma once

#include "game/look/things.h"
#include "view/modeller.h"

namespace reclaim {

void add_fireplace(const Look& look, bool has_kettle, beyond::Modeller& to);
// What they sit on at the camp (kLogs and kStumps in land.h). One has to see it beside a skirt, or nobody sees that she sits.
void add_log(const Point& way, beyond::Modeller& to);
void add_stump(beyond::Modeller& to);
void add_her_things(const Look& look, double half, beyond::Modeller& to);  // before the front of her house, which is so wide to both sides

}  // namespace reclaim
