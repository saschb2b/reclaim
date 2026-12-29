// How the water comes back when it takes its time: two clocks for every place. One says when the water gets there, the other when something begins to grow. Both
// count days of ours (State::kDay) since the stone was lifted, so whoever sleeps finds what whoever waits has seen.
//
// A trial: only a picture asks for it (shot.cpp, days=). The game still has the quick way of Land::when.
#pragma once

#include "game/rules/land.h"

namespace reclaim {

struct Coming {
    double water, green;  // beside the water the first is when the ground gets wet
};
constexpr double kNeverComes = 3.95;  // later than all that a card of the meadow can wait for
Coming coming_at(double x, double y);
void let_it_come_slowly(Land& land);

}  // namespace reclaim
