// Which one of the pack snores, and how far its breath is. The view counts it (LandView::snorer), and the sound listens to that one, so that one hears the breath that one sees.
#pragma once

#include "game/rules/rules.h"

namespace reclaim {

struct Snorer {
    static constexpr double kLasts = 6.4, kOver = 0.80;  // seconds for one breath, and the part after which nothing comes any more
    static constexpr double kNear = 130, kClearly = 40;

    int number = -1;      // Beast::k, or -1 when nobody sleeps
    double part = kOver;  // of this breath, from 0 to 1. It draws in until 0.36, holds it until 0.42, and lets it go until 0.78
    bool begins = false;  // a breath, in this step

    void step(const Rules& state, double seconds) {
        // From far away it is the nearest one. The first one that she comes near stays the one, as long as it sleeps.
        const Beast *nearest = nullptr, *own = nullptr;
        const auto far = [&](const Beast& one) { return length(one.x - state.hero.x, one.y - state.hero.y); };
        for (const Beast& wolf : state.wolves) {
            if (wolf.state != Beast::kSleep || wolf.under || wolf.rising > 0) continue;
            if (wolf.k == number) own = &wolf;
            if (!nearest || far(wolf) < far(*nearest)) nearest = &wolf;
        }
        begins = false;
        if (!own) number = -1, has_met_ = false, part = kOver;
        if (!nearest) return;
        if (!has_met_ && nearest != own && (!own || far(*nearest) < kNear || far(*nearest) < far(*own) - kClearly)) own = nearest, number = own->k, part = kOver;
        has_met_ = has_met_ || far(*own) < kNear;
        // When something disturbs it, it ends this breath, and the next one does not come. Then it listens.
        if (own->suspects > 0.25 && part >= kOver) {
            part = kOver;
            return;
        }
        part += seconds / (kLasts * (1 + 0.08 * std::sin(2.4 * breaths_)));  // No two are alike.
        if (part >= 1) part -= 1, breaths_++, begins = true;
    }

private:
    bool has_met_ = false;
    int breaths_ = 0;
};

}  // namespace reclaim
