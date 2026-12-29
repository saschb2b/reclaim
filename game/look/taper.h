// Taper, who is the hero here. She comes as she is from the project that this engine was made for (view/hero_figure.h): her body, her movements, her habits when
// nobody touches anything. This only says which of them goes with what the rules have her do.
#pragma once

#include "game/rules/rules.h"
#include "view/things.h"

namespace reclaim {

class Taper {
public:
    static constexpr const char* kName = "taper";
    void begin() { act_ = beyond::HeroMoment::kNone, slides_ = {}, was_ = {-1, -1}; }
    void step(const Rules& state, double seconds);  // after the rules, with the events of that step
    beyond::HeroMoment moment(const Rules& state) const;
    beyond::Stand stand(const Rules& state) const;
    // She is safe for a moment after a hit: 1 while that lasts, and 0 as soon as somebody can hurt her again.
    static double is_safe(const Rules& state) { return state.dead > 0 ? 0 : smooth(0, 0.22, state.hero.immune); }
    double lift() const { return lift_; }           // so high the wind has her

private:
    double is_thrown() const;
    Point place(const Rules& state) const;
    void begin(beyond::HeroMoment::Act act, double lasts) { act_ = act, t_ = 0, lasts_ = lasts; }
    beyond::HeroMoment::Act act_ = beyond::HeroMoment::kNone;  // what she does once, and since when
    double t_ = 0, lasts_ = 0, lift_ = 0;
    double strides_ = 0;  // so much further her walk is than the ground she has covered: a roll ends in the middle of a step
    Point slides_, was_{-1, -1};  // so far from where the rules have her already she is still drawn, and where they had her a step ago
    bool is_driven_ = false;
    bool springs_ = false;   // The blade has met stone and comes back,
    double thrown_ = 0;      // since so long,
    Point hard_;             // and this is the way to the stone.
    double bitten_ = 0;           // the way to whoever has hurt her
};

}  // namespace reclaim
