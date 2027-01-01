// The breath of the one of the pack that snores, the sixth hill (kSnorer). The view counts it (LandView::snorer), and the sound listens to that one, so that one hears the breath that one sees.
#pragma once

#include "game/rules/rules.h"

namespace reclaim {

struct Snorer {
    static constexpr double kLasts = 6.4, kOver = 0.80;  // seconds for one breath, and the part after which nothing comes any more

    int number = -1;      // kSnorer, or -1 while it is awake
    double part = kOver;  // of this breath, from 0 to 1. It draws in until 0.36, holds it until 0.42, and lets it go until 0.78
    bool begins = false;  // a breath, in this step

    void step(const Rules& state, double seconds) {
        const Beast* own = nullptr;
        for (const Beast& wolf : state.wolves) if (wolf.k == kSnorer && wolf.state == Beast::kSleep && !wolf.under && wolf.rising <= 0) own = &wolf;
        begins = false, number = own ? kSnorer : -1;
        if (!own) {
            part = kOver;
            return;
        }
        // When something disturbs it, it ends this breath, and the next one does not come. Then it listens.
        if (own->suspects > 0.25 && part >= kOver) {
            part = kOver;
            return;
        }
        part += seconds / (kLasts * (1 + 0.08 * std::sin(2.4 * breaths_)));  // No two are alike.
        if (part >= 1) part -= 1, breaths_++, begins = true;
    }

private:
    int breaths_ = 0;
};

}  // namespace reclaim
