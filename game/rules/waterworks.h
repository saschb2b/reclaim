// What people once built for the water: a channel of cut stone that the ground has closed over in places. No land has one yet, a picture can ask for it.
#pragma once

#include "game/rules/land.h"

namespace reclaim {

// From the rock below the step of the heath down to the lake. Where it has no depth twice in the middle of its way, a bridge goes over it.
std::vector<Channel::Section> channel_of_the_heath();

// Sinks it into the ground. Its sides are too steep to walk, and nothing grows on them.
void lay_channel(Land& land, std::vector<Channel::Section> line);

}  // namespace reclaim
