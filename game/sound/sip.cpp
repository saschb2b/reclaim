#include "game/sound/sip.h"

#include "game/sound/tools.h"

namespace reclaim {

namespace {
// Something slow that goes up and down, as a ring of the same length, with 1 as its usual way from the middle.
Wave slow_as(const Wave& like, Rolls& rolls, double hertz, double octaves) {
    Wave to(like.size(), 0.0f);
    to.rate = like.rate;
    hiss(to, rolls);
    shape(to, [&](double f) { return bell(f, hertz, octaves); });
    set_loudness(to, 1);
    return to;
}
template <typename Power>
Wave noise_as(const Wave& like, Rolls& rolls, Power&& power) {
    Wave to(like.size(), 0.0f);
    to.rate = like.rate;
    hiss(to, rolls);
    shape(to, power);
    set_loudness(to, 1);
    return to;
}
void tick(Wave& to, Rolls& rolls, double at, double hertz, double dies, double much) {
    const double turn = rolls.between(0, kTurn);
    size_t place = static_cast<size_t>(at * kRate);
    for (int n = 0; n < static_cast<int>(dies * 7 * kRate) && place < to.size(); n++, place++) {
        const double t = static_cast<double>(n) / kRate;
        to[place] += static_cast<float>(much * std::min(1.0, (n + 1) / 10.0) * std::exp(-t / dies) * (std::sin(kTurn * hertz * t + turn) + 0.5 * static_cast<double>(rolls.white())));
    }
}
// A bubble that closes rings once, and a little higher while it comes up.
void bubble(Wave& to, double at, double hertz, double much, double climbs = 0.05) {
    const double dies = 13 / (kTurn / 2 * hertz);
    for (size_t i = static_cast<size_t>(at * kRate); i < to.size(); i++) {
        const double since = at_time(i) - at;
        if (since > dies * 7) break;
        to[i] += static_cast<float>(much * std::sin(kTurn * hertz * since * (1 + climbs * since / dies)) * std::min(1.0, since / 0.0006) * std::exp(-since / dies));
    }
}
void close(Wave& to, double from, double end) { for (size_t i = 0; i < to.size(); i++) to[i] *= static_cast<float>(1 - soft(from, end, at_time(i))); }
}  // namespace

// Nothing grows there, so nothing rustles. What one hears is the ear itself, low and strong, the edges of the cracks, which sing a little when it is hardest, and the dust that flies over the ground.
Wave lake_wind(Wave to) {
    Rolls rolls(1600);
    const Wave gust = slow_as(to, rolls, 0.28, 1.0), other = slow_as(to, rolls, 0.45, 1.0), shakes = slow_as(to, rolls, 5.0, 0.9);
    const Wave ear = noise_as(to, rolls, [](double f) { return std::pow(std::max(f, 90.0) / 90, -2.1) * above(f, 75); });
    const Wave low_edge = noise_as(to, rolls, [](double f) { return bell(f, 410, 0.16); }), high_edge = noise_as(to, rolls, [](double f) { return bell(f, 690, 0.14); });
    const Wave dust = noise_as(to, rolls, [](double f) { return bell(f, 4300, 0.8) * above(f, 1500); });
    for (size_t i = 0; i < to.size(); i++) {
        const float hard = std::clamp(0.72f + 0.22f * gust[i], 0.25f, 1.25f), turns = std::clamp(0.5f + 0.35f * other[i], 0.0f, 1.3f);
        to[i] = ear[i] * hard * (1 + 0.16f * std::clamp(shakes[i], -2.0f, 2.0f)) + 0.30f * hard * hard * (low_edge[i] * turns + 0.7f * high_edge[i] * (1.3f - turns)) + 0.34f * hard * hard * hard * dust[i];
    }
    set_loudness(to, 0.1);
    return to;
}

// Felt and a hand hold off all that is high. The low part goes round every hat, and the brim beats a little.
Wave behind_hat(Wave to) {
    Rolls rolls(1610);
    const Wave gust = slow_as(to, rolls, 0.28, 1.0), beats = slow_as(to, rolls, 6.5, 0.5);
    const Wave low = noise_as(to, rolls, [](double f) { return std::pow(std::max(f, 90.0) / 90, -2.4) * above(f, 70) * below(f, 420); });
    const Wave felt = noise_as(to, rolls, [](double f) { return bell(f, 240, 0.7); });
    for (size_t i = 0; i < to.size(); i++) {
        const float hard = std::clamp(0.75f + 0.18f * gust[i], 0.3f, 1.2f), beat = std::max(0.0f, beats[i] - 0.5f);
        to[i] = low[i] * hard + 0.5f * hard * beat * felt[i];
    }
    set_loudness(to, 0.1);
    return to;
}

// It breaks off with one tick and hops, each time lower and sooner, until it lies in a crack.
Wave crumb(int k) {
    Rolls rolls(static_cast<uint32_t>(1620 + k));
    Wave to = shot(0.74), low(to.size(), 0.0f);
    const double own = rolls.between(1500, 2900);
    tick(to, rolls, 0.004, own * 1.5, 0.0009, 0.55);
    double at = 0.05, hop = rolls.between(0.085, 0.125), much = 1;
    while (at < 0.60 && hop > 0.012) {
        tick(to, rolls, at, own * rolls.between(0.85, 1.2), 0.0016, much * rolls.between(0.6, 1)), tick(low, rolls, at, 330, 0.004, much);
        at += hop, hop *= rolls.between(0.66, 0.90), much *= 0.80;
    }
    shape(to, [](double f) { return above(f, 700) * below(f, 7000); });
    shape(low, [](double f) { return bell(f, 340, 0.8); });
    set_loudness(to, 0.014), set_loudness(low, 0.004);
    for (size_t i = 0; i < to.size(); i++) to[i] += low[i];
    close(to, 0.64, 0.73);
    return to;
}

// It turns once and squeaks, and then the air in the neck jumps. The bottle is nearly empty, so its tone is low for something so small.
Wave cork() {
    Rolls rolls(1640);
    Wave to = shot(0.55), rubs(to.size(), 0.0f);
    for (double at = 0.02; at < 0.20; at += rolls.between(0.004, 0.007) * (1 + 0.8 * std::sin(at * 40))) tick(rubs, rolls, at, 1900 + 2200 * at, 0.0012, soft(0.0, 0.10, at) * rolls.between(0.5, 1));
    shape(rubs, [](double f) { return bell(f, 2100, 0.6); });
    set_loudness(rubs, 0.006);
    constexpr double kPops = 0.27;
    double turn = 0;
    for (size_t i = static_cast<size_t>(kPops * kRate); i < to.size(); i++) {
        const double since = at_time(i) - kPops;
        if (since > 0.20) break;
        turn += kTurn * (690 + 260 * (1 - std::exp(-since / 0.012))) / kRate;
        to[i] += static_cast<float>(0.42 * std::min(1.0, since / 0.0008) * std::exp(-since / 0.022) * (std::sin(turn) + 0.20 * std::sin(2.6 * turn)));
    }
    tick(to, rolls, kPops, 2700, 0.0016, 0.16);
    for (size_t i = 0; i < to.size(); i++) to[i] += rubs[i];
    close(to, 0.45, 0.53);
    return to;
}

// Water on dry earth has no air under it, so at first it does not sing, it only patters. When the dent is wet, bubbles close in it, few and small, because the thread is thin. Beside it the earth drinks: the air goes out of it in a faint fizz.
Wave sip_runs() {
    Rolls rolls(1650);
    Wave to = shot(2.9), patters(to.size(), 0.0f), fizz(to.size(), 0.0f);
    const auto wet = [](double t) { return soft(0.25, 1.0, t); };
    const auto runs = [](double t) { return soft(0.02, 0.12, t) * (1 - 0.75 * soft(kSipRuns - 0.7, kSipRuns, t)); };
    for (double at = 0.02; at < kSipRuns; at += -std::log(std::max(rolls.part(), 1e-4)) / 95) tick(patters, rolls, at, rolls.between(420, 1000), 0.0035, runs(at) * (1 - 0.8 * wet(at)) * rolls.between(0.3, 1));
    for (double at = 0.25; at < kSipRuns; at += -std::log(std::max(rolls.part(), 1e-4)) / (46 * runs(at) + 4)) {
        const double hertz = std::clamp(3000 * std::pow(std::max(rolls.part(), 0.01), 0.28) * (1 - 0.18 * soft(0.5, kSipRuns, at)), 1250.0, 3000.0);
        bubble(to, at, hertz, wet(at) * runs(at) * std::pow(rolls.between(0.3, 1), 2) * 1800 / hertz);
    }
    for (int i = 0; i < 900; i++) { const double at = 0.15 + 2.6 * rolls.part(); tick(fizz, rolls, at, rolls.between(4500, 8000), 0.0004, wet(at) * (1 - soft(2.3, 2.75, at)) * rolls.part()); }
    shape(patters, [](double f) { return bell(f, 650, 0.9) * above(f, 200); });
    set_loudness(patters, 0.012), set_loudness(to, 0.030), set_loudness(fizz, 0.0022);
    for (size_t i = 0; i < to.size(); i++) to[i] += patters[i] + fizz[i];
    close(to, 2.76, 2.88);
    return to;
}

// The first one still falls into water and sings. The second one finds less of it. The third one is only a small dull knock.
Wave sip_drop(int k) {
    Rolls rolls(static_cast<uint32_t>(1660 + k));
    Wave to = shot(0.37), knock(to.size(), 0.0f);
    tick(knock, rolls, 0.003, 560 - 60 * k, 0.005, 1);
    shape(knock, [](double f) { return bell(f, 560, 0.9); });
    set_loudness(knock, k == 2 ? 0.0195 : 0.012);
    if (k == 0) bubble(to, 0.018, 1480, 0.36, 0.10), bubble(to, 0.050, 2350, 0.07);
    if (k == 1) bubble(to, 0.020, 1790, 0.20, 0.10);
    for (size_t i = 0; i < to.size(); i++) to[i] += knock[i];
    close(to, 0.28, 0.35);
    return to;
}

// A very small chest. It draws the air in with three little catches, because it has not done that for long, holds it, and lets it go.
Wave first_breath() {
    Rolls rolls(1670);
    Wave in = shot(1.45), out(in.size(), 0.0f);
    hiss(in, rolls), hiss(out, rolls);
    shape(in, [](double f) { return (bell(f, 2100, 0.45) + 0.7 * bell(f, 4700, 0.5) + 0.10 * bell(f, 1100, 0.6)) * above(f, 500); });
    shape(out, [](double f) { return (bell(f, 1350, 0.55) + 0.45 * bell(f, 3300, 0.5)) * above(f, 400); });
    set_loudness(in, 1), set_loudness(out, 1);
    for (size_t i = 0; i < in.size(); i++) {
        const double t = at_time(i), catches = 1 - 0.55 * std::pow(std::sin(kTurn / 2 * std::clamp((t - 0.04) / 0.13, 0.0, 3.0)), 8);
        const double draws = soft(0.02, 0.30, t) * (1 - soft(0.36, 0.44, t)) * (t < 0.43 ? catches : 1), gives = soft(0.60, 0.70, t) * std::exp(-std::max(0.0, t - 0.70) / 0.20);
        in[i] = static_cast<float>(0.034 * draws * static_cast<double>(in[i]) + 0.036 * gives * static_cast<double>(out[i]));
    }
    close(in, 1.28, 1.43);
    return in;
}

}  // namespace reclaim
