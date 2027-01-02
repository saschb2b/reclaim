// What one hears of a raft of leaves that will go: nothing for a long time, then single bubbles, then more, and at last the water that closes over it. Both are soft.
#include <cstdio>

#include "game/look/growing.h"
#include "game/rules/rules.h"
#include "game/sound/raft.h"
#include "game/sound/sounds.h"
#include "game/sound/tape.h"
#include "game/tests/loudness.h"

using namespace reclaim;

namespace {
int wrong = 0;
void check(bool right, const char* what) {
    printf("%s  %s\n", right ? "right" : "WRONG", what);
    if (!right) wrong++;
}

constexpr double kBegins = 6, kAfter = 1.5;  // seconds that the raft has left at first, and that one listens after its end

// Every hundredth of a second, from the moment when it has kBegins left. Without a raft one hears what the wind does there.
std::vector<double> listen(Sounds& sounds, Rules& rules, double wind, double over, int rafts) {
    Tape tape;
    size_t from = 0;
    rules.growth.clear();
    for (int i = -120; i < static_cast<int>((kBegins + kAfter) * 60); i++) {
        if (i == 0) from = tape.samples().size() / 2;
        const double left = kBegins - i / 60.0;
        rules.growth.clear();
        if (rafts > 0 && left > 0) rules.growth.push_back({Growth::kRaft, rules.hero.x, rules.hero.y, 15, left, 14, 0, 0.4});
        if (rafts > 1) rules.growth.push_back({Growth::kRaft, rules.hero.x + 4, rules.hero.y, 15, left + 8, 14, 0, 0.4});
        rules.events.clear(), rules.heard.clear(), rules.wind.strong = wind;
        sounds.step(rules, 1.0 / 60, static_cast<float>(wind > 0 ? i + 120 : 0)), tape.step(sounds.mixer);
    }
    return loudness(tape, from, over);
}
// From so many seconds before its end to so many
double most_of(const std::vector<double>& of, double from, double to) {
    double high = -99;
    for (size_t i = static_cast<size_t>((kBegins - from) * 100); i < std::min(of.size(), static_cast<size_t>((kBegins - to) * 100)); i++) high = std::max(high, of[i]);
    return high;
}
// How much there is in all, as if it came at once
double sum_of(const std::vector<double>& of, double from, double to) {
    double sum = 0;
    for (size_t i = static_cast<size_t>((kBegins - from) * 100); i < std::min(of.size(), static_cast<size_t>((kBegins - to) * 100)); i++) sum += std::pow(10, of[i] / 10);
    return 10 * std::log10(sum / 100 / (from - to) + 1e-12);
}
double usual(std::vector<double> of) { return std::sort(of.begin(), of.end()), of[of.size() / 2]; }
}  // namespace

int main() {
    Sounds sounds;
    sounds.wait();
    Rules rules{7};
    rules.start_heath(true), rules.wolves.clear(), rules.sleepers.clear(), rules.people.clear(), rules.cut = {};

    double blow = 0;
    for (int i = 0; i < 8; i++) {
        Tape tape;
        size_t from = 0;
        for (int step = -60; step < 60; step++) {
            if (step == 0) from = tape.samples().size() / 2;
            rules.events.clear(), rules.heard.clear(), rules.wind.strong = 0;
            if (step == 0) rules.events.push_back({Event::kSweeps, rules.hero.x, rules.hero.y});
            if (step == 5) rules.events.push_back({Event::kHit, rules.hero.x + 24, rules.hero.y}), rules.events.back().blade = true;
            sounds.step(rules, 1.0 / 60, 0), tape.step(sounds.mixer);
        }
        blow = std::min(blow, most(loudness(tape, from)));
    }

    rules.hero.x = 880, rules.hero.y = 650;  // on the deep water of the green heath
    constexpr double kUsualWind = 0.85;      // as it blows most of the time (kMean in rules/wind.cpp)
    const double wind = usual(listen(sounds, rules, kUsualWind, 0.1, 0));
    printf("there the water is %.1f deep. A blow: at least %.1f LUFS. The usual wind: %.1f\n", rules.depth_at(rules.hero.x, rules.hero.y), blow, wind);

    constexpr double kWilts = RaftEnd::kWilts, kSinks = RaftEnd::kSinks, kHalf = (kWilts + kSinks) / 2;
    double before = -99, few = 0, many = 0, bubbles = 99, gulp = 99, loudest = -99, after = -99;
    constexpr int kTimes = 6;
    for (int i = 0; i < kTimes; i++) {
        const std::vector<double> quick = listen(sounds, rules, 0, 0.1, 1), slow = listen(sounds, rules, 0, 0.4, 1);
        before = std::max(before, most_of(quick, kBegins, kWilts + 0.02)), after = std::max(after, most_of(quick, -0.3, -kAfter));
        few += sum_of(quick, kWilts, kHalf) / kTimes, many += sum_of(quick, kHalf, kSinks) / kTimes;
        bubbles = std::min(bubbles, most_of(quick, kWilts, kSinks)), gulp = std::min(gulp, most_of(quick, kSinks - 0.2, 0));
        loudest = std::max(loudest, most(slow));
    }
    const double carried = most(listen(sounds, rules, 0, 0.1, 2));
    printf("before %.0f LUFS, bubbles at first %.1f and then %.1f, the clearest one %.1f over the wind, the gulp %.1f over it, both at least %.1f below a blow. After it %.0f. With another raft %.0f\n", before, few, many, bubbles - wind, gulp - wind, blow - loudest, after, carried);
    check(rules.depth_at(rules.hero.x, rules.hero.y) > 0, "she is on the water");
    check(before < -65, "as long as it holds, nothing is heard of it");
    check(many > few + 3, "the bubbles are few at first, and then more");
    check(bubbles - wind > 3 && gulp - wind > 5, "one hears both over the usual wind");
    check(loudest < blow - 8, "and both are soft");
    check(after < -60, "then it is over");
    check(carried < -65, "and as long as another raft carries her there, nothing is heard");
    printf("%d wrong\n", wrong);
    return wrong ? 1 : 0;
}
