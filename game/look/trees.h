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
// Without `leaves` it is a few nets that show pictures of it (view/plant_page.h), as in the lighter qualities.
// How far the leaves have turned after she has died
// A fir stays as it is in the autumn, and nothing falls from it.
inline bool keeps_its_leaves(const Thing& tree) { return static_cast<int>(tree.look) == 3; }
inline beyond::Season late_autumn() { return {beyond::Season::kAutumn, 0.62f}; }

// One that `sleeps` has its bark, some moss and a few small leaves before it is green.
void add_tree(const Thing& thing, double green, const beyond::Season& season, bool leaves, std::vector<beyond::Corner>& to, bool sleeps = false);
// The same tree for an eye straight above it, for the map: its crown, or as long as it is dry some thin bare boughs around one place. That hides what it stands on.
void add_tree_from_above(const Thing& thing, double green, const beyond::Season& season, std::vector<beyond::Corner>& to);
double reach_of(const Thing& thing);  // of its crown to each side

// Leaves from the one with this number of corners on unfold where they are, some of them long before others. `own` tells plants apart.
void unfold(std::vector<beyond::Corner>& of, size_t first, double much, double own);
// The same of a net, which would fall apart like that: it swells as a whole around the middle of its crown, which is over this place.
void swell(std::vector<beyond::Corner>& of, size_t first, double much, double x, double y);

}  // namespace reclaim
