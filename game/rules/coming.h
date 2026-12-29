// How the water comes back when it takes its time: two clocks for every place. One says when the water gets there, the other when something begins to grow. Both
// count days of ours (State::kDay) since the stone was lifted, so whoever sleeps finds what whoever waits has seen.
//
// A trial: only a picture asks for it (shot.cpp, days=). The game still has the quick way of Land::when.
#pragma once

#include "game/rules/land.h"

namespace reclaim {

struct Coming {
    double water, green;  // beside the water the first is when the ground gets wet
};
constexpr double kNeverComes = 3.95;  // later than all that a card of the meadow can wait for
Coming coming_at(double x, double y);
void let_it_come_slowly(Land& land);

// How a corner of the land looks after so many days. It needs no history: a piece that was away is right at once. Outside of its time nothing of it changes, so
// nobody has to ask again.
struct LandCorner {
    double x, y;          // in the world: two pieces have the corners of their common edge both
    double inside;        // how far it is from the bank, above 0 in the water
    double water, green;  // Coming
    double low;           // from 0 on a height to 1 in a hollow
};
struct Span {
    double first, last;
};
double wet_there(const LandCorner& at, double days);    // how dark the ground is, from the rain and from the water beside it
double green_there(const LandCorner& at, double days);  // how much of the awake land shows
Span wet_time(const LandCorner& at);
Span green_time(const LandCorner& at);
// About a third of the trees did not live until the water came. They stand white in the green land, and one remembers the drought by them. The others only sleep: they have their bark, and
// some leaves of the last year. By the water and around her garden all of them live, and the large one at the old bridge is dead.
bool stays_dead(const Land& land, const Thing& tree);

}  // namespace reclaim
