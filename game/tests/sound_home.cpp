// What the sounds of the opening have to tell without a word: the cup is full, the gate is open or shut, who comes is she with her stick, and a broken cup needs a moment to be quiet.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "game/rules/bench.h"
#include "game/sound/home.h"
#include "game/sound/makers.h"
#include "game/sound/sounds.h"
#include "game/sound/tape.h"

using namespace reclaim;

namespace {
int wrong = 0;
void check(bool right, const char* what) {
    printf("%s  %s\n", right ? "right" : "WRONG", what);
    if (!right) wrong++;
}

// So much of it lies between two frequencies, from one second to another, in dB
double part(const Wave& wave, double from, double to, double low, double high) {
    size_t n = 1;
    const size_t begin = static_cast<size_t>(from * wave.rate), end = std::min(wave.size(), static_cast<size_t>(to * wave.rate));
    while (n < end - begin) n *= 2;
    std::vector<float> real(n, 0.0f), none(n, 0.0f);
    std::copy(wave.begin() + static_cast<std::ptrdiff_t>(begin), wave.begin() + static_cast<std::ptrdiff_t>(end), real.begin());
    turn_ring(real, none, false);
    double sum = 0;
    for (size_t i = 1; i < n / 2; i++) {
        const double hertz = static_cast<double>(i) * wave.rate / static_cast<double>(n);
        if (hertz >= low && hertz < high) sum += static_cast<double>(real[i]) * real[i] + static_cast<double>(none[i]) * none[i];
    }
    return 10 * std::log10(sum / static_cast<double>(n) / static_cast<double>(end - begin) + 1e-12);
}
double whole(const Wave& wave, double from, double to) { return part(wave, from, to, 20, 20000); }

// Up to this frequency lies half of it.
double middle(const Wave& wave, double from, double to) {
    double low = 20, high = 20000;
    const double half = whole(wave, from, to) - 10 * std::log10(2.0);
    for (int i = 0; i < 24; i++) {
        const double at = std::sqrt(low * high);
        (part(wave, from, to, 20, at) < half ? low : high) = at;
    }
    return low;
}

// The seconds after which nothing is left but 1 part in 1000 of its loudest moment
double lasts(const Wave& wave) {
    const size_t n = static_cast<size_t>(wave.rate / 100);
    double most = 0, end = 0;
    std::vector<double> loud;
    for (size_t i = 0; i + n <= wave.size(); i += n) {
        double sum = 0;
        for (size_t k = 0; k < n; k++) sum += static_cast<double>(wave[i + k]) * wave[i + k];
        loud.push_back(std::sqrt(sum / static_cast<double>(n))), most = std::max(most, loud.back());
    }
    for (size_t i = 0; i < loud.size(); i++) if (loud[i] > most / 1000) end = static_cast<double>(i + 1) / 100;
    return end;
}

// In the yard, without any wind, and only what the sounds do about it. Returns the loudest fiftieth of a second, and when it comes.
struct Loudest { double loud = 0, at = 0; };
template <class Change>
Loudest in_yard(Sounds& sounds, Rules& state, double seconds, Change change, double wind = 0, double from = 0) {
    Tape tape;
    for (int step = 0; step < static_cast<int>(seconds * 60); step++) {
        state.events.clear(), state.heard.clear();
        state.wind.strong = wind;
        change(step);
        sounds.step(state, 1.0 / 60, static_cast<float>(wind > 0 ? step : 0));
        tape.step(sounds.mixer);
    }
    Loudest to;
    const auto& all = tape.samples();
    constexpr size_t kPart = Tape::kSpeed / 50 * 2;
    for (size_t i = static_cast<size_t>(from * 50) * kPart; i + kPart <= all.size(); i += kPart) {
        double sum = 0;
        for (size_t k = i; k < i + kPart; k++) sum += std::pow(all[k] / 32768.0, 2);
        sum = std::sqrt(sum / static_cast<double>(kPart));
        if (sum > to.loud) to = {sum, static_cast<double>(i) / 2 / Tape::kSpeed};
    }
    return to;
}

void yard() {
    static Sounds sounds;
    static Bench bench(7);
    auto& state = bench.game;
    sounds.wait();
    state.start_home();
    state.people.clear(), state.cut = {};
    state.hero.x = Bench::kGate.x - 20, state.hero.y = Bench::kGate.y;
    state.gate = 1;
    const Loudest still = in_yard(sounds, state, 2, [](int) {});
    const Loudest shut = in_yard(sounds, state, 2, [&](int step) { state.gate = 1 - smooth(0, 0.6, step / 60.0); });
    const Loudest open = in_yard(sounds, state, 2, [&](int step) { state.gate = std::min(1.0, step / 36.0); });
    const Loudest cup = in_yard(sounds, state, 2, [&](int step) { if (step == 30) state.events.push_back({Event::kCup, state.hero.x, state.hero.y}); });
    const Loudest stick = in_yard(sounds, state, 2, [&](int step) { if (step == 30) state.events.push_back({Event::kStick, state.hero.x - 20, state.hero.y}); });
    printf("in the yard: nothing %.4f, gate shuts %.3f at %.2f s, opens %.3f, cup %.3f at %.2f s, stick %.3f at %.2f s\n", still.loud, shut.loud, shut.at, open.loud, cup.loud, cup.at, stick.loud, stick.at);
    // Under the brim she sees nearly nothing, and Gran comes from the east in the usual wind. She has no stick yet.
    bench.open(State::kTwelve);
    state.talk = {};  // Gran only starts to creep after MyTurn ends.
    in_yard(sounds, state, 4, [](int) {}, 0.85);
    const Loudest wind = in_yard(sounds, state, 4, [](int) {}, 0.85);
    double quietest = 99;
    for (int foot = 3; foot <= 8; ++foot) {
        const double far = state.people.front().x - state.hero.x - foot * Hero::kCycle / 2;
        const double x = state.hero.x + far, y = state.hero.y;
        const Loudest comes = in_yard(sounds, state, 2, [&](int step) { if (step == 30) state.events.push_back({Event::kGranStep, x, y}); }, 0.85);
        printf("under the brim her step %s from %3.0f pixels away is %.1f dB louder than the loudest of the wind\n", state.underfoot(x, y) == Footing::kStraw ? "in the straw" : "on the earth", far, 20 * std::log10(comes.loud / wind.loud));
        quietest = std::min(quietest, 20 * std::log10(comes.loud / wind.loud));
    }
    int crossed = 0;
    for (int far = 16; far <= 120; far++) crossed += state.underfoot(state.hero.x + far, state.hero.y) == Footing::kStraw;
    printf("of the last 105 pixels of her way %d are straw\n", crossed);
    check(state.underfoot(state.hero.x + 60, state.hero.y) == Footing::kStraw, "Gran crosses straw on her way to the bench");
    check(quietest > 6, "under the brim one hears her steps from 100 pixels away");
    // Years later the two walk to the door through the mud, arm in arm: step, stick, step.
    constexpr double kBlows = 0.85;  // as it blows until the last stride (kMean in rules/wind.cpp)
    bench.open(State::kGrown);
    state.wind.a = -3.0468;  // from the east, at each of their paces
    const auto marks = WalkHome::at(WalkHome::kStride * 1.5);
    state.hero.x = marks.taper.x, state.hero.y = marks.taper.y;
    // Two strokes of her stick, and then a beat of each kind, where the third one would be. The wind has stepped back by then.
    const auto beat = [&](int kind) {
        const auto place = kind == Event::kFoot ? marks.taper : kind == Event::kStick ? marks.stick : marks.gran;
        return in_yard(sounds, state, 2, [&](int step) {
            if (step == 0 || step == 48) state.events.push_back({Event::kStick, marks.stick.x, marks.stick.y});
            if (step == 96 && kind >= 0) state.events.push_back({static_cast<Event::Kind>(kind), place.x, place.y});
        }, kBlows, 1.6);
    };
    in_yard(sounds, state, 4, [](int) {}, kBlows);
    Loudest evening, cane{1, 0}, hers{1, 0}, own{1, 0};
    const auto softest = [](Loudest& of, const Loudest& one) { if (one.loud < of.loud) of = one; };
    for (int i = 0; i < 6; i++) {
        const Loudest wind_then = beat(-1);
        if (wind_then.loud > evening.loud) evening = wind_then;
        softest(cane, beat(Event::kStick)), softest(hers, beat(Event::kGranStep)), softest(own, beat(Event::kFoot));
    }
    const auto over = [&](const Loudest& one) { return 20 * std::log10(cane.loud / one.loud); };
    printf("on the way to the door her stick is %.1f dB louder than the wind, %.1f than her step and %.1f than Taper's\n", over(evening), over(hers), over(own));
    check(over(evening) > 9 && over(hers) > 3 && over(own) > 3, "on the way to the door her stick is the clearest of all");
    check(over(evening) - over(hers) > 4 && over(evening) - over(own) > 4, "and one hears both of them walk beside it");
    check(std::abs(shut.at - 0.64) < 0.08, "the blow comes when the gate is shut");
    check(open.loud > 4 * still.loud && open.loud < 0.7 * shut.loud, "a gate that opens is heard, and has no blow");
    check(std::abs(cup.at - 0.5) < 0.08 && cup.loud > 4 * still.loud, "the cup breaks when the rules say so");
    check(std::abs(stick.at - 0.5) < 0.08 && stick.loud > 4 * still.loud, "one hears her stick beside one");
}
}  // namespace

