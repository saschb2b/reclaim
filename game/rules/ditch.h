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

struct Ditch {
    double inside = -1e9;  // how far from its nearer bank, below 0 outside of it
    double deep = 0;       // so much of the ground is gone there, in pixels
    double along = 0;      // from 0 at the lake to 1 at its end. When the water gets there is for coming.h
};
Ditch ditch_at(double x, double y);  // what the rules know of it. That ends about 35 pixels from it
double inside_ditch(double x, double y);  // the same `inside`, but for at least 120 pixels around it. The ground stays damp as far as that

// The bed at its end, two ridges from north to south with five pairs of poles on each. Okka makes it once the ditch runs, so until then only the place is there.
struct BeanBed {
    static constexpr double kLeft = 466, kBetween = 27, kTop = 850, kStep = 13, kHigh = 4.2;  // the middle of the first ridge, how far it is to the next, and between two pairs
    static constexpr int kRidges = 2, kPairs = 5;
    static constexpr int kMended = 3, kCrooked = 6;  // She has done it alone, and with what there was.
    static constexpr double kWide = 27, kDeep = kPairs * kStep + 5;  // of a ridge
    static constexpr bool is_first(int pair) { return pair % kPairs == 0; }
    // Grass stands up to its edge and a little over it.
    static bool has(double x, double y) { return std::fabs(x - kLeft - kBetween / 2) < (kBetween + kWide) / 2 - 4 && y > kTop + 4 && y < kTop + kDeep - 4; }
};

}  // namespace reclaim
