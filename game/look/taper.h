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

private:
    void begin(beyond::HeroMoment::Act act, double lasts) { act_ = act, t_ = 0, lasts_ = lasts; }
    beyond::HeroMoment::Act act_ = beyond::HeroMoment::kNone;  // what she does once, and since when
    double t_ = 0, lasts_ = 0, lift_ = 0;
    double strides_ = 0;  // so much further her walk is than the ground she has covered: a roll ends in the middle of a step
};

}  // namespace reclaim
