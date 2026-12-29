// Taper, who is the hero here. She comes as she is from the project that this engine was made for (view/hero_figure.h): her body, her movements, her habits when
// nobody touches anything. This only says which of them goes with what the rules have her do.
#pragma once

#include "game/rules/rules.h"
#include "view/things.h"

namespace reclaim {

class Taper {
public:
    static constexpr const char* kName = "taper";
    void begin() { act_ = beyond::HeroMoment::kNone; }
    void step(const Rules& state, double seconds);  // after the rules, with the events of that step
    beyond::HeroMoment moment(const Rules& state) const;
    beyond::Stand stand(const Rules& state) const;
    double lift() const { return lift_; }           // so high the wind has her
    // How strongly her light burns, from 0 to 1. She is a lamplighter, so it burns when it gets dark.
    static double burns(const Rules& state) { return smooth(0.35, 0.85, state.night()); }

private:
    void begin(beyond::HeroMoment::Act act, double lasts) { act_ = act, t_ = 0, lasts_ = lasts; }
    beyond::HeroMoment::Act act_ = beyond::HeroMoment::kNone;  // what she does once, and since when
    double t_ = 0, lasts_ = 0, lift_ = 0;
};

}  // namespace reclaim
