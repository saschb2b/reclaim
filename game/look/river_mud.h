// What the last water of a river has left in a hollow of its bed: large pieces in the middle, and towards the edge smaller ones, until single ones lie apart between the gravel.
#pragma once

#include <functional>
#include <vector>

#include "game/look/mud_plates.h"

namespace reclaim {

// All those with their middle in this part of the land. `mud_at` says how much there is at a place, from 0 to 1.
std::vector<MudPlate> river_mud(double left, double top, double right, double bottom, const std::function<double(double x, double y)>& mud_at);

}  // namespace reclaim
