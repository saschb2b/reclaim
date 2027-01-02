// Everything that stands on a land, built from the engine's simple shapes (view/modeller.h). Each of them has its foot at a place of the land.
//
// There is no depth buffer: what is added later lies over what came before.
#pragma once

#include <vector>

#include "game/rules/land.h"
#include "game/rules/yard.h"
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
    bool is_packed = false;  // The long knife and the pot for the ember have gone with her.
    bool lee_is_east = true; // on that side the doors are open
    bool autumn = false;     // the leaves have turned
    bool sleeps = false;     // a tree without leaves has its bark, and is not dead
    double inside = 0;       // how far the roof and the front of her house have given way, so that one sees who is in there
    double gate = 1;         // how far that of the yard is open
    Tea tea;                 // what is on her table
    bool in_bed = false;     // somebody lies under the quilt of the child
    int pane = 0;            // what is behind its window: how dark it is at home, in twentieths
};

// The bodies of a thing, and what it has of plants. `change` is true for what looks different from time to time: it has a place of its own in the mesh.
struct Built {
    Corners body, plant;
    double wide = 0, deep = 0;  // of the dark below it. 0: none
};
// `leaves`: with every leaf of its plants, or as nets with pictures of them (view/plant_page.h)
Built build(const Thing& thing, const Look& look, bool leaves);
bool changes(Thing::Kind kind);

// What has broken off where a ledge ends and no other one goes on: `side` is -1 for its left end. Blocks lean against it and get lower, so that it goes into the ground.
void add_ledge_end(const Thing& ledge, int side, Corners& to);

// A stone that lies loose, half sunken into what the wind has left
void add_loose(double x, double y, double z, double r, double own, Corners& to);

// The logs and stumps around the fire of the camp, one after the other. `back` is where its turn is: whoever sits on it has to come after it.
struct CampWood {
    Point at;
    double back = 0;
    Corners body;
};
std::vector<CampWood> camp_wood(const Land& land);

// How high its foot stands. A ledge and a bank are where their turf goes on behind them at the same height.
double foot_of(const Land& land, const Thing& thing);
constexpr double kWallFrom = 30;  // A step of the ground is lower than that, and what is higher is a wall.
bool has_turf(const Thing& ledge);  // A high wall of rock is bare for long stretches.
// The turf over a ledge: where it ends in front, for a place so far to the right of its middle, and how high it lies at a place of the land.
// Both numbers for places without any are far below all ground, which may itself lie lower than 0: in a river bed, for one.
constexpr double kNoTurf = -1e9, kBareStone = -2e9;  // beside it, and on the bare stone in front of it
double turf_front(const Thing& ledge, double x);
double turf_reach(const Thing& bank, double along);  // The same for a piece of a bank, from 0 to 1 along it
double turf_over(const Land& land, const Thing& ledge, double x, double y);

// Bushes that come with the water, and small trees
beyond::Tree alder(double size);
beyond::Tree bush(double size, bool is_dry);

}  // namespace reclaim
