// What somebody does to the land, as one sees it: what a blade sweeps off a path, what flies and lands, what burns, what grows for a while, and what floats.
//
// The rules decide all of it. This looks at their state and at what has just happened in it (State::events), and makes light, matter and movement of that, with the
// effects of the engine (view/own_effects.h) and with small bodies (small_things.h).
#pragma once

#include <cstdint>
#include <vector>

#include "game/look/blown.h"
#include "game/look/growing.h"
#include "game/look/fires.h"
#include "game/rules/rules.h"
#include "view/loose_bodies.h"
#include "view/own_effects.h"

namespace reclaim {

class Figures;
class SmallOne;

class Deeds {
public:
    void begin();
    void step(const Rules& state, const Figures& figures, double seconds);  // after every step of the rules, so that nothing of it is lost
    void show(const Rules& state, beyond::Effects& effects);  // between Effects::begin and end
    const beyond::LooseBodies& bodies() const { return bodies_; }

private:
    using Fx = beyond::OwnEffects;
    struct Told;
    void answer(const Rules& state, const Told& told, Fx& fx);
    void show_stroke(const Rules& state, Fx& fx);
    void show_blade(const Rules& state, double from, double to, Fx& fx);
    void show_shots(const Rules& state, Fx& fx);
    void show_gusts(const Rules& state, Fx& fx);
    void show_growth(const Rules& state, Fx& fx);
    void show_leaves(const Rules& state, Fx& fx);
    void show_talk(const Rules& state, Fx& fx);
    Point where_met(const Rules& state, const Event& event) const;
    beyond::Vector way_of(const Event& event) const;
    void tear(const Rules& state, const Told& told);
    void step_sods(const Rules& state, double seconds);
    void show_sods(const Rules& state, Fx& fx);
    void shed(const SmallOne& small);  // what falls off it when it wakes
    void show_earth(const Rules& state, Fx& fx);  // and what the wind takes off it
    void crumble(const Rules& state, const Event& event, double much, Fx& fx);  // deeds_hits.cpp

    static double lift_of(const Shot& shot);

    struct Fallen {  // a stone that somebody has thrown
        beyond::Vector at, goes;
        double turned = 0, size = 0, lies = 0;
    };
    Blown blown_;
    Fires fires_;
    struct Told {                    // since the last picture
        Event event;
        double waits = 0;            // seconds until one sees it
        bool has_gap = false;        // A piece is missing on whoever was hit,
        beyond::Vector gap;          // and it was there.
    };
    struct Mark {                    // where she has swept bare ground
        double x = 0, y = 0, dir = 0, lies = 0;
    };
    std::vector<Told> events_;
    std::vector<Mark> marks_;
    struct Ripple { double x, y; int crest; };
    std::vector<Ripple> drinks_;
    std::vector<Ring> rings_;        // and those that are new
    std::vector<Fallen> stones_;
    struct Sod {                     // what a blow has torn out of somebody who is made of the land
        beyond::Vector at, goes, axis;
        double size = 0, look = 0, turned = 0, spins = 0, lies = 0;
        bool is_bare = false;        // Nothing grows on it, and it soon is dust again.
    };
    std::vector<Sod> sods_;
    const SmallOne* small_ = nullptr;
    const SmallOne* row_ = nullptr;
    int earth_ = 0;                  // pieces that are still on it
    std::vector<Shot> last_shots_;
    double stroke_ = -1, stroke_dir_ = 0;  // seconds since a sweep has begun, below 0 there is none
    struct Rest {                    // where Taper sits, or the jar stands: the grass there lies flat, and gets up after that
        Point at;
        double much = 0;
    } seat_, jar_;
    Growing growing_;
    beyond::LooseBodies bodies_;
};

}  // namespace reclaim
