#include "game/sound/crust.h"

#include "game/sound/tools.h"

namespace reclaim {

namespace {
// A crack in something dry and brittle is over at once. What one hears is the piece beside it, which rings for a few thousandths of a second, the larger the lower.
void snaps(Wave& to, Rolls& rolls, double at, double large, double much) {
    const double hertz = 4200 * std::pow(0.16, large) * rolls.between(0.85, 1.15), dies = 0.0005 + 0.0030 * large, turn = rolls.between(0, kTurn);
    size_t place = static_cast<size_t>(at * kRate);
    for (int n = 0; n < static_cast<int>(dies * 7 * kRate) && place < to.size(); n++, place++) {
        const double t = static_cast<double>(n) / kRate, dying = std::exp(-t / dies) * std::min(1.0, (n + 1) / 8.0);
        to[place] += static_cast<float>(much * dying * (0.7 * std::sin(kTurn * hertz * t + turn) + 0.6 * static_cast<double>(rolls.white())));
    }
}

// Many small ones and few large ones: the energy of clicks follows a power law with the exponent 1.
double size_of(Rolls& rolls) { return std::pow(10, -1.5 * rolls.part()); }

// A clod comes down on dry ground. It is soft, so it gives one dull blow, and a few crumbs jump off it.
void lands(Wave& low, Wave& high, Rolls& rolls, double at, double large, double much) {
    const double hertz = 420 - 200 * large, dies = 0.008 + 0.010 * large;
    for (size_t i = static_cast<size_t>(at * kRate); i < low.size(); i++) {
        const double t = at_time(i) - at;
        if (t > dies * 8) break;
        const double dying = std::exp(-t / dies) * std::min(1.0, t / 0.0015);
        low[i] += static_cast<float>(much * dying * (std::sin(kTurn * hertz * (1 - 0.15 * t / dies / 8) * t) + 0.8 * static_cast<double>(rolls.white())));
    }
    const int many = 5 + static_cast<int>(13 * large);
    for (int i = 0; i < many; i++) snaps(high, rolls, at + 0.002 + 0.075 * std::pow(rolls.part(), 1.8), 0.45 * rolls.part(), much * (0.2 + 0.5 * size_of(rolls)));
}

Wave together(Wave low, const Wave& high, double from, double end) {
    for (size_t i = 0; i < low.size(); i++) low[i] = (low[i] + high[i]) * static_cast<float>(1 - soft(from, end, at_time(i)));
    return low;
}
}  // namespace

// First one alone, then sooner and sooner. Each crack runs on a little: a large one pulls a few small ones after it.
Wave crust_cracks() {
    Rolls rolls(1500);
    Wave to = shot(0.80);
    double at = 0.006;
    for (int i = 0; at < kCracksFor; i++) {
        const double much = i ? size_of(rolls) * (0.35 + 0.65 * at / kCracksFor) : 0.7, large = 0.15 + 0.6 * much;
        snaps(to, rolls, at, large, much);
        for (int n = 0; n < static_cast<int>(5 * much); n++) snaps(to, rolls, at + rolls.between(0.002, 0.022), 0.3 * rolls.part(), 0.35 * much);
        at += (0.13 * (1 - at / kCracksFor) + 0.016) * rolls.between(0.5, 1.5);
    }
    shape(to, [](double f) { return above(f, 380) * below(f, 7500); });
    set_loudness(to, 0.022);
    return together(to, Wave(to.size(), 0.0f), 0.70, 0.78);
}

Wave crust_falls(int k) {
    Rolls rolls(static_cast<uint32_t>(1510 + k));
    Wave low = shot(0.74), high(low.size(), 0.0f);
    for (int i = 0; i < 7; i++) snaps(high, rolls, 0.003 + 0.030 * rolls.part() * (i > 0), i ? 0.5 * rolls.part() : 0.85, i ? 0.35 : 1.0);
    lands(low, high, rolls, kLargeLands, rolls.between(0.8, 1), 1);
    lands(low, high, rolls, kSmallLands, rolls.between(0.1, 0.3), 0.45);
    lands(low, high, rolls, kLargeLands + 0.10, 0.6, 0.18);  // It hops once.
    shape(low, [](double f) { return (bell(f, 260, 0.9) + 0.35 * bell(f, 900, 1.0)) * above(f, 90); });
    shape(high, [](double f) { return above(f, 400) * below(f, 7000); });
    set_loudness(low, 0.040), set_loudness(high, 0.026);
    return together(low, high, 0.62, 0.72);
}

// Three times to and fro in the second. What is loose flies off at each turn, and the last of it only trickles.
Wave crust_shakes() {
    Rolls rolls(1520);
    Wave to = shot(1.05);
    for (int i = 0; i < 260; i++) {
        const double at = 0.01 + 0.95 * std::pow(rolls.part(), 1.3), turns = std::pow(std::sin(kTurn / 2 * 7 * at), 2);
        snaps(to, rolls, at, 0.35 * rolls.part(), size_of(rolls) * (0.15 + 0.85 * turns) * (1 - 0.8 * soft(0.45, 0.95, at)));
    }
    shape(to, [](double f) { return (bell(f, 2600, 1.2) + 0.4 * bell(f, 900, 0.9)) * above(f, 400); });
    set_loudness(to, 0.022);
    return together(to, Wave(to.size(), 0.0f), 0.90, 1.03);
}

}  // namespace reclaim
