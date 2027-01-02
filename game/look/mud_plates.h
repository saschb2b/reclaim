// The mud that a lake has left, as it dries: plates that shrink away from each other and bend up at their edges, large and small ones side by side. Further down it is
// still damp, and there they are flat and dark and close together, until there are none beside the water.
#pragma once

#include <vector>

#include "draw/graphics.h"
#include "game/rules/land.h"

namespace reclaim {

using Corners = std::vector<beyond::Corner>;

struct MudPlate {
    double x = 0, y = 0;
    std::vector<double> out_x, out_y;  // its corners around that place, as the hands of a clock go
    double damp = 0, own = 0;          // from 0 to 1
};

// How far down from its old shore to the water of today a place is, from 0 to 1. `bed` and `now` say how far inside the water it was and is.
double way_down(double x, double y, double bed, double now);
// All those with their middle in this part of the land
std::vector<MudPlate> mud_plates(const Land& land, double left, double top, double right, double bottom);
void add_mud_plate(const MudPlate& plate, double z, Corners& to);

}  // namespace reclaim
