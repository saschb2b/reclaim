#include "game/sound/makers.h"

#include "game/sound/crust.h"
#include "game/sound/dry.h"
#include "game/sound/home.h"
#include "game/sound/passing.h"
#include "game/sound/plover.h"
#include "game/sound/raft.h"
#include "game/sound/sip.h"
#include "game/sound/sleep.h"
#include "game/sound/strikes.h"
#include "game/sound/tools.h"

namespace reclaim {

namespace {

constexpr double kLoopLoud = 0.1;  // of every loop: 20 dB below the most, so that its highest peak still fits

Wave ring(Sounding which, int long_as = 1) {
    Wave to(static_cast<size_t>(kRing * long_as), 0.0f);
    to.rate = kRing * long_as / kLoopSeconds[which];
    return to;
}

// Leaves hit each other around `middle`, and below that lies a noise that falls with 1 / f (Fégeant's formula, in Bolin's thesis).
// Thousands of them make an even noise, with hardly a tick that stands out. Above 11000 Hz there is little left in real trees.
Wave leaves(uint32_t seed, Wave to, double often, double uneven, double middle, double low, double wide) {
    Rolls rolls(seed);
    hiss(to, rolls);
    set_loudness(to, 0.8);
    Wave ticks(to.size(), 0.0f);
    ticks.rate = to.rate;
    grains(ticks, rolls, often, 0.006, uneven);
    set_loudness(ticks, 1);
    for (size_t i = 0; i < to.size(); i++) to[i] += ticks[i];
    shape(to, [&](double f) { return (low / f + 0.8 * std::exp(-wide * (f - middle) * (f - middle) / (middle * middle))) * above(f, 110) * below(f, 11000); });
    set_loudness(to, kLoopLoud);
    return to;
}

// Wind round something thin sings at 0.2 times its speed through the thickness. These are twigs of 7.5, 5 and 3.7 mm in ten metres a second, and the game bends
// the pitch with the wind. The many branches in between fill it up.
Wave twigs() {
    Wave to = ring(kTwigs);
    Rolls rolls(31);
    hiss(to, rolls);
    shape(to, [](double f) { return (bell(f, 267, 0.30) + 0.35 * bell(f, 540, 0.28) + 0.10 * bell(f, 400, 1.5)) * above(f, 90); });
    set_loudness(to, kLoopLoud);
    return to;
}

// It falls by 26.7 dB from 100 to 1000 Hz. What a small speaker cannot play is not there.
Wave air() {
    Wave to = ring(kAir);
    Rolls rolls(37);
    hiss(to, rolls);
    shape(to, [](double f) { return std::pow(std::max(f, 90.0) / 90, -2.67) * above(f, 75); });
    set_loudness(to, kLoopLoud);
    return to;
}

// Flames puff two or three times a second, and never evenly.
Wave flames() {
    Wave slow = ring(kFlames), to = slow;
    Rolls rolls(41);
    hiss(slow, rolls);
    shape(slow, [](double f) { return bell(f, 3.2, 1.1); });
    set_loudness(slow, 1);
    hiss(to, rolls);
    shape(to, [](double f) { return (std::pow(std::max(f, 80.0) / 80, -1.5)) * above(f, 60) * below(f, 900); });
    set_loudness(to, 1);
    for (size_t i = 0; i < to.size(); i++) to[i] *= std::max(0.12f, 0.75f + 0.55f * slow[i]);
    set_loudness(to, kLoopLoud);
    return to;
}

// Gas that escapes from the wood. Now and then it comes strongly (Farnell's fourth power).
Wave glow() {
    Wave slow = ring(kGlow), to = slow;
    Rolls rolls(43);
    hiss(slow, rolls);
    shape(slow, [](double f) { return bell(f, 1.1, 1.4); });
    set_loudness(slow, 1);
    hiss(to, rolls);
    shape(to, [](double f) { return above(f, 1400) * below(f, 11000) * std::pow(f / 1400, -0.4); });
    set_loudness(to, 1);
    for (size_t i = 0; i < to.size(); i++) {
        const float much = 0.55f + 0.25f * std::clamp(slow[i], -2.0f, 2.6f);
        to[i] *= 0.12f + much * much * much * much;
    }
    set_loudness(to, kLoopLoud * 0.6);
    return to;
}

// Many woods together, about a kilometre away. The air takes 5 dB of 1000 Hz on such a way and more than 20 of 4000. No gust of theirs stands out, they only swell.
Wave far_woods() {
    Wave slow = ring(kFar), to = slow;
    Rolls rolls(61);
    hiss(slow, rolls);
    shape(slow, [](double f) { return bell(f, 0.16, 0.9); });
    set_loudness(slow, 1);
    hiss(to, rolls);
    shape(to, [](double f) { return (300 / f + 0.8 * std::exp(-1.6 * (f - 3600) * (f - 3600) / (3600.0 * 3600.0))) * std::pow(10, -0.1 * 5 * std::pow(f / 1000, 1.25)) * above(f, 130); });
    set_loudness(to, 1);
    for (size_t i = 0; i < to.size(); i++) to[i] *= 1 + 0.22f * std::clamp(slow[i], -2.0f, 2.0f);
    set_loudness(to, kLoopLoud);
    return to;
}

// Dry wood tears. A short one is bright, a long one has a body.
Wave crack(int k) {
    Rolls rolls(static_cast<uint32_t>(100 + k));
    const double big = k / 9.0, lasts = 0.002 + 0.014 * big * big, middle = 6500 - 4300 * big;
    Wave to = shot(0.09);
    const size_t from = 200;
    for (size_t i = from; i < to.size(); i++) {
        const double t = at_time(i - from);
        double much = std::exp(-t / lasts);
        // It tears on: two or three smaller ones follow within a few milliseconds.
        for (int more = 1; more <= 1 + k % 3; more++) {
            const double later = t - 0.004 * more * (1 + 0.37 * ((k * 7 + more) % 3));
            if (later > 0) much += 0.45 / more * std::exp(-later / (lasts * 0.6));
        }
        to[i] = static_cast<float>(much) * rolls.white();
    }
    shape(to, [&](double f) { return bell(f, middle, 1.5) + 0.35 * big * bell(f, 520, 0.7); });
    float most = 0;
    for (const float one : to) most = std::max(most, std::fabs(one));
    for (size_t i = 0; i < to.size(); i++) to[i] *= 0.8f / most * static_cast<float>(1 - soft(0.075, 0.09, at_time(i)));
    return to;
}

// Air is drawn in, and the flame stands up.
Wave catches() {
    Wave low = shot(1.4), high = low;
    Rolls rolls(47);
    hiss(low, rolls);
    hiss(high, rolls);
    shape(low, [](double f) { return bell(f, 170, 1.0); });
    shape(high, [](double f) { return bell(f, 900, 1.3); });
    set_loudness(low, 0.22);
    set_loudness(high, 0.09);
    for (size_t i = 0; i < low.size(); i++) {
        const double t = at_time(i), up = soft(0.02, 0.30, t);
        low[i] = static_cast<float>(static_cast<double>(low[i]) * up * std::exp(-std::max(0.0, t - 0.30) / 0.30) * (1 - soft(1.25, 1.45, t)) +
                                    static_cast<double>(high[i]) * soft(0, 0.12, t) * std::exp(-std::max(0.0, t - 0.12) / 0.16) * (1 - soft(1.2, 1.4, t)));
    }
    return low;
}

// Something large draws breath far below, in a hollow, and earth lies between. In, a rest, and out for longer. The rough part tells that it is alive and the deep
// one how large it is.
Wave deep(uint32_t seed) {
    constexpr int kSlow = 11025;  // It has nothing above 1000 Hz.
    Wave in = shot(8, kSlow), out = in;
    Rolls rolls(seed);
    hiss(in, rolls);
    hiss(out, rolls);
    shape(in, [](double f) { return (bell(f, 210, 0.45) + 0.35 * bell(f, 390, 0.32) + 0.05 * bell(f, 700, 0.5)) * above(f, 70); });
    shape(out, [](double f) { return (bell(f, 135, 0.5) + 0.40 * bell(f, 270, 0.35) + 0.04 * bell(f, 480, 0.5)) * above(f, 60); });
    set_loudness(in, 0.17);
    set_loudness(out, 0.21);
    for (size_t i = 0; i < in.size(); i++) {
        const double t = static_cast<double>(i) / kSlow, draws = soft(0, 1.5, t) * (1 - soft(1.9, 2.5, t)), gives = soft(2.9, 3.6, t) * std::pow(1 - soft(3.4, 7.2, t), 1.6);
        const double rattles = 1 + 0.16 * std::sin(kTurn * 11 * t + 2 * std::sin(kTurn * 0.7 * t));  // something loose in its throat
        in[i] = static_cast<float>(static_cast<double>(in[i]) * draws + static_cast<double>(out[i]) * gives * rattles);
    }
    return in;
}

// The ground gives a dull knock, and what lies loose on it grinds while the foot rolls over it.
Wave earth_step(int k, bool runs) {
    Rolls rolls(static_cast<uint32_t>((runs ? 260 : 200) + k));
    Wave grit = shot(0.35), to = grit;
    const double ball = runs ? rolls.between(0.040, 0.055) : rolls.between(0.095, 0.125);
    for (int i = 0; i < 90; i++) {
        const double at = rolls.between(0.012, runs ? 0.17 : 0.24), much = (runs ? strikes(at, 0.030) + 0.25 * strikes(at, 0.10) : presses(at, 0.028, ball)) * std::pow(std::max(rolls.part(), 0.01), -0.45);
        size_t place = static_cast<size_t>(at * kRate);
        const double dies = rolls.between(0.0012, 0.0045);
        for (int n = 0; n < static_cast<int>(dies * 6 * kRate) && place < grit.size(); n++, place++) grit[place] += rolls.white() * static_cast<float>(much * std::min(1.0, (n + 1) / 10.0) * std::exp(-n / (dies * kRate)));
    }
    shape(grit, [](double f) { return (bell(f, 650, 0.9) + 0.045 * bell(f, 3600, 1.3)) * above(f, 200); });
    set_loudness(grit, 0.055);
    struct Knock { double hertz, dies, much; };
    const double own = rolls.between(0.90, 1.12);
    const Knock knocks[] = {{128 * own, 0.030, 0.12}, {262 * own, 0.020, 0.25}, {455 * own, 0.016, 0.40}, {690 * own, 0.009, 0.16}};
    for (size_t i = 0; i < to.size(); i++) {
        const double t = at_time(i);
        double sum = 0;
        for (const Knock& one : knocks) {
            for (const auto& [from, part] : {std::pair{0.018, 1.0}, std::pair{ball - 0.02, runs ? 0.70 : 0.42}}) {
                const double since = t - from;
                if (since > 0) sum += part * one.much * std::sin(kTurn * one.hertz * since) * std::min(1.0, since / 0.0025) * std::exp(-since / one.dies);
            }
        }
        to[i] = static_cast<float>((sum + static_cast<double>(grit[i])) * (1 - soft(0.28, 0.35, t)));
    }
    return to;
}

// Blades are pushed down, bend under the foot and brush it again as it leaves. The turf below takes the knock away.
Wave grass_step(int k, bool runs) {
    Rolls rolls(static_cast<uint32_t>((runs ? 360 : 300) + k));
    Wave to = shot(0.6);
    const double ball = rolls.between(0.10, 0.13), leaves_at = runs ? rolls.between(0.15, 0.18) : rolls.between(0.23, 0.28);
    for (int i = 0; i < 420; i++) {
        const double at = rolls.between(0, runs ? 0.30 : 0.46);
        const double much = ((runs ? strikes(at, 0.035) : presses(at, 0.035, ball)) + 0.55 * std::exp(-std::pow((at - leaves_at) / 0.060, 2))) * std::pow(std::max(rolls.part(), 0.01), -0.38);
        size_t place = static_cast<size_t>(at * kRate);
        const double dies = rolls.between(0.0010, 0.0060);
        for (int n = 0; n < static_cast<int>(dies * 6 * kRate) && place < to.size(); n++, place++) to[place] += rolls.white() * static_cast<float>(much * std::min(1.0, (n + 1) / 10.0) * std::exp(-n / (dies * kRate)));
    }
    shape(to, [](double f) { return (bell(f, 6800, 1.1) + 0.22 * std::pow(f / 1000, -0.6)) * above(f, 220); });
    set_loudness(to, 0.055);
    const double own = rolls.between(0.9, 1.1);
    for (size_t i = 0; i < to.size(); i++) {
        const double t = at_time(i), since = t - 0.02;
        const double knock = since > 0 ? (runs ? 0.17 : 0.10) * std::sin(kTurn * 150 * own * since) * std::min(1.0, since / 0.006) * std::exp(-since / 0.028) : 0;
        to[i] = static_cast<float>((static_cast<double>(to[i]) + knock) * (1 - soft(0.44, 0.52, t)));
    }
    return to;
}

// Dry leaves break under the foot, each many times, and while it rolls on others are pushed along. When it lifts it takes some with it. One break is a tick of a
// millisecond or less, most are faint, and a few are loud.
Wave leaf_step(int k) {
    Rolls rolls(static_cast<uint32_t>(400 + k));
    Wave to = shot(0.7), brushed = to;
    const double ball = rolls.between(0.12, 0.16), lifts = rolls.between(0.30, 0.38);
    const auto foot = [&](double t) { return presses(t, 0.045, ball) + 0.30 * std::exp(-std::pow((t - lifts) / 0.070, 2)); };
    for (int i = 0; i < 1300; i++) {
        const double at = rolls.between(0.004, 0.56), much = foot(at) * std::pow(std::max(rolls.part(), 0.004), -0.36);
        if (much < 0.02) continue;
        size_t place = static_cast<size_t>(at * kRate);
        const double dies = rolls.between(0.0003, 0.0016);
        for (int n = 0; n < static_cast<int>(dies * 6 * kRate) && place < to.size(); n++, place++) {
            to[place] += rolls.white() * static_cast<float>(much * std::min(1.0, (n + 1) / 10.0) * std::exp(-n / (dies * kRate)));
        }
    }
    shape(to, [](double f) { return (bell(f, 4300, 1.15) + 0.35 * bell(f, 1300, 1.0) + 0.10 * bell(f, 420, 1.0)) * above(f, 160) * below(f, 11000); });
    set_loudness(to, 0.06);
    hiss(brushed, rolls);
    shape(brushed, [](double f) { return bell(f, 5000, 1.0) * below(f, 11000); });
    set_loudness(brushed, 0.10);
    for (size_t i = 0; i < to.size(); i++) {
        const double t = at_time(i);
        to[i] = static_cast<float>((static_cast<double>(to[i]) + static_cast<double>(brushed[i]) * foot(t - 0.02)) * soft(0, 0.006, t) * (1 - soft(0.52, 0.64, t)));
    }
    return to;
}

// Sand gives way and swallows the knock. What is left are thousands of grains that slide over each other, so even that it nearly hisses, while the foot sinks in
// and once more when it pushes off.
Wave sand_step(int k, bool runs) {
    Rolls rolls(static_cast<uint32_t>((runs ? 560 : 500) + k));
    Wave to = shot(0.45);
    const double ball = rolls.between(0.13, 0.16), off = runs ? rolls.between(0.12, 0.15) : rolls.between(0.23, 0.27);
    const auto foot = [&](double t) {
        const double sinks = runs ? strikes(t, 0.045) : std::exp(-std::pow((t - 0.060) / 0.030, 2)) + 0.80 * std::exp(-std::pow((t - ball) / 0.050, 2));
        return sinks + 0.35 * std::exp(-std::pow((t - off) / 0.035, 2));
    };
    for (int i = 0; i < 2600; i++) {
        const double at = rolls.between(0.002, 0.34), much = foot(at) * std::pow(std::max(rolls.part(), 0.02), -0.25);
        if (much < 0.02) continue;
        size_t place = static_cast<size_t>(at * kRate);
        const double dies = rolls.between(0.0004, 0.0020);
        for (int n = 0; n < static_cast<int>(dies * 5 * kRate) && place < to.size(); n++, place++) to[place] += rolls.white() * static_cast<float>(much * std::min(1.0, (n + 1) / 8.0) * std::exp(-n / (dies * kRate)));
    }
    shape(to, [&](double f) { return (bell(f, runs ? 4900 : 4300, 1.30) + 1.3 * bell(f, 1000, 1.1)) * above(f, 260) * below(f, 11000); });
    set_loudness(to, 0.055);
    for (size_t i = 0; i < to.size(); i++) {
        const double t = at_time(i), since = t - 0.02;
        const double sags = since > 0 ? (runs ? 0.024 : 0.012) * std::sin(kTurn * 95 * since) * std::min(1.0, since / 0.012) * std::exp(-since / 0.030) : 0;
        to[i] = static_cast<float>((static_cast<double>(to[i]) + sags) * soft(0, 0.006, t) * (1 - soft(0.34, 0.42, t)));
    }
    return to;
}

// Stone does not give way at all: the sole is what sounds, short and hard, heel and ball apart. A little grit grinds below it.
Wave stone_step(int k, bool runs) {
    Rolls rolls(static_cast<uint32_t>((runs ? 660 : 600) + k));
    Wave grit = shot(0.35), to = grit;
    const double ball = runs ? rolls.between(0.030, 0.045) : rolls.between(0.085, 0.115);
    for (int i = 0; i < 60; i++) {
        const double at = rolls.between(0.006, runs ? 0.12 : 0.18), much = (runs ? strikes(at, 0.022) : presses(at, 0.020, ball)) * std::pow(std::max(rolls.part(), 0.01), -0.45);
        size_t place = static_cast<size_t>(at * kRate);
        const double dies = rolls.between(0.0005, 0.0025);
        for (int n = 0; n < static_cast<int>(dies * 6 * kRate) && place < grit.size(); n++, place++) grit[place] += rolls.white() * static_cast<float>(much * std::min(1.0, (n + 1) / 10.0) * std::exp(-n / (dies * kRate)));
    }
    shape(grit, [](double f) { return bell(f, 1300, 1.0) + 0.10 * bell(f, 4200, 1.0); });
    set_loudness(grit, 0.017);
    struct Knock { double hertz, dies, much; };
    const double own = rolls.between(0.92, 1.10);
    const Knock knocks[] = {{92 * own, 0.022, 0.13}, {215 * own, 0.024, 0.24}, {390 * own, 0.017, 0.29}, {610 * own, 0.010, 0.22}, {1150 * own, 0.0035, 0.13}};
    for (size_t i = 0; i < to.size(); i++) {
        const double t = at_time(i);
        double sum = 0;
        for (const Knock& one : knocks) {
            for (const auto& [from, part] : {std::pair{0.012, 1.0}, std::pair{ball, runs ? 0.75 : 0.50}}) {
                const double since = t - from;
                if (since > 0) sum += part * one.much * std::sin(kTurn * one.hertz * since) * std::min(1.0, since / 0.0015) * std::exp(-since / one.dies);
            }
        }
        to[i] = static_cast<float>((sum + static_cast<double>(grit[i])) * (1 - soft(0.24, 0.32, t)));
    }
    return to;
}

// A foot goes into shallow water: it slaps, throws drops, and the air it took along rises in bubbles. A bubble sings at 3.26 metres a second through its radius
// (Minnaert), and higher as it comes near the surface.
Wave wade_step(int k) {
    Rolls rolls(static_cast<uint32_t>(700 + k));
    Wave wash = shot(0.7), to = wash;
    const double out = rolls.between(0.30, 0.36);
    hiss(wash, rolls);
    shape(wash, [](double f) { return (bell(f, 900, 1.5) + 0.30 * bell(f, 4500, 1.2)) * above(f, 200); });
    set_loudness(wash, 0.16);
    for (size_t i = 0; i < to.size(); i++) {
        const double t = at_time(i);
        to[i] = wash[i] * static_cast<float>(std::exp(-std::pow((t - 0.045) / (t < 0.045 ? 0.016 : 0.085), 2)) + 0.45 * std::exp(-std::pow((t - out) / 0.075, 2)));
    }
    for (int i = 0; i < 70; i++) {
        const double at = i % 3 ? 0.04 + 0.16 * std::pow(rolls.part(), 1.6) : out - 0.05 + rolls.between(0, 0.22), big = 0.0012 * std::pow(std::max(rolls.part(), 0.02), -0.55);
        const double hertz = 3.26 / big, dies = 0.13 / hertz + 0.0072 * std::pow(hertz, -0.5) * 20, much = 0.055 * std::pow(rolls.part(), 1.5) * std::min(1.0, big / 0.002), rises = rolls.between(0, 3);
        double turn = 0;
        for (size_t place = static_cast<size_t>(at * kRate); place < to.size(); place++) {
            const double since = at_time(place) - at;
            if (since > dies * 6) break;
            turn += kTurn * hertz * (1 + rises * since) / kRate;
            to[place] += static_cast<float>(much * std::sin(turn) * std::min(1.0, since / 0.0010) * std::exp(-since / dies));
        }
    }
    for (size_t i = 0; i < to.size(); i++) to[i] *= static_cast<float>(1 - soft(0.56, 0.70, at_time(i)));
    return to;
}

}  // namespace

namespace {
Wave made(int which) {
    switch (which) {
    case kLeavesSoft: return leaves(11, ring(kLeavesSoft, 2), 3000, 0.20, 3600, 500, 1.6);
    case kLeavesHard: return leaves(13, ring(kLeavesHard, 2), 6000, 0.16, 4400, 932, 1.3);
    case kBladesSoft: return leaves(17, ring(kBladesSoft), 4000, 0.20, 4300, 420, 1.2);
    case kBladesHard: return leaves(19, ring(kBladesHard, 2), 8000, 0.16, 5000, 600, 1.2);
    case kTwigs: return twigs();
    case kAir: return air();
    case kFlames: return flames();
    case kGlow: return glow();
    case kFar: return far_woods();
    case kHardWind: return lake_wind(ring(kHardWind, 2));
    case kBehindHat: return behind_hat(ring(kBehindHat));
    case kCatches: return catches();
    case kDeepLeft: return deep(53);
    case kDeepRight: return deep(59);
    default: break;
    }
    if (which < kCracksEnd) return crack(which - kCracks);
    if (which < kLeafSteps) return which < kEarthEnd ? earth_step(which - kEarthSteps, false) : grass_step(which - kGrassSteps, false);
    if (which < kLeafEnd) return leaf_step(which - kLeafSteps);
    if (which < kStoneSteps) return sand_step(which - kSandSteps, false);
    if (which < kStoneEnd) return stone_step(which - kStoneSteps, false);
    if (which < kWadeEnd) return wade_step(which - kWadeSteps);
    static_assert(kPloverEnd - kPlover == SmallOne::kCalls * kCallsOfEach);
    static_assert(kRaftBubblesEnd - kRaftBubbles == kBubbleKinds && kRaftGulpsEnd - kRaftGulps == kGulpKinds);
    if (which >= kRaftBubbles) return which < kRaftBubblesEnd ? raft_bubble(which - kRaftBubbles) : raft_gulp(which - kRaftGulps);
    if (which >= kPlover) return plover(static_cast<SmallOne::Call>((which - kPlover) / kCallsOfEach), (which - kPlover) % kCallsOfEach);
    if (which >= kFirstBreath) return which == kFirstBreath ? first_breath() : which < kCrumbsEnd ? crumb(which - kCrumbs) : which == kCork ? cork() : which == kSip ? sip_runs() : sip_drop(which - kLastDrops);
    if (which >= kCrustCracks) return which == kCrustCracks ? crust_cracks() : which == kCrustShakes ? crust_shakes() : crust_falls(which - kCrustFalls);
    if (which >= kGoats) return goat(which - kGoats);
    if (which >= kGateOpens) return which <= kGateShuts ? gate(0, which == kGateShuts) : which < kPoursEnd ? pour(which - kPours) : which == kSugar ? sugar(0) : which == kCupDown ? cup_down(0) : which == kCupBreaks ? cup_breaks() : stick(which - kSticks);
    if (which >= kPlankSteps) return which < kPlankRuns ? plank_step(which - kPlankSteps, false) : plank_step(which - kPlankRuns, true);
    if (which >= kBoards) return hill_boards((which - kBoards) % 6, which >= kOffBoards);
    if (which >= kHillSteps) return which < kHillEnd ? hill_step(which - kHillSteps, false) : hill_step(which - kHurries, true);
    if (which >= kSnores) return snore(which - kSnores);
    if (which >= kStrawSteps) return which < kStrawEnd ? straw_step(which - kStrawSteps, false) : which < kHeatherEnd ? heather_step(which - kHeatherSteps, false) : which < kHeatherRuns ? straw_step(which - kStrawRuns, true) : heather_step(which - kHeatherRuns, true);
    if (which >= kMisses) return which < kMissEnd ? miss(which - kMisses) : which < kPeatEnd ? peat(which - kPeats, false) : which < kClinkEnd ? clink(which - kClinks) : peat(which - kLasts, true);
    const int run = which - kRuns, k = run % kRunsOfEach;
    return run < kRunsOfEach ? earth_step(k, true) : run < 2 * kRunsOfEach ? grass_step(k, true) : run < 3 * kRunsOfEach ? sand_step(k, true) : stone_step(k, true);
}
}  // namespace

// What would go over the top is pressed down, gently, instead of being cut off.
Wave make_sound(int which) {
    constexpr float kFree = 0.45f, kMost = 0.85f;
    Wave to = made(which);
    for (float& one : to) {
        const float much = std::fabs(one);
        if (much > kFree) one = std::copysign(kFree + (kMost - kFree) * std::tanh((much - kFree) / (kMost - kFree)), one);
    }
    return to;
}

const char* name_of_sound(int which) {
    constexpr const char* kNames[] = {"leaves-soft", "leaves-hard", "blades-soft", "blades-hard", "twigs", "air", "flames", "glow", "far", "lake", "behind-hat", "catches", "deep-left", "deep-right"};
    if (which < kCracks) return kNames[which];
    if (which < kLeafEnd) return which < kCracksEnd ? "crack" : which < kEarthEnd ? "step-earth" : which < kGrassEnd ? "step-grass" : "step-leaves";
    if (which < kRuns) return which < kSandEnd ? "step-sand" : which < kStoneEnd ? "step-stone" : "step-water";
    if (which >= kRaftBubbles) return which < kRaftBubblesEnd ? "raft-bubble" : "raft-gulp";
    if (which >= kPlover) return "small-one";
    if (which >= kFirstBreath) return which == kFirstBreath ? "first-breath" : which < kCrumbsEnd ? "crumb" : which == kCork ? "cork" : which == kSip ? "sip" : "last-drop";
    if (which >= kCrustCracks) return which == kCrustCracks ? "crust-cracks" : which == kCrustShakes ? "crust-shakes" : "crust-falls";
    if (which >= kGoats) return "goat";
    if (which >= kGateOpens) return which == kGateOpens ? "gate-opens" : which == kGateShuts ? "gate-shuts" : which < kPoursEnd ? "tea" : which == kSugar ? "sugar" : which == kCupDown ? "cup-down" : which == kCupBreaks ? "cup-breaks" : "stick";
    if (which >= kPlankSteps) return which < kPlankRuns ? "step-boards" : "step-boards-run";
    if (which >= kHillSteps) return which < kHillEnd ? "step-hill" : which < kHurriesEnd ? "step-hill-late" : which < kBoardsEnd ? "boards" : "boards-end";
    if (which >= kSnores) return "snore";
    if (which >= kStrawSteps) return which < kStrawEnd ? "step-straw" : which < kHeatherEnd ? "step-heather" : which < kHeatherRuns ? "step-straw-run" : "step-heather-run";
    if (which >= kMisses) return which < kMissEnd ? "miss" : which < kPeatEnd ? "hit" : which < kClinkEnd ? "hit-stone" : "last-hit";
    constexpr const char* kRunNames[] = {"step-earth-run", "step-grass-run", "step-sand-run", "step-stone-run"};
    return kRunNames[(which - kRuns) / kRunsOfEach];
}

}  // namespace reclaim
