// How one of the pack answers a blow: which way it leans, how it falls apart, and where a piece of it is missing afterwards. Everything comes out of one direction, that of the blade, so that
// there is no movement for the front, the side or the back. The times are those of docs/research/impact.md.
//
// The ways here are in its body: x to its left, z ahead (hero_body.h).
#pragma once

#include <vector>

#include "view/living.h"

namespace reclaim {

struct Way {
    double x = 0, z = 0;
};

struct Blow {
    enum Case : uint8_t { kNone, kStands, kLeaps, kLast } how = kNone;
    double since = 0;          // seconds since the blade met it. As long as still() says it stands in its strongest pose.
    Way away;                  // where the blow drives it, in the land: x to the east, z to the south
    Way speed;                 // and where it was going, in pixels a second
    double up = 0;             // how high it was in the air

    double still() const { return how == kLast ? 0.13 : 0.10; }
    double lasts() const;      // until nothing of the blow can be seen in how it moves
    bool is_on() const { return how != kNone && since < lasts(); }
    double leans() const;      // from 1 to 0
    double after() const { return since - still(); }  // below 0: it still stands
    double high() const;       // in the air, now
};

// Of a way in the land, in the body of one who is turned like this
Way in_body(const Way& land, double turned);
// Leans the pose away from the blade, with its rim up on that side and dug in on the other one.
void lean(const Blow& blow, double turned, beyond::HeroPose& pose);
// Lets it come apart into `heap`, away from the blade. `spread`: how far the heap lies on that side
void come_apart(const Blow& blow, double turned, const beyond::HeroPose& heap, double spread, beyond::HeroPose& pose);

// The middle of a new gap, where a blade from `from` goes in. It is on its skin at rest (Living::gaps), beside those that are there already. `eye`: the side from which one looks. Where both
// sides are as good, it is that one.
beyond::Living::Gap gap_at(const beyond::HeroBody& body, const Way& from, const Way& eye, const std::vector<beyond::Living::Gap>& others);
// Where that place is in this pose
beyond::Vector gap_in(const beyond::HeroBody& body, const beyond::HeroPose& pose, const beyond::Living::Gap& gap);

}  // namespace reclaim
