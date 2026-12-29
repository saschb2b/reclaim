// The trees of the heath. They are those of the engine's forest (view/forest_trees.h): oaks, limes, willows at the banks, and firs.
//
// As long as the land is dry each of them stands there bare, on the wood of the oldest one. When the water has come to its roots every bough gets its
// leaves back, one after the other. It has always as many corners, so it can stay at its place in the mesh.
#pragma once

#include <vector>

#include "draw/graphics.h"
#include "game/rules/land.h"
#include "view/season.h"

namespace reclaim {

// `green` says how much of its leaves is there, from 0 to 1. The middle of its trunk is where the thing stands.
void add_tree(const Thing& thing, double green, const beyond::Season& season, std::vector<beyond::Corner>& to);
double reach_of(const Thing& thing);  // of its crown to each side

// Leaves from the one with this number of corners on unfold where they are, some of them long before others. `own` tells plants apart.
void unfold(std::vector<beyond::Corner>& of, size_t first, double much, double own);

}  // namespace reclaim
