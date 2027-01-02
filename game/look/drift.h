#pragma once

#include "game/look/things.h"

// The sand that the wind has laid down in the lee of a boulder.
namespace reclaim {

// `to` gets the sand, and `rough` the blades in it. With the water it goes: grass holds what is left of it.
void add_drift(const Thing& thing, double awake, beyond::Modeller& to, beyond::Modeller& rough);
// How much of the ground at a place is this sand, from 0 to 1. It lies thinner and thinner around the drift, so that nobody sees where that ends.
double sand_of(const Thing& drift, double x, double y);

}  // namespace reclaim
