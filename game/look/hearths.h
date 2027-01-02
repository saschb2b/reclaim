// Where somebody has a fire: what burns there, what of the land around lies in its light, and where its smoke goes. That goes with the wind of the rules, straight up
// when it sleeps, so whoever looks at a chimney knows where the wind comes from.
#pragma once

#include "game/rules/rules.h"
#include "view/own_effects.h"

namespace reclaim {

class Hearths {
public:
    void show(const Rules& state, beyond::Effects& effects);  // between Effects::begin and end
    static bool burns(const Thing& fire, const Rules& state);
    // From 1 in the evening to a little when everybody sleeps: somebody lights it at dusk, and nobody feeds it at midnight.
    static double high(const Rules& state);
    static bool is_lived_in(const Rules& state) { return !state.autumn; }

private:
    using Fx = beyond::OwnEffects;
    bool morning_ = false;
    void morning_smoke(const Rules& state, const Thing& fire, Fx& fx);
    void show_fire(const Rules& state, const Thing& fire, int own, Fx& fx);
    static void show_inside(const Rules& state, Fx& fx);
    void show_house(const Rules& state, const Thing& house, int own, Fx& fx);
    void show_smoke(const Rules& state, const beyond::Particle& from, int own, float much, Fx& fx);
    void show_falling_leaves(const Rules& state, Fx& fx);
};

}  // namespace reclaim
