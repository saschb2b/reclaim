#include "game/sound/passing.h"

#include <initializer_list>

#include "game/sound/tools.h"

namespace reclaim {

namespace {
struct Ring { double hertz, dies, much; };

void strike(Wave& to, double at, double much, std::initializer_list<Ring> rings, double tune, double hard) {
    for (size_t i = static_cast<size_t>(at * kRate); i < to.size(); i++) {
        const double since = at_time(i) - at;
        if (since > 1) break;
        double sum = 0;
        for (const Ring& ring : rings) sum += ring.much * std::sin(kTurn * ring.hertz * tune * since) * std::exp(-since / ring.dies);
        to[i] += static_cast<float>(much * sum * std::min(1.0, since / hard));
    }
}

void grind(Wave& to, Rolls& rolls, double at, double much, double dies) {
    size_t place = static_cast<size_t>(at * kRate);
    for (int n = 0; n < static_cast<int>(dies * 6 * kRate) && place < to.size(); n++, place++) to[place] += rolls.white() * static_cast<float>(much * std::min(1.0, (n + 1) / 10.0) * std::exp(-n / (dies * kRate)));
}

void lay_under(Wave& to, const Wave& what, double from, double end) { for (size_t i = 0; i < to.size(); i++) to[i] = static_cast<float>(static_cast<double>(to[i] + what[i]) * (1 - soft(from, end, at_time(i)))); }
}  // namespace

// It sets itself down and pushes on over dry ground: a thud that does not ring, and a grind that is over soon, so that the next one has room.
Wave hill_step(int k, bool hurries) {
    Rolls rolls(static_cast<uint32_t>((hurries ? 1520 : 1500) + k));
    const double tail = hurries ? 0.12 : 0.22, own = rolls.between(0.92, 1.08) * (hurries ? 1.15 : 1);
    Wave to = shot(0.7), ground(to.size(), 0.0f);
    strike(to, 0.01, 0.30, {{68, 0.045, 0.8}, {118, 0.040, 0.9}, {205, 0.028, 0.7}, {340, 0.018, 0.35}}, own, 0.006);
    for (int i = 0; i < 260; i++) {
        const double at = 0.02 + tail * std::pow(rolls.part(), 1.3);
        grind(ground, rolls, at, std::pow(std::max(rolls.part(), 0.01), -0.4) * (1 - at / (tail + 0.1)), rolls.between(0.0015, 0.006));
    }
    shape(ground, [](double f) { return (bell(f, 420, 0.9) + 0.12 * bell(f, 1500, 1)) * above(f, 140); });
    set_loudness(ground, 0.05);
    lay_under(to, ground, tail + 0.15, tail + 0.30);
    return to;
}

// Boards with nothing below them. They bend when its front feet step on them, and strike once more, lighter and a little higher, when the hind feet leave them. The loose one jumps against the next.
Wave hill_boards(int k, bool leaves) {
    Rolls rolls(static_cast<uint32_t>((leaves ? 1550 : 1540) + k));
    Wave to = shot(0.7), scrapes(to.size(), 0.0f);
    const double much = leaves ? 0.20 : 0.36, tune = rolls.between(0.97, 1.03) * (leaves ? 1.09 : 1);
    strike(to, 0.004, much, {{98, 0.075, 0.55}, {176, 0.070, 0.90}, {262, 0.052, 0.75}, {418, 0.046, 0.75}, {655, 0.034, 0.62}, {1130, 0.018, 0.34}, {1730, 0.010, 0.16}}, tune, 0.002);
    strike(to, 0.025, 0.4 * much, {{310, 0.020, 0.6}, {780, 0.012, 0.5}, {1420, 0.007, 0.3}}, tune, 0.001);
    for (int i = 0; i < 40; i++) grind(scrapes, rolls, rolls.between(0.05, 0.45), rolls.part(), rolls.between(0.001, 0.005));
    shape(scrapes, [](double f) { return bell(f, 700, 1); });
    set_loudness(scrapes, 0.006);
    lay_under(to, scrapes, 0.50, 0.66);
    return to;
}

// She weighs little: the boards hardly bend, so it is higher and over soon, and there is the sole on the wood before it.
Wave plank_step(int k, bool runs) {
    Rolls rolls(static_cast<uint32_t>((runs ? 1570 : 1560) + k));
    Wave to = shot(0.35), scrapes(to.size(), 0.0f);
    const double tune = rolls.between(0.94, 1.07) * (runs ? 1.05 : 1);
    strike(to, 0.006, 0.31, {{204, 0.050, 0.35}, {372, 0.060, 0.45}, {556, 0.055, 0.80}, {842, 0.052, 1.25}, {1310, 0.036, 1.10}, {2260, 0.009, 0.20}}, tune, 0.0015);
    strike(to, runs ? 0.020 : 0.034, 0.14, {{620, 0.030, 0.6}, {1560, 0.014, 0.5}}, tune, 0.001);
    for (int i = 0; i < 14; i++) grind(scrapes, rolls, rolls.between(0.002, runs ? 0.05 : 0.10), rolls.part(), rolls.between(0.001, 0.004));
    shape(scrapes, [](double f) { return bell(f, 1400, 1); });
    set_loudness(scrapes, 0.010);
    lay_under(to, scrapes, 0.24, 0.33);
    return to;
}

}  // namespace reclaim