int main() {
    std::vector<Wave> all;
    bool climbs = true, creaks = true, falls = true, knocks = true;
    for (int k = 0; k < 4; k++) {
        const Wave tea = pour(k), opens = gate(k, false), shuts = gate(k, true), knock = stick(k), foot = make_sound(kEarthSteps + k);
        const double first = middle(tea, 0.25, 0.95), last = middle(tea, 1.75, 2.45);
        climbs = climbs && last > 1.2 * first;
        const double sings = part(opens, 0.15, 1.1, 700, 1400), below = part(opens, 0.15, 1.1, 20, 400), blow = part(shuts, 0.63, 0.75, 20, 400), before = part(shuts, 0.05, 0.6, 20, 400);
        creaks = creaks && sings > below + 6;
        falls = falls && blow > before + 15 && blow > below + 15;
        const double hers = middle(knock, 0, 0.3), feet = middle(foot, 0, 0.3);
        const double small = part(knock, 0, 0.1, 400, 20000), wet = part(knock, 0.15, 0.25, 400, 20000);  // what a small speaker gives of the knock, and of the earth that lets go
        knocks = knocks && hers < 0.7 * feet && small > wet + 10;
        printf("tea %5.0f Hz, then %5.0f   gate sings %5.1f dB, below that %5.1f, falls shut %5.1f after %5.1f   stick %4.0f Hz, foot %4.0f, above 400 Hz the stick has %5.1f dB and then %5.1f\n", first, last, sings, below, blow, before, hers, feet, small, wet);
        for (const Wave& one : {tea, opens, shuts, knock, sugar(k), cup_down(k), goat(k)}) all.push_back(one);
    }
    const Wave breaks = cup_breaks();
    all.push_back(breaks);
    const double quiet = lasts(breaks), still = whole(breaks, 0.5, 0.9), hit = whole(breaks, 0, 0.1), cup = whole(cup_down(0), 0, 0.1);
    printf("the cup breaks with %.1f dB, set down it has %.1f. Its shards still have %.1f after half a second, and it is quiet after %.2f s\n", hit, cup, still, quiet);
    float most = 0, seam = 0;
    for (const Wave& one : all) {
        for (const float part : one) most = std::max(most, std::abs(part));
        seam = std::max({seam, std::abs(one.front()), std::abs(one.back())});
    }
    printf("the highest peak is %.2f, and at a beginning or an end there is at most %.4f\n", static_cast<double>(most), static_cast<double>(seam));
    check(climbs, "the tone of the tea climbs while the cup fills");
    check(creaks, "a gate that opens sings and does not knock");
    check(falls, "one that shuts ends with a blow");
    check(knocks, "her stick is lower than a foot on the same earth, and a small speaker gives its knock, too");
    check(hit > cup + 3 && still > hit - 35, "a cup that breaks is louder than one that is set down, and its shards go on for a while");
    check(quiet > 0.8 && quiet < 1.4, "after about a second it is quiet");
    check(most < 0.95f && seam < 0.01f, "nothing is cut off, and nothing begins or ends with a click");
    yard();
    printf("%d wrong\n", wrong);
    return wrong ? 1 : 0;
}
