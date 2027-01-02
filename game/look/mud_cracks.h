// The mud that a lake has left, as it dries: one skin that tears open into plates, large and small ones side by side. At the old shore the cracks are wide. Further
// down it is still damp, and there they get finer until there are none beside the water. They are modelled, because the paint of the ground is too coarse for them.
#pragma once

#include <vector>

#include "draw/graphics.h"
#include "game/rules/land.h"

namespace reclaim {

using Corners = std::vector<beyond::Corner>;

struct MudCrack {
    struct Knot {
        double x, y, wide;  // from one side to the other
    };
    Knot knots[3];
};

// How far down from its old shore to the water of today a place is, from 0 to 1. `bed` and `now` say how far inside the water it was and is.
double way_down(double x, double y, double bed, double now);
double plate_at(double x, double y);  // a number of its own for the plate that lies there, from 0 to 1
// All those that have their middle in this part of the land
std::vector<MudCrack> mud_cracks(const Land& land, double left, double top, double right, double bottom);
void add_mud_crack(const MudCrack& crack, double z, Corners& to);

}  // namespace reclaim
