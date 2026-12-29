// Everything that stands on a land, built from the engine's simple shapes (view/modeller.h). Each of them has its foot at a place of the land.
//
// There is no depth buffer: what is added later lies over what came before.
#pragma once

#include <vector>

#include "game/rules/land.h"
#include "view/modeller.h"
#include "view/plants.h"

namespace reclaim {

using Corners = std::vector<beyond::Corner>;

// What a thing is like at the moment.
struct Look {
    double awake = 0;        // how much of its green is there, from 0 to 1
    double garden = 0;       // of what grows around her stone, from 0 to 3
    double turned = 0;       // of the mill's wheel
    bool lit = false;        // the fire, or the window
    bool taken = false;      // the pod has given what was in it
    bool lee_is_east = true; // on that side the doors are open
    bool autumn = false;     // the leaves have turned
};

// The bodies of a thing, and what it has of plants. `change` is true for what looks different from time to time: it has a place of its own in the mesh.
struct Built {
    Corners body, plant;
    double wide = 0, deep = 0;  // of the dark below it. 0: none
};
// `leaves`: with every leaf of its plants, or as nets with pictures of them (view/plant_page.h)
Built build(const Thing& thing, const Look& look, bool leaves);
bool changes(Thing::Kind kind);

// Bushes that come with the water, and small trees
beyond::Tree alder(double size);
beyond::Tree bush(double size, bool is_dry);

}  // namespace reclaim
