// Small tools for whoever calculates a sound.
#pragma once

#include <algorithm>
#include <cmath>

#include "game/sound/makers.h"

namespace reclaim {

constexpr double kTurn = 6.283185307179586;

inline double soft(double from, double to, double x) {
    const double part = std::clamp((x - from) / (to - from), 0.0, 1.0);
    return part * part * (3 - 2 * part);
}
inline double bell(double f, double middle, double octaves) {
    const double off = std::log2(f / middle) / octaves;
    return std::exp(-off * off);
}
inline double above(double f, double edge) { return 1 / (1 + std::pow(edge / f, 4)); }  // 12 dB less for each octave below the edge
inline double below(double f, double edge) { return 1 / (1 + std::pow(f / edge, 4)); }

inline Wave shot(double seconds, int rate = kRate) {  // room for something short: a power of two, for the filter
    size_t n = 1024;
    while (static_cast<double>(n) < seconds * rate) n *= 2;
    Wave to(n, 0.0f);
    to.rate = rate;
    return to;
}
inline double at_time(size_t i) { return static_cast<double>(i) / kRate; }

// A bubble that closes rings once, and a little higher while it comes up. A soft one rings longer.
inline void bubble(Wave& to, double at, double hertz, double much, double climbs = 0.05, double longer = 1) {
    const double dies = 13 * longer / (kTurn / 2 * hertz);
    for (size_t i = static_cast<size_t>(at * kRate); i < to.size(); i++) {
        const double since = at_time(i) - at;
        if (since > dies * 7) break;
        to[i] += static_cast<float>(much * std::sin(kTurn * hertz * since * (1 + climbs * since / dies)) * std::min(1.0, since / 0.0006) * std::exp(-since / dies));
    }
}

// How a foot presses: first the heel, then the ball, and between the two a little less.
inline double presses(double t, double heel, double ball) {
    return std::exp(-std::pow((t - heel) / 0.022, 2)) + 0.75 * std::exp(-std::pow((t - ball) / 0.040, 2));
}

// Whoever runs comes down with the whole foot in one blow and is gone again sooner. In a recording of one person on sand a run is there after 50 ms and a walk
// after 85, and it lasts 160 ms instead of 220.
inline double strikes(double t, double at) { return std::exp(-std::pow((t - at) / (t < at ? 0.012 : 0.042), 2)); }

}  // namespace reclaim
