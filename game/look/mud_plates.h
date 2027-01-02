// Dried mud as a body. First it tears into large pieces, and those break on into smaller ones with finer cracks, which begin at the old ones and go across to the next.
// So a large one lies beside three small ones. Each piece has shrunk: its edge has dried first, stands up and reaches a little over the crack, and its middle is a dent.
#pragma once

#include <functional>
#include <vector>

#include "draw/graphics.h"

namespace reclaim {

using Corners = std::vector<beyond::Corner>;

struct MudPlate {
    double x = 0, y = 0;               // its middle
    std::vector<double> out_x, out_y;  // its corners around that, as the hands of a clock go
    double dry = 1, own = 0;           // from 0 to 1. Only dry ones are thick
};

// All those with their middle in this part of the land. `dry_at` says how dry the mud is at a place: where that is 0 there is none.
std::vector<MudPlate> mud_plates(double left, double top, double right, double bottom, const std::function<double(double x, double y)>& dry_at);
void add_mud_plate(const MudPlate& plate, double z, Corners& to);  // `z`: of the ground below it

}  // namespace reclaim
