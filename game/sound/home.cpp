#include "game/sound/home.h"

#include "game/sound/tools.h"

namespace reclaim {

namespace {
struct Ring { double hertz, dies, much; };

// A thing that is struck sounds with its own tones, and each dies away by itself.
template <size_t kMany>
void strike(Wave& to, double at, double much, const Ring (&rings)[kMany], double tune = 1, double hard = 0.0008) {
    for (size_t i = static_cast<size_t>(at * to.rate); i < to.size(); i++) {
        const double since = static_cast<double>(i) / to.rate - at;
        if (since > 1.2) break;
        double sum = 0;
        for (const Ring& ring : rings) sum += ring.much * std::sin(kTurn * ring.hertz * tune * since) * std::exp(-since / ring.dies);
        to[i] += static_cast<float>(much * sum * std::min(1.0, since / hard));
    }
}

void tick(Wave& in, Rolls& rolls, double at, double much, double dies) {
    size_t place = static_cast<size_t>(at * kRate);
    for (int n = 0; n < static_cast<int>(dies * 6 * kRate) && place < in.size(); n++, place++) in[place] += rolls.white() * static_cast<float>(much * std::min(1.0, (n + 1) / 10.0) * std::exp(-n / (dies * kRate)));
}

void add(Wave& to, const Wave& what) { for (size_t i = 0; i < to.size(); i++) to[i] += what[i]; }
void close(Wave& to, double from, double end) { for (size_t i = 0; i < to.size(); i++) to[i] *= static_cast<float>(1 - soft(from, end, at_time(i))); }

constexpr Ring kPlanks[] = {{92, 0.055, 0.50}, {171, 0.045, 0.55}, {268, 0.034, 0.42}, {433, 0.022, 0.34}, {720, 0.013, 0.22}, {1240, 0.007, 0.13}};
constexpr Ring kLatch[] = {{1130, 0.016, 0.5}, {1870, 0.022, 0.6}, {3140, 0.014, 0.4}, {4900, 0.008, 0.25}};
}  // namespace

// The iron of the hinge sticks, lets go and sticks again, a few hundred times in a second, and the planks sound with it. The faster the gate swings the higher it is.
// Then it falls against its post, and the latch jumps.
Wave gate(int k, bool shuts) {
    Rolls rolls(static_cast<uint32_t>((shuts ? 1320 : 1300) + k));
    Wave to = shot(1.45), slips(to.size(), 0.0f), latch(to.size(), 0.0f);
    const double begins = shuts ? 0.02 : 0.12, ends = shuts ? 0.62 : 1.18, low = rolls.between(205, 240);
    double turn = 0, shakes = 0, holds = 0;
    for (size_t i = 0; i < to.size(); i++) {
        const double t = at_time(i), part = std::clamp((t - begins) / (ends - begins), 0.0, 1.0);
        const double swings = shuts ? 0.55 + 0.65 * part : std::sin(kTurn / 2 * std::pow(part, 0.75));  // how fast it turns
        if (t < begins || t > ends) continue;
        shakes = shakes * 0.9975 + rolls.white() * 0.0042, holds = holds * 0.99985 + rolls.white() * 0.0060;
        const double hertz = low * (0.80 + 0.55 * swings) * (1 + shakes);
        const double before = turn;
        turn += hertz / kRate;
        if (static_cast<int>(turn) == static_cast<int>(before) || rolls.part() < 0.10) continue;  // Now and then it slips without a sound.
        const double presses = std::max(0.0, 0.62 + holds) * soft(0, 0.12, part) * (1 - soft(0.86, 1, part)) * (0.35 + 0.65 * swings);  // Not all the way round it is rusty.
        const double rough = rolls.between(0.35, 1.25);
        for (int n = 0; n < 14 && i + static_cast<size_t>(n) < slips.size(); n++) slips[i + static_cast<size_t>(n)] += static_cast<float>(presses * rough * (1 - n / 14.0));
    }
    const double own = rolls.between(0.95, 1.05);
    shape(slips, [&](double f) { return (bell(f, 620 * own, 0.35) + 0.55 * bell(f, 1080 * own, 0.22) + 0.50 * bell(f, 2050 * own, 0.25) + 0.10 * bell(f, 3300, 0.5)) * above(f, 200); });
    set_loudness(slips, shuts ? 0.022 : 0.030);
    add(to, slips);
    if (shuts) {
        strike(to, 0.64, 0.42, kPlanks, own), strike(to, 0.79, 0.12, kPlanks, own * 1.04), strike(to, 0.88, 0.05, kPlanks, own * 1.02);
        strike(latch, 0.665, 0.16, kLatch, own), strike(latch, 0.70, 0.10, kLatch, own * 1.03), strike(latch, 0.80, 0.07, kLatch, own);
        for (int i = 0; i < 30; i++) tick(latch, rolls, 0.64 + 0.03 * rolls.part(), 0.10 * rolls.part(), 0.002);
    } else {
        strike(latch, 0.015, 0.14, kLatch, own), strike(latch, 0.062, 0.09, kLatch, own * 0.96), strike(to, 0.064, 0.05, kPlanks, own * 1.1);
    }
    add(to, latch);
    close(to, 1.25, 1.42);
    return to;
}

// Water makes no sound, the air in it does. Each bubble that closes rings once, a large one low and a small one high (Minnaert: 3.26 metres a second through its radius), and tea that is hot takes in larger ones.
// Over it stands the air in the cup, a pipe with one end. It gets shorter while the cup fills, and so its tone climbs.
Wave pour(int k) {
    Rolls rolls(static_cast<uint32_t>(1340 + k));
    constexpr double kBegins = 0.10, kFull = 2.55;
    Wave to = shot(2.95), airy(to.size(), 0.0f);
    const auto runs = [&](double t) { return soft(kBegins, kBegins + 0.12, t) * (1 - soft(kFull - 0.22, kFull, t)); };
    const auto tone = [&](double t) {
        const double part = std::clamp((t - kBegins) / (kFull - kBegins), 0.0, 1.0), deep = 0.056 * (1 - 0.80 * std::pow(part, 0.8));  // The cup is wider above, so it fills more and more slowly.
        return 343 / (4 * (deep + 0.6 * 0.036));
    };
    double wobbles = 0;
    const auto bubble = [&](double at, double hertz, double much) {
        const double dies = 13 / (kTurn / 2 * hertz) * rolls.between(0.7, 1.3), climbs = rolls.between(0, 0.10) / dies, first = rolls.between(0, kTurn);
        for (size_t i = static_cast<size_t>(at * kRate); i < to.size(); i++) {
            const double since = at_time(i) - at;
            if (since > dies * 6) break;
            const double close_by = 1 + 2.4 * bell(hertz, tone(at), 0.33);  // The pipe makes those louder that fit it.
            to[i] += static_cast<float>(much * close_by * std::sin(first + kTurn * hertz * since * (1 + climbs * since)) * std::min(1.0, since / 0.0006) * std::exp(-since / dies));
        }
    };
    for (double at = kBegins; at < kFull;) {
        wobbles = wobbles * 0.985 + (rolls.part() - 0.5) * 0.10;  // It never runs evenly.
        const double strong = runs(at) * std::clamp(0.75 + wobbles, 0.25, 1.4), radius = 0.0011 * std::pow(std::max(rolls.part(), 0.004), -0.36);  // metres
        bubble(at, 3.26 / std::min(radius, 0.0052), strong * std::pow(radius / 0.0011, 1.1) * rolls.between(0.02, 0.10));
        at += -std::log(std::max(rolls.part(), 1e-4)) / 420;
    }
    for (int n = 0; n < 4; n++) bubble(kFull + 0.02 + n * rolls.between(0.055, 0.085), rolls.between(1500, 2700), 0.16 / (1 + n));  // the last drops from the spout
    set_loudness(to, 0.050);
    hiss(airy, rolls);
    shape(airy, [](double f) { return bell(f, 3600, 1.0); });
    set_loudness(airy, 0.0035);
    for (size_t i = 0; i < to.size(); i++) to[i] += airy[i] * static_cast<float>(runs(at_time(i)));
    close(to, 2.85, 2.95);
    return to;
}

// Hot tea makes the outside of the piece larger than its inside, and so it splits: a few clear cracks, and small ones between them, fewer and fewer.
Wave sugar(int k) {
    Rolls rolls(static_cast<uint32_t>(1360 + k));
    Wave to = shot(1.45);
    for (double at = 0.03; at < 1.3; at += rolls.between(0.012, 0.05) * (1 + 4 * at)) {
        const double big = std::pow(rolls.part(), 3);
        tick(to, rolls, at, 0.25 + 1.6 * big, 0.0004 + 0.0012 * big);
    }
    shape(to, [](double f) { return (bell(f, 5200, 0.8) + 0.4 * bell(f, 2600, 0.5)) * above(f, 1200); });
    set_loudness(to, 0.010);
    close(to, 1.3, 1.42);
    return to;
}

// Thin china on wood. It touches with one edge first and then with the whole foot. The tea in it takes the ring away.
Wave cup_down(int k) {
    Rolls rolls(static_cast<uint32_t>(1380 + k));
    Wave to = shot(0.30);
    const double own = rolls.between(0.94, 1.06), then = rolls.between(0.024, 0.045);
    constexpr Ring cup[] = {{1980, 0.030, 0.32}, {3260, 0.026, 0.40}, {4870, 0.018, 0.24}, {7100, 0.010, 0.12}};
    constexpr Ring table[] = {{128, 0.030, 0.55}, {236, 0.022, 0.50}, {410, 0.014, 0.30}, {760, 0.007, 0.16}};
    strike(to, 0.004, 0.10, cup, own), strike(to, 0.004, 0.10, table, own), strike(to, 0.004 + then, 0.16, cup, own * 0.985), strike(to, 0.004 + then, 0.26, table, own * 0.97);
    close(to, 0.22, 0.29);
    return to;
}

// It falls as far as the bench is high and hits the stone at its foot. One blow, and then each shard rings with a tone of its own: the smaller the higher.
Wave cup_breaks() {
    Rolls rolls(1390);
    Wave to = shot(1.45), dust(to.size(), 0.0f);
    constexpr Ring whole[] = {{1890, 0.007, 0.5}, {3080, 0.006, 0.6}, {4600, 0.005, 0.4}, {240, 0.018, 0.5}, {130, 0.024, 0.4}};
    strike(to, 0.004, 0.42, whole, 1, 0.0003);
    for (int i = 0; i < 90; i++) tick(dust, rolls, 0.004 + 0.06 * std::pow(rolls.part(), 2), 0.3 + rolls.part(), rolls.between(0.0004, 0.0016));
    shape(dust, [](double f) { return (bell(f, 5200, 1.1) + 0.3 * bell(f, 1800, 0.8)) * above(f, 600); });
    set_loudness(dust, 0.016);
    for (int i = 0; i < 13; i++) {  // Each hops twice or three times, sooner and sooner.
        const double large = std::pow(rolls.part(), 1.5), low = 2300 + 5200 * (1 - large) * rolls.between(0.7, 1.1);
        const Ring shard[] = {{low, 0.016 + 0.020 * large, 0.6}, {low * rolls.between(1.7, 2.1), 0.012, 0.4}, {low * rolls.between(2.6, 3.1), 0.006, 0.2}};
        double at = 0.012 + 0.03 * rolls.part(), flies = rolls.between(0.07, 0.24), much = 0.05 + 0.10 * large;
        for (int hop = 0; hop < 5 && at < 1.2; hop++) strike(to, at, much, shard, rolls.between(0.98, 1.02), 0.0003), at += flies, flies *= rolls.between(0.40, 0.62), much *= 0.55;
    }
    // The largest rocks on its back until it lies still.
    const Ring rocks[] = {{2140, 0.024, 0.6}, {3720, 0.018, 0.4}, {330, 0.010, 0.25}};
    for (double at = 0.46, gap = 0.085, much = 0.060; gap > 0.022; at += gap, gap *= 0.86, much *= 0.80) strike(to, at, much, rocks, rolls.between(0.985, 1.015), 0.0003);
    add(to, dust);
    close(to, 1.30, 1.43);
    return to;
}

// Hard and narrow, so it goes in: a short knock that comes up the wood, and then the wet earth lets go of it.
Wave stick(int k) {
    Rolls rolls(static_cast<uint32_t>(1400 + k));
    Wave to = shot(0.36), wet(to.size(), 0.0f);
    const double own = rolls.between(0.93, 1.07);
    constexpr Ring wood[] = {{96, 0.022, 0.70}, {188, 0.016, 0.45}, {455, 0.012, 0.26}, {1010, 0.006, 0.10}};
    strike(to, 0.003, 0.34, wood, own, 0.0025);
    for (int i = 0; i < 26; i++) tick(wet, rolls, 0.004 + 0.05 * std::pow(rolls.part(), 1.6), 0.3 + rolls.part(), rolls.between(0.001, 0.004));
    for (int i = 0; i < 12; i++) tick(wet, rolls, 0.17 + 0.05 * rolls.part(), 0.25 * rolls.part(), rolls.between(0.001, 0.003));
    shape(wet, [](double f) { return bell(f, 780, 0.9) + 0.25 * bell(f, 1900, 0.8); });
    set_loudness(wet, 0.012);
    add(to, wet);
    close(to, 0.27, 0.35);
    return to;
}

// A throat that shakes: the folds give a tone full of overtones, eleven times in a second the breath nearly stops, and the mouth opens and closes again.
Wave goat(int k) {
    Rolls rolls(static_cast<uint32_t>(1420 + k));
    Wave to = shot(1.45), breath(to.size(), 0.0f);
    const double lasts = rolls.between(0.62, 0.95), high = rolls.between(265, 320), shakes = rolls.between(9.5, 12.5);
    hiss(breath, rolls);
    set_loudness(breath, 0.05);
    double turn = 0, drift = 0;
    struct Mouth { double hertz, wide, much, a = 0, b = 0; };
    Mouth mouth[] = {{760, 130, 1.0}, {1750, 200, 3.2}, {2800, 280, 3.6}, {3900, 400, 2.4}};
    for (size_t i = 0; i < to.size(); i++) {
        const double t = at_time(i) - 0.03, part = t / lasts;
        if (part < 0 || part > 1.15) continue;
        drift = drift * 0.9990 + rolls.white() * 0.0012;
        const double shake = 0.5 + 0.5 * std::sin(kTurn * shakes * t * (1 + 0.06 * drift));
        turn += high * (1 + 0.10 * std::sin(kTurn / 2 * std::min(part, 1.0)) - 0.16 * soft(0.6, 1, part) + 0.05 * shake + drift) / kRate;
        const double phase = turn - std::floor(turn), fold = phase < 0.60 ? std::pow(phase / 0.60, 2) * (1 - soft(0.55, 0.60, phase)) : 0;  // They open slowly and clap shut.
        const double much = soft(0, 0.10, part) * (1 - soft(0.72, 1, part)) * (1 - 0.88 * soft(0.05, 0.25, part) * (1 - shake));
        const double push = much * (fold - 0.17 + 0.6 * static_cast<double>(breath[i]));
        double sum = 0;
        const double open = 0.80 + 0.28 * std::sin(kTurn / 2 * std::min(part, 1.0));
        for (Mouth& one : mouth) {  // a hollow that rings: two poles
            const double r = std::exp(-kTurn / 2 * one.wide / kRate), now = push * (1 - r) + 2 * r * std::cos(kTurn * one.hertz * open / kRate) * one.a - r * r * one.b;
            one.b = one.a, one.a = now, sum += one.much * now;
        }
        to[i] = static_cast<float>(sum);
    }
    shape(to, [](double f) { return above(f, 220) * below(f, 6500); });
    set_loudness(to, 0.05);
    close(to, 1.25, 1.42);
    return to;
}

}  // namespace reclaim
