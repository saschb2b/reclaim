// Dried mud as a body. First it tears into large pieces along wide cracks that run far. Those break on into smaller ones of about the same size, with narrow cracks that end at the wide ones,
// and never more than three meet in one point. Each piece has shrunk: its edge has dried first, stands up and reaches a little over the crack, and its middle is a dent.
// Whatever else has broken like that can take its shapes from `mud_plates`, too, and build its own body on them.
#pragma once

#include <functional>
#include <vector>

#include "draw/graphics.h"

namespace reclaim {

using Corners = std::vector<beyond::Corner>;

// How far down from its old shore to the water of today a place in a sunken lake is, from 0 to 1. `bed` and `now` say how far inside the water it was and is.
double way_down(double x, double y, double bed, double now);

struct MudPlate {
    double x = 0, y = 0;               // its middle
    std::vector<double> out_x, out_y;  // its corners around that, as the hands of a clock go
    double dry = 1, own = 0;           // from 0 to 1. Only dry ones are thick
    double size = 1;                   // of all its measures
    bool is_river = false;             // Then it is of the grey earth between the gravel, and thin, so it curls up more (river_mud.h).
};

// All those with their middle in this part of the land, and `size` times as large as those far out in the lake. `dry_at` says how dry the mud is at a place: where that is 0 there is none.
std::vector<MudPlate> mud_plates(double left, double top, double right, double bottom, double size, const std::function<double(double x, double y)>& dry_at);
void add_mud_plate(const MudPlate& plate, double z, Corners& to);  // `z`: of the ground below it

}  // namespace reclaim
