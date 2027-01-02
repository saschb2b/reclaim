// After the pieces have landed the rim stays on the ground. Only the turf above it moves.
#pragma once

#include "game/rules/state.h"
#include "view/living.h"

namespace reclaim {

inline void breathe(const Beast& beast, beyond::HeroPose& heap) {
    const double lift = beast.breath();
    if (lift == 0) return;
    for (auto& bone : heap.bones) {
        float& up = bone.at[1];
        up += static_cast<float>(1.35 * lift * smooth(0, 5, up));
    }
}

inline const char* standing(const Beast& beast, const Bowl& bowl) {
    if (!bowl.holds(beast) || beast.k != kDigger) return "stands";
    return !bowl.laps && std::fmod(beast.t, 2.8) < 0.7 ? "listens" : "drinks";
}

}  // namespace reclaim
