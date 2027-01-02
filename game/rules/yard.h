// The gate and the wood of her yard, and what stands on her table: where it is, what of it is in the way, and how it can change. game/look/home_things.h draws it.
#pragma once

#include "game/rules/land.h"

namespace reclaim {

// A leaf hangs on the post in the north and opens into the yard. Then it lies to the west. Low walls of field stones go on to both sides.
struct Gate {
    static constexpr Point kHarm{734, 296}, kCart{768, 278}, kWell{706, 360};
    static constexpr double kLift = 6;  // seconds to draw up the bucket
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

// It stands where somebody has put it down. Whoever walks into it pushes it a little, and then it rocks and stands still again.
struct Bucket {
    static constexpr double kHalf = 3.4;  // of its rim, and a good circle for who walks into it
    static constexpr double kRocks = 1.4, kSlides = 0.14;  // seconds
    bool is_there = false;
    Point at;              // the middle of its foot
    double way = 0;        // in which it was pushed
    double since = kRocks;  // seconds, and from kRocks on it is still
    void knock(double way_in) {
        if (since > 0.25) way = way_in, since = 0;
    }
    void step(double dt);
    double leans() const;  // along `way`, as an angle
};

// What is on the table in the evening. Gran takes beans out of their pods, and Taper may stay up until her cup is empty.
struct Tea {
    int cup = 0;          // Taper's: 5 is full, 0 is empty
    int pods = 0;         // the heap in front of Gran: 4 is all of it, 1 is what stays that evening. On other days there are no beans, and no bowl
    bool has_cup = true;  // on the table, and not in Taper's hands
    bool has_pot = true;  // on the table, and not in Gran's hand
    bool operator==(const Tea& other) const { return cup == other.cup && pods == other.pods && has_cup == other.has_cup && has_pot == other.has_pot; }
};

}  // namespace reclaim
