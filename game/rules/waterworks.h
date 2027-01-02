// What people once built for the water: a channel of cut stone that the ground has closed over in places. The road crosses it on a bridge.
#pragma once

#include "game/rules/land.h"

namespace reclaim {

// From the rock below the step of the heath down to the lake. Where it has no depth twice in the middle of its way, a bridge goes over it.
std::vector<Channel::Section> channel_of_the_heath();

// Before the bridge a trodden way leaves the road and goes down into it.
const Line& way_into_channel();

// Where that way ends, steps go down into it and up again on the far side. They are cut through both of its edges.
constexpr double kStepsHalf = 13, kStepsLong = 27;  // pixels to each side of their line, and out from the edge
const Line& steps_through_channel();
double beside_steps(double x, double y);  // pixels from their line
bool leads_into_channel(double x, double y);   // whether the trodden way or the steps are there, where nothing grows

// Sinks it into the ground. Its sides are too steep to walk. Nothing grows in it, and below the sun the mud on its floor has curled up into loud skins.
void lay_channel(Land& land, std::vector<Channel::Section> line);

// Whether the curled mud lies there, on the floor below the bridge too. The strip along the left wall is free of it.
bool is_mud_below(const Land& land, double x, double y);

}  // namespace reclaim
