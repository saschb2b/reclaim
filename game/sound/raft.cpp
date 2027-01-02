#include "game/sound/raft.h"

#include "game/sound/tools.h"

namespace reclaim {

// One bubble of 3 to 6 millimetres. It slips up between two leaves and bursts there, so it is soft at its beginning, sings a little lower than water that is poured, and climbs at its end.
Wave raft_bubble(int k) {
    Rolls rolls(static_cast<uint32_t>(1700 + k));
    Wave to = shot(0.30);
    const double hertz = 560 * std::pow(2, k * 1.15 / (kBubbleKinds - 1)) * rolls.between(0.97, 1.03);
    bubble(to, 0.012, hertz, 1, 0.12, 2.2);
    if (k % 3 == 1) bubble(to, 0.012 + rolls.between(0.045, 0.070), hertz * rolls.between(1.35, 1.6), 0.45, 0.10, 1.6);  // A small one comes along.
    float most = 0;
    for (const float one : to) most = std::max(most, std::fabs(one));
    for (size_t i = 0; i < to.size(); i++) to[i] *= 0.5f / most * static_cast<float>(1 - soft(0.20, 0.28, at_time(i)));
    return to;
}

// The leaves go under, water runs in from all sides, and the hollow closes with one low tone. A few small ones follow it.
Wave raft_gulp(int k) {
    Rolls rolls(static_cast<uint32_t>(1710 + k));
    Wave to = shot(1.0), runs(to.size(), 0.0f);
    hiss(runs, rolls);
    shape(runs, [](double f) { return bell(f, 520, 0.9) * above(f, 180); });
    set_loudness(runs, 1);
    double turn = 0;
    for (size_t i = 0; i < to.size(); i++) {
        const double t = at_time(i), since = t - kGulpCloses;
        to[i] = static_cast<float>(0.030 * soft(0, 0.34, t) * (1 - soft(0.38, 0.72, t)) * static_cast<double>(runs[i]));
        if (since < 0) continue;
        turn += kTurn * (215 + 20 * k + 190 * (1 - std::exp(-since / 0.10))) / kRate;  // It gets smaller, so its tone climbs.
        to[i] += static_cast<float>(0.30 * soft(0, 0.018, since) * std::exp(-since / 0.060) * std::sin(turn));
    }
    for (int n = 0; n < 3; n++) bubble(to, kGulpCloses + 0.13 + n * rolls.between(0.06, 0.09), rolls.between(700, 1150), 0.07 / (1 + n), 0.10, 2.0);
    for (size_t i = 0; i < to.size(); i++) to[i] *= static_cast<float>(1 - soft(0.80, 0.92, at_time(i)));
    return to;
}

}  // namespace reclaim
