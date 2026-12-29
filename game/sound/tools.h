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

}  // namespace reclaim
