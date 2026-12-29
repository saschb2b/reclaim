// A bank: the ground rises gently to an edge and breaks off there. Whoever stands behind the edge is hidden from whoever stands below it.
#pragma once

#include "game/rules/land.h"

namespace reclaim {

struct Bank {
    Line line;          // of the edge. On the left hand of whoever walks along it the ground breaks off
    double high = 20;   // the eyes of the pack are 12 over the ground
    double back = 56;   // so far behind the edge the rise begins
};

// The edge itself, a point every few pixels. Where a piece has slipped it bites back, so it shows a side to the south again and again.
struct Lip {
    Point at, out;   // and the way down from it, 1 long
    double high = 0;
};
std::vector<Lip> lip_of(const Bank& bank);

// Raises the ground, takes the way up the steep side, makes the grass thin on top and thick below, and lays the pieces of the edge down.
void add_bank(Land& land, const Bank& bank);

}  // namespace reclaim
