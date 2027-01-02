// The gate and the wood of her yard, and what stands on her table: where it is, what of it is in the way, and how it can change. game/look/home_things.h draws it.
#pragma once

#include "game/rules/land.h"

namespace reclaim {

// A leaf hangs on the post in the north and opens into the yard. Then it lies to the west. Low walls of field stones go on to both sides.
struct Gate {
    static constexpr double kLine = 748, kHinge = 268, kPost = 324, kLeaf = 50;  // from north to south
    static constexpr double kWall = 64;                                         // so far to both sides
    static void build(Land& land);
    static void leave_out(Land& land);                                          // The trial in clay has its own way in.
    static void open(Land& land, bool is_open);                                 // which cells its leaf fills
    static bool is_open(const Land& land);
    static bool sweeps(double x, double y) { return x < kLine + 3 && y > kHinge - 3 && length(x - kLine, y - kHinge) < kLeaf + 4; }  // Nothing grows where it goes.
};

// Her wood, split and stacked beside the way from the gate to the bench, and the block on which she splits it
constexpr Point kWoodPile{320, 311};  // its foot in front
void build_wood_pile(Land& land);

// What happens on the table. 0 is Gran, who sits beside the fire, and 1 is Taper, below the window.
struct Tea {
    double in_cup[2] = {0.9, 0.9};         // from 0 to 1
    bool spoon_in[2] = {false, false};     // in the cup: whoever does that has had enough
    double sugar = 0;                      // the largest piece: 0 in the bowl, 1 beside Taper's cup
    bool has_pot = true;                   // it stands there, and nobody has it in the hand
    bool operator==(const Tea& other) const {
        return in_cup[0] == other.in_cup[0] && in_cup[1] == other.in_cup[1] && spoon_in[0] == other.spoon_in[0] && spoon_in[1] == other.spoon_in[1] && sugar == other.sugar && has_pot == other.has_pot;
    }
};

}  // namespace reclaim
