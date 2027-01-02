// The way along the edge of the hole, from Gran's gate to the dead river (docs/THE-EDGE.md). The rules and the picture ask here where the ground ends.
//
// Places are those of this land. It begins at a corner of its own, because the picture still knows the water and the sands of the heath by their places.
#pragma once

#include "game/rules/land.h"

namespace reclaim::rim {

constexpr Point kCorner{320, 1400};
constexpr Point kGate{kCorner.x + 300, kCorner.y + 400}, kNose{kCorner.x + 1490, kCorner.y + 636}, kMouth{kCorner.x + 1862, kCorner.y + 512};

// Here a piece of the edge has broken off: so wide, and so far into the ground. `x` begins at the corner.
struct Broken { double x, wide, deep; };
constexpr Broken kBroken[] = {{-60, 30, 12}, {212, 40, 15}, {440, 34, 14}, {905, 44, 17}, {1290, 30, 12}, {1716, 34, 13}, {2030, 38, 15}};

double coast(double x);                     // the row in which the ground ends there. The hole is south of it
double beyond(double x, double y);          // how far a place lies beyond that, and below 0 on the ground
Point outward(double x, double y);          // the way to the hole from there, 1 long
// The dry river. It comes down in bends, and on the outer side of each of them it has cut a steep bank (bank.h).
double bed(double y);                       // the column of its middle
double low(double x, double y);             // how far its bed and its flat banks lie below the meadow there
Line way();                                 // from the gate to the nose, and up the bed of the river
Land make();

}  // namespace reclaim::rim
