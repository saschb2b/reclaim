#include "game/sound/dry.h"

#include "game/sound/tools.h"

namespace reclaim {

namespace {
// How the foot goes down, rolls on and leaves. Dry stalks spring up again when it has gone, so one hears each step twice.
struct Foot {
    double ball, leaves;
    bool runs;
    double at(double t) const { return (runs ? strikes(t, 0.034) + 0.35 * strikes(t, 0.10) : presses(t, 0.040, ball)) + 0.40 * std::exp(-std::pow((t - leaves) / (runs ? 0.045 : 0.065), 2)); }
};
Foot foot(Rolls& rolls, bool runs) { return {rolls.between(0.12, 0.15), runs ? rolls.between(0.17, 0.21) : rolls.between(0.29, 0.35), runs}; }

// Something small breaks. Its walls ring for a moment, the thicker it is the lower.
void breaks(Wave& to, Rolls& rolls, double at, double hertz, double dies, double much) {
    const double turn = rolls.between(0, kTurn);
    size_t place = static_cast<size_t>(at * kRate);
    for (int n = 0; n < static_cast<int>(dies * 7 * kRate) && place < to.size(); n++, place++) {
        const double t = static_cast<double>(n) / kRate, dying = std::exp(-t / dies) * std::min(1.0, (n + 1) / 6.0);
        to[place] += static_cast<float>(much * dying * (0.8 * std::sin(kTurn * hertz * t + turn) + 0.5 * static_cast<double>(rolls.white())));
    }
}

void rustle(Wave& to, Rolls& rolls, const Foot& foot, int many, double longest) {
    for (int i = 0; i < many; i++) {
        const double at = rolls.between(0.004, 0.50), much = foot.at(at) * std::pow(std::max(rolls.part(), 0.006), -0.38), dies = rolls.between(0.0004, longest);
        if (much < 0.02) continue;
        size_t place = static_cast<size_t>(at * kRate);
        for (int n = 0; n < static_cast<int>(dies * 6 * kRate) && place < to.size(); n++, place++) to[place] += rolls.white() * static_cast<float>(much * std::min(1.0, (n + 1) / 10.0) * std::exp(-n / (dies * kRate)));
    }
}

Wave together(const Wave& soft_part, const Wave& hard_part) {
    Wave to = soft_part;
    for (size_t i = 0; i < to.size(); i++) to[i] = static_cast<float>(static_cast<double>(soft_part[i] + hard_part[i]) * (1 - soft(0.50, 0.62, at_time(i))));
    return to;
}
}  // namespace

// Straw is made of tubes. Under the foot they are pressed flat and split, many in a moment, each with a small hollow crack, and the others slide over each other.
// The bed of it is soft, so there is no knock.
Wave straw_step(int k, bool runs) {
    Rolls rolls(static_cast<uint32_t>((runs ? 1060 : 1000) + k));
    Wave slides = shot(0.68), splits = slides;
    const Foot her = foot(rolls, runs);
    rustle(slides, rolls, her, 700, 0.0040);
    shape(slides, [](double f) { return (bell(f, 5200, 1.2) + 0.55 * bell(f, 1500, 1.1) + 1.0 * bell(f, 380, 0.9)) * above(f, 150) * below(f, 12000); });
    set_loudness(slides, 0.050);
    for (int i = 0; i < 150; i++) {
        const double at = rolls.between(0.006, 0.48), much = her.at(at) * std::pow(std::max(rolls.part(), 0.01), -0.42), thin = rolls.part();
        if (much > 0.05) breaks(splits, rolls, at, 900 * std::pow(3.6, thin), 0.0011 + 0.0022 * (1 - thin), much);
    }
    shape(splits, [](double f) { return above(f, 350); });
    set_loudness(splits, 0.050);
    return together(slides, splits);
}

// Heather is a low bush of wood. The small dry leaves brush along the leg for as long as the foot is in them, and a few twigs snap, each clearly alone.
Wave heather_step(int k, bool runs) {
    Rolls rolls(static_cast<uint32_t>((runs ? 1160 : 1100) + k));
    Wave brushes = shot(0.68), snaps = brushes;
    const Foot her = foot(rolls, runs);
    rustle(brushes, rolls, her, 900, 0.0020);
    shape(brushes, [](double f) { return (bell(f, 7400, 1.0) + 0.45 * bell(f, 2600, 1.2) + 0.95 * bell(f, 430, 1.0)) * above(f, 150) * below(f, 13000); });
    set_loudness(brushes, 0.050);
    const int many = (runs ? 9 : 6) + static_cast<int>(rolls.part() * 4);
    for (int i = 0; i < many; i++) {
        const double thick = rolls.part(), at = (runs ? 0.020 : 0.030) + (runs ? 0.10 : 0.17) * rolls.part(), hertz = 3300 * std::pow(0.40, thick);
        breaks(snaps, rolls, at, hertz, 0.0016 + 0.0035 * thick, 0.5 + 1.1 * thick);
        for (int n = 1; n < 4; n++) breaks(snaps, rolls, at + n * rolls.between(0.002, 0.007), hertz * rolls.between(1.1, 1.8), 0.0010, 0.55 / n);  // its fibres
    }
    shape(snaps, [](double f) { return above(f, 300); });
    set_loudness(snaps, 0.042);
    return together(brushes, snaps);
}

}  // namespace reclaim
