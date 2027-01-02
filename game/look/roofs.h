// Roofs of straw: one thick, soft skin that goes round the house, with the lines of its stalks down every slope (docs/research/roofs.md).
#pragma once

#include "view/modeller.h"

namespace reclaim {

// So far its eaves reach to both sides, to the north and to the south, how high they are and how much further up its ridge is, how much shorter that is on both
// sides, and where it lies. An old one has moss. `own` tells them apart.
struct Roof {
    double half, back, front, eaves, rises, shorter, middle;
    bool is_old;
    double own;
    double top() const { return eaves + rises; }
};

void add_roof(const Roof& roof, beyond::Modeller& to);

}  // namespace reclaim
