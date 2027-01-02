#include "game/sound/sleep.h"

#include "game/sound/tools.h"

namespace reclaim {

// Air is drawn through something loose, and that closes and opens again: with a man 40 times in a second, with somebody as large as a hill so slowly that one hears
// each beat. Behind it lies a hollow of peat, and each beat makes it sound. At the end it catches. Then the breath goes out through the straw, soft, and a lip flaps in it.
Wave snore(int k) {
    constexpr int kSlow = 11025;  // It has next to nothing above 3000 Hz.
    Rolls rolls(static_cast<uint32_t>(1200 + k));
    Wave to = shot(kSnoreLasts, kSlow), drawn = to, given = to, straw = to;
    const auto time = [](size_t i) { return static_cast<double>(i) / kSlow; };
    const double begins = rolls.between(0.22, 0.35), ends = rolls.between(2.26, 2.42), top = rolls.between(17.5, 20.5), own = rolls.between(0.95, 1.06);
    const auto draws = [&](double t) { return soft(begins, begins + 1.1, t) * (1 - soft(ends - 0.10, ends + 0.05, t)); };
    const auto gives = [&](double t) { return soft(ends + 0.30, ends + 0.75, t) * std::pow(1 - soft(ends + 0.6, kSnoreLasts - 0.1, t), 1.5) * (0.72 + 0.28 * std::cos(kTurn * 5 * (t - ends))); };  // Its lip flaps.

    struct Hollow { double hertz, dies, much; };
    const Hollow hollows[] = {{74 * own, 0.030, 0.75}, {148 * own, 0.024, 1.00}, {291 * own, 0.017, 0.90}, {515 * own, 0.012, 0.52}, {930 * own, 0.006, 0.09}};
    const auto beat = [&](double at, double much) {
        double turns[5];
        for (double& turn : turns) turn = rolls.between(-0.4, 0.4);
        for (size_t i = static_cast<size_t>(at * kSlow); i < to.size() && time(i) < at + 0.16; i++) {
            const double since = time(i) - at;
            double sum = 0;
            for (int n = 0; n < 5; n++) sum += hollows[n].much * std::sin(kTurn * hollows[n].hertz * since + turns[n]) * std::exp(-since / hollows[n].dies);
            to[i] += static_cast<float>(much * sum * std::min(1.0, since / 0.0018));
        }
    };
    // It takes a moment until it beats evenly, and now and then one beat is missing.
    for (double at = begins + 0.10; at < ends;) {
        const double part = std::clamp((at - begins) / (ends - begins), 0.0, 1.0), much = draws(at) * (0.55 + 0.45 * part);
        if (rolls.part() > 0.16 * (1 - part)) beat(at, much * rolls.between(0.72, 1.10));
        at += rolls.between(0.93, 1.07) / (12.5 + (top - 12.5) * soft(0, 0.6, part) - 3.5 * soft(0.85, 1, part));
    }
    for (int n = 0; n < 3; n++) beat(ends + 0.055 + n * 0.031, 1.05 - 0.28 * n);  // the catch
    set_loudness(to, 0.10);

    hiss(drawn, rolls), hiss(given, rolls), hiss(straw, rolls);
    shape(drawn, [](double f) { return (bell(f, 310, 0.7) + 0.18 * bell(f, 900, 0.8)) * above(f, 120); });
    shape(given, [](double f) { return (bell(f, 210, 0.7) + 0.45 * bell(f, 520, 0.7) + 0.05 * bell(f, 1300, 0.8)) * above(f, 90); });
    shape(straw, [](double f) { return bell(f, 2300, 0.6); });
    set_loudness(drawn, 0.045), set_loudness(given, 0.080), set_loudness(straw, 0.016);
    double moves = 0;
    for (size_t i = 0; i < to.size(); i++) {
        const double t = time(i);
        moves = std::max(moves * 0.996, rolls.part() > 0.9985 ? rolls.part() : 0.0);  // Its back rises and sinks, and single stalks slide.
        const double stirs = (soft(begins, begins + 0.6, t) * (1 - soft(ends - 0.4, ends, t)) + 0.8 * gives(t)) * moves;
        to[i] += static_cast<float>(static_cast<double>(drawn[i]) * draws(t) + static_cast<double>(given[i]) * gives(t) + static_cast<double>(straw[i]) * stirs);
        to[i] *= static_cast<float>(1 - soft(kSnoreLasts - 0.15, kSnoreLasts, t));
    }
    return to;
}

}  // namespace reclaim
