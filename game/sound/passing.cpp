#include "game/sound/passing.h"

#include <initializer_list>
#include <tuple>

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

// Boards with nothing below them. They bend when its front comes onto them, and strike once more, lighter and a little higher, when its end leaves them. The loose one jumps against the next.
Wave hill_boards(int k, double pace) {
    constexpr double kLong = 46;  // pixels, of a hill
    Rolls rolls(static_cast<uint32_t>(1540 + k));
    Wave to = shot(1.45), scrapes(to.size(), 0.0f);
    const double own = rolls.between(0.97, 1.03), off = 0.02 + kLong / pace;
    for (const auto& [at, much, tune] : {std::tuple{0.02, 0.36, own}, std::tuple{off, 0.20, own * 1.09}}) {
        strike(to, at, much, {{98, 0.075, 0.55}, {176, 0.070, 0.90}, {262, 0.052, 0.75}, {418, 0.046, 0.75}, {655, 0.034, 0.62}, {1130, 0.018, 0.34}, {1730, 0.010, 0.16}}, tune, 0.002);
        strike(to, at + 0.021, 0.4 * much, {{310, 0.020, 0.6}, {780, 0.012, 0.5}, {1420, 0.007, 0.3}}, tune, 0.001);
    }
    for (int i = 0; i < 80; i++) grind(scrapes, rolls, rolls.between(0.05, off), rolls.part(), rolls.between(0.001, 0.005));
    shape(scrapes, [](double f) { return bell(f, 700, 1); });
    set_loudness(scrapes, 0.006);
    lay_under(to, scrapes, 1.20, 1.42);
    return to;
}

// Once out through the nose, and something in it flaps.
Wave hill_snorts(int k) {
    Rolls rolls(static_cast<uint32_t>(1560 + k));
    Wave to = shot(0.7);
    hiss(to, rolls);
    shape(to, [](double f) { return bell(f, 420, 0.6) + 0.5 * bell(f, 1300, 0.7); });
    set_loudness(to, 0.16);
    const double flaps = rolls.between(21, 26);
    for (size_t i = 0; i < to.size(); i++) {
        const double t = at_time(i);
        to[i] *= static_cast<float>(soft(0, 0.03, t) * std::exp(-t / 0.13) * (0.55 + 0.45 * std::cos(kTurn * flaps * t)) * (1 - soft(0.45, 0.55, t)));
    }
    return to;
}

}  // namespace reclaim
