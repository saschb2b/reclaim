// Her house from inside, as Indoors has it: walls of clay as thick as an arm is long, posts that the lake has left, a hearth, beds in the wall, a table for two. It is there as soon as the
// roof gives way (add_house).
#pragma once

#include "game/look/things.h"
#include "game/rules/indoors.h"
#include "game/rules/rules.h"
#include "view/lighting.h"
#include "view/modeller.h"

namespace reclaim {

// What stands in one line there. `foot`: which one, from the front of the house (Thing::look). All places are pixels from the middle of the house and from its front.
void add_inside(double foot, const Look& look, beyond::Modeller& to);
constexpr Point kHearth = Indoors::at(-16, -69);  // where its fire burns
void add_sill(beyond::Modeller& to);  // what is left of its front, so that one looks in

// Its floor, for the picture of the ground: whether a place of the land lies on it, and which colour it has there
struct Floor {
    static bool has(double x, double y);
    struct Tone {
        double red, green, blue;
    };
    static Tone at(double x, double y);
};

// The light in there
struct Hours {
    static beyond::Mood mood(const Rules& state, const beyond::Mood& outside);
    static beyond::Lighting::Inside window(const Rules& state, const beyond::Hour& hour);
};

}  // namespace reclaim
