// The ditch that somebody dug by hand, from the west bank of the lake to a bed of beans in the lee of a house, and the boards by which a cart gets over it.
// It is dry and cracked, and it runs again when the water is back.
#pragma once

#include "game/rules/numbers.h"

namespace reclaim {

// Loose boards beside each other, from bank to bank. They lie from north to south, as everybody walks who passes there: the pack does it each evening.
struct Boards {
    double x = 0, y = 0, wide = 0, deep = 0, high = 0;  // the middle, the whole size, and how high one stands on them. `wide` 0: there are none
    bool carry(double at_x, double at_y) const { return wide > 0 && std::fabs(at_x - x) < wide / 2 && std::fabs(at_y - y) < deep / 2; }
    // Earth has been trodden up against both of their ends, so nobody has to climb.
    double lift(double at_x, double at_y) const { return wide > 0 && std::fabs(at_x - x) < wide / 2 ? high * smooth(-6, 1, deep / 2 - std::fabs(at_y - y)) : 0; }
};
constexpr Boards kCrossing{484, 800, 48, 36, 2.8};

// The new bed is beside the mill house. The old one, kBed, is in the lake.
constexpr Point kNewBed{460, 884};
inline double bed_edge(double x, double y) {
    return std::min(20 - std::fabs(x - kNewBed.x), 16 - std::fabs(y - kNewBed.y));
}

struct Ditch {
    double inside = -1e9;  // how far from its nearer bank, below 0 outside of it
    double deep = 0;       // so much of the ground is gone there, in pixels
    double when = 0;       // and when the water gets there
};
Ditch ditch_at(double x, double y);

}  // namespace reclaim
