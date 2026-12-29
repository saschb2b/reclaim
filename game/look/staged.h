// What Moments has put into the yard for pictures and films, so that the owner can choose by eye. Nothing of this is in the game, and this file never goes there.
#pragma once

#include <string>

#include "game/look/things.h"
#include "game/rules/rules.h"
#include "view/living.h"
#include "view/loose_bodies.h"

namespace reclaim {

struct Staged {
    static bool is_swept(double& x, double& y, double own);  // whether a leaf there is gone. It may lie at the edge of the lane instead
    static inline bool prints = false;  // Two went to the bench, and one came back
    static inline bool jar = false;     // with what is left of her, in her wrap
    static inline bool bees = false;    // whose hives have two doors, too
    static inline bool hat = false;     // that the wind takes when it turns
    static inline bool rest = false;    // the same hat on the bench beside the jar, in the autumn
    static inline double hives_x = 204, hives_y = 214;
    static void choose(const std::string& names);
    static void begin(Rules& rules);                        // puts into the land what stands there
    static void step(const Rules& state, double seconds);   // after every step of the rules
    static void show(const Rules& state, beyond::LooseBodies& to);
    static void follow(const beyond::Living& her, double x, double y);  // The hat is on her head as long as it is there.

    // What Taper does for it, in place of what the rules have her do
    enum Does : uint8_t { kNothing, kKneels, kLifts };
    static inline Does does = kNothing;
};

// The jar, on the bench at her end
void add_jar(double x, double y, double z, beyond::Modeller& to);
// Three hives of straw below a small roof, each with a hole on both sides
void add_hives(const Look& look, beyond::Modeller& to);
void add_low_roof(const Look& look, double half, double back, double front, double eaves, double rises, beyond::Modeller& to);  // of the same reed as hers (things.cpp)

}  // namespace reclaim
