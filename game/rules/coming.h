// How the water comes back when it takes its time: two clocks for every place. One says when the water gets there, the other when something begins to grow. Both
// count days of ours (State::kDay) since the stone was lifted, so whoever sleeps finds what whoever waits has seen.
#pragma once

#include "game/rules/land.h"
#include "game/rules/state.h"

namespace reclaim {

struct Coming {
    double water, green;  // beside the water the first is when the ground gets wet
    double full = 0;      // when that water is as deep there as it will be
};
constexpr double kNeverComes = 3.95;       // later than all that a card of the meadow can wait for
constexpr double kLongAgo = 3.9;           // Nothing comes any more. The clock stops there.
constexpr double kWaterRises = 9 / kDay;        // so long the water of a brook rises behind its front
constexpr double kIsleIsOne = 0.50;        // from here on nobody gets there on foot, and the pod opens
constexpr Point kWheel{478, 957};          // where the brook turns the wheel of the mill
Coming coming_at(double x, double y);
double beans_planted();                // when Okka has made her new bed at the end of the ditch
constexpr double kBeansClimb = 2.2;    // So many days later they are at the top of their poles.
void let_it_come_slowly(Land& land);

// How a corner of the land looks after so many days. It needs no history: a piece that was away is right at once. Outside of its time nothing of it changes, so
// nobody has to ask again.
struct LandCorner {
    double x, y;          // in the world: two pieces have the corners of their common edge both
    double inside;        // how far it is from the bank, above 0 in the water
    double water, green;  // Coming
    double low;           // from 0 on a height to 1 in a hollow
};
double bed_at(double x, double y);                 // how far inside the bed of the lake, a brook or the ditch a place of the heath lies. Its banks are the steepest
double low_at(double x, double y, double inside);  // Where it is low the rain of the first evening stays longest. All of that ground falls towards the water.
struct Span {
    double first, last;
};
double wet_there(const LandCorner& at, double days);    // how dark the ground is, from the rain and from the water beside it
double green_there(const LandCorner& at, double days);  // how much of the awake land shows
double green_there(const Span& time, bool is_bed, double days);  // the same for who keeps green_time, and asks again and again
bool is_bed(double inside);
Span wet_time(const LandCorner& at);
Span green_time(const LandCorner& at);
// About a third of the trees did not live until the water came. They stand white in the green land, and one remembers the drought by them. The others only sleep: they have their bark, and
// some leaves of the last year. By the water and around her garden all of them live, and the large one at the old bridge is dead.
bool stays_dead(const Land& land, const Thing& tree);

}  // namespace reclaim
