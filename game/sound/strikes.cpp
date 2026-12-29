#include "game/sound/strikes.h"

#include "game/sound/tools.h"

namespace reclaim {

namespace {
struct Knock { double hertz, dies, much; };
}

// A staff with a blade goes through the air. Each piece of it sings at 0.2 times its speed through its thickness (Strouhal), the tip the highest and by far the loudest.
// The loudness goes with the third power of the speed. It is short, and lowest at both ends.
Wave miss(int k) {
    Rolls rolls(static_cast<uint32_t>(800 + k));
    Wave to = shot(0.36);
    const double top = rolls.between(15.5, 18.5), peak = rolls.between(0.062, 0.074);
    struct Piece { double part, thick, much; };
    constexpr Piece pieces[] = {{0.62, 0.024, 0.45}, {0.76, 0.024, 0.45}, {0.86, 0.013, 0.9}, {0.94, 0.009, 1}, {1.00, 0.006, 0.8}};
    for (const Piece& piece : pieces) {
        double turn = rolls.between(0, kTurn), drift = 0, swell = 0;
        for (size_t i = 0; i < to.size(); i++) {
            const double t = at_time(i), speed = top * piece.part * std::exp(-std::pow((t - peak) / (t < peak ? 0.030 : 0.060), 2));
            if (speed < 0.5) continue;
            drift = drift * 0.9975 + rolls.white() * 0.034, swell = swell * 0.997 + rolls.white() * 0.055;  // Whirls never come evenly.
            turn += kTurn * (0.2 * speed / piece.thick) * (1 + drift) / kRate;
            to[i] += static_cast<float>(piece.much * std::pow(speed / 17, 3) * (0.35 + std::fabs(swell)) * std::sin(turn));
        }
    }
    Wave air(to.size(), 0.0f);
    hiss(air, rolls);
    shape(air, [](double f) { return bell(f, 900, 1.6) * above(f, 200); });
    set_loudness(air, 0.14);
    set_loudness(to, 0.075);
    for (size_t i = 0; i < to.size(); i++) {
        const double t = at_time(i), speed = std::exp(-std::pow((t - peak) / (t < peak ? 0.030 : 0.060), 2));
        to[i] = static_cast<float>((static_cast<double>(to[i]) + static_cast<double>(air[i]) * std::pow(speed, 3)) * soft(0, 0.02, t) * (1 - soft(0.28, 0.34, t)));
    }
    return to;
}

// What gives way under a blade: the ground sags, low and dry, the edge goes in with a short chop, roots snap one after the other, and crumbs fall.
Wave peat(int k, bool ends) {
    const double heavy = ends ? 1.5 : 1;
    Rolls rolls(static_cast<uint32_t>((ends ? 900 : 840) + k));
    Wave to = shot(ends ? 1.4 : 0.36), chop(to.size(), 0.0f), roots(to.size(), 0.0f);
    const auto tick = [&](Wave& in, double at, double much, double dies) {
        size_t place = static_cast<size_t>(at * kRate);
        for (int n = 0; n < static_cast<int>(dies * 6 * kRate) && place < in.size(); n++, place++) in[place] += rolls.white() * static_cast<float>(much * std::min(1.0, (n + 1) / 12.0) * std::exp(-n / (dies * kRate)));
    };
    for (int i = 0; i < 50; i++) tick(chop, 0.001 + 0.030 * std::pow(rolls.part(), 1.5), std::pow(std::max(rolls.part(), 0.02), -0.4), rolls.between(0.002, 0.007));
    shape(chop, [](double f) { return (bell(f, 420, 1.1) + 0.12 * bell(f, 2200, 1.1)) * above(f, 120); });
    set_loudness(chop, ends ? 0.017 : 0.040);
    // A root holds until it snaps. The thick ones hold longer and are louder.
    const int many = ends ? 26 : 11 + static_cast<int>(rolls.part() * 5);
    for (int i = 0; i < many; i++) {
        const double at = 0.012 + (ends ? 0.30 : 0.11) * std::pow(rolls.part(), 1.4), thick = rolls.part();
        tick(roots, at, 0.35 + thick * thick * 2.2, 0.0006 + 0.0022 * thick);
        if (thick > 0.6) for (int n = 1; n < 5; n++) tick(roots, at + n * rolls.between(0.0015, 0.004), 0.5 * thick / n, 0.0006);  // its threads, one by one
    }
    // Crumbs. When it was the last hit the whole body comes down as clods.
    const int crumbs = ends ? 220 : 40;
    for (int i = 0; i < crumbs; i++) {
        const double at = ends ? 0.10 + 0.95 * std::pow(rolls.part(), 1.5) : 0.09 + 0.19 * rolls.part(), big = std::pow(std::max(rolls.part(), 0.01), -0.4) * (ends ? 0.10 : 0.045);
        tick(roots, at, big * (1 - 0.6 * at / (ends ? 1.1 : 0.3)), rolls.between(0.0008, 0.0030));
    }
    shape(roots, [](double f) { return (bell(f, 2600, 1.3) + 0.5 * bell(f, 700, 1.0)) * above(f, 300) * below(f, 9000); });
    set_loudness(roots, ends ? 0.026 : 0.034);
    const double own = rolls.between(0.93, 1.07) / std::sqrt(heavy);
    const Knock sags[] = {{74 * own, 0.040 * heavy, 0.29}, {118 * own, 0.030 * heavy, 0.27}, {205 * own, 0.018 * heavy, 0.17}, {340 * own, 0.010, 0.11}};
    struct Clod { double at, much, hertz; };
    std::vector<Clod> clods;
    if (ends) for (int i = 0; i < 9; i++) clods.push_back({0.14 + 0.62 * std::pow(rolls.part(), 1.2), rolls.between(0.05, 0.16), rolls.between(110, 240)});
    for (size_t i = 0; i < to.size(); i++) {
        const double t = at_time(i);
        double sum = 0;
        for (const Knock& one : sags) sum += one.much * std::sin(kTurn * one.hertz * t * (1 + 0.35 * std::exp(-t / 0.012))) * std::min(1.0, t / 0.002) * std::exp(-t / one.dies);
        for (const Clod& one : clods) if (const double since = t - one.at; since > 0) sum += one.much * std::sin(kTurn * one.hertz * since) * std::min(1.0, since / 0.003) * std::exp(-since / 0.022);
        to[i] = static_cast<float>((sum + static_cast<double>(chop[i]) + static_cast<double>(roots[i])) * soft(0, 0.0008, t) * (1 - soft(ends ? 1.15 : 0.28, ends ? 1.38 : 0.35, t)));
    }
    return to;
}

// Stone does not give way. The blade rings for a moment, because her hands hold the staff, and splinters fly.
Wave clink(int k) {
    Rolls rolls(static_cast<uint32_t>(880 + k));
    Wave to = shot(0.36), grit(to.size(), 0.0f);
    for (int i = 0; i < 40; i++) {
        const double at = 0.001 + 0.10 * std::pow(rolls.part(), 3), much = std::pow(std::max(rolls.part(), 0.02), -0.4);
        size_t place = static_cast<size_t>(at * kRate);
        const double dies = rolls.between(0.0004, 0.0020);
        for (int n = 0; n < static_cast<int>(dies * 6 * kRate) && place < grit.size(); n++, place++) grit[place] += rolls.white() * static_cast<float>(much * std::min(1.0, (n + 1) / 8.0) * std::exp(-n / (dies * kRate)));
    }
    shape(grit, [](double f) { return (bell(f, 1500, 1.2) + 0.5 * bell(f, 4500, 1.0)) * above(f, 250); });
    set_loudness(grit, 0.032);
    // A free steel bar sounds at 1 : 2.76 : 5.40 : 8.93. The staff and the hands take the ring away within a tenth of a second.
    const double own = rolls.between(0.94, 1.06) * 1180;
    const Knock rings[] = {{own, 0.030, 0.12}, {own * 2.76, 0.040, 0.13}, {own * 5.40, 0.026, 0.07}, {own * 8.93, 0.012, 0.03}, {420, 0.010, 0.26}, {230, 0.014, 0.12}};
    for (size_t i = 0; i < to.size(); i++) {
        const double t = at_time(i);
        double sum = 0;
        for (const Knock& one : rings) sum += one.much * std::sin(kTurn * one.hertz * t) * std::min(1.0, t / 0.0012) * std::exp(-t / one.dies);
        to[i] = static_cast<float>((sum + static_cast<double>(grit[i])) * (1 - soft(0.26, 0.34, t)));
    }
    return to;
}

}  // namespace reclaim
