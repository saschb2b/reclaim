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

// The sound of it, as loud as it is to an ear, and how much of it there is where the bubbles and the gulp sing. Every hundredth of a second and over a tenth,
// from the moment when it has kBegins left. Without a raft one hears what the wind does there.
struct Heard { std::vector<double> all, sings; };
std::vector<double> between(const Tape& tape, size_t from, double low, double high) {
    struct Pass { double b0, b1, b2, a1, a2, x1 = 0, x2 = 0, y1 = 0, y2 = 0;
        double step(double x) { const double y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2; x2 = x1, x1 = x, y2 = y1, y1 = y; return y; } };
    const auto edge = [](double hertz, bool is_low) {  // the usual two poles
        const double w = kTau * hertz / Tape::kSpeed, c = std::cos(w), a = std::sin(w) * std::sqrt(0.5), b = is_low ? 1 + c : 1 - c;
        return Pass{b / 2 / (1 + a), (is_low ? -b : b) / (1 + a), b / 2 / (1 + a), -2 * c / (1 + a), (1 - a) / (1 + a)};
    };
    constexpr size_t kPart = Tape::kSpeed / 100;
    std::vector<double> parts, to;
    Pass passes[2][4] = {{edge(low, true), edge(low, true), edge(high, false), edge(high, false)}, {edge(low, true), edge(low, true), edge(high, false), edge(high, false)}};
    const auto& all = tape.samples();
    for (size_t i = 0; i + 1 < all.size(); i += 2) {
        if (i / 2 % kPart == 0) parts.push_back(0);
        for (const size_t side : {size_t{0}, size_t{1}}) {
            double x = all[i + side] / 32768.0;
            for (Pass& pass : passes[side]) x = pass.step(x);
            parts.back() += x * x / kPart;
        }
    }
    for (size_t p = std::max<size_t>(from / kPart, 10); p <= parts.size(); p++) {
        double sum = 0;
        for (size_t k = p - 10; k < p; k++) sum += parts[k] / 10;
        to.push_back(10 * std::log10(sum + 1e-12));
    }
    return to;
}
Heard listen(Sounds& sounds, Rules& rules, double wind, int rafts, double over = 0.1) {
    Tape tape;
    size_t from = 0;
    for (int i = -240; i < static_cast<int>((kBegins + kAfter) * 60); i++) {
        if (i == 0) from = tape.samples().size() / 2;
        const double left = kBegins - i / 60.0;
        rules.growth.clear();
        if (rafts > 0 && left > 0) rules.growth.push_back({Growth::kRaft, rules.hero.x, rules.hero.y, 15, left, 14, 0, 0.4});
        if (rafts > 1) rules.growth.push_back({Growth::kRaft, rules.hero.x + 4, rules.hero.y, 15, left + 8, 14, 0, 0.4});
        rules.events.clear(), rules.heard.clear(), rules.wind.strong = wind;
        sounds.step(rules, 1.0 / 60, static_cast<float>(wind > 0 ? i + 240 : 0)), tape.step(sounds.mixer);
    }
    return {loudness(tape, from, over), between(tape, from, 400, 1500)};
}
// From so many seconds before its end to so many
double most_of(const std::vector<double>& of, double from, double to) {
    double high = -99;
    for (size_t i = static_cast<size_t>((kBegins - from) * 100); i < std::min(of.size(), static_cast<size_t>((kBegins - to) * 100)); i++) high = std::max(high, of[i]);
    return high;
}
double mean_of(const std::vector<double>& of, double from, double to) {
    double sum = 0, n = 0;
    for (size_t i = static_cast<size_t>((kBegins - from) * 100); i < std::min(of.size(), static_cast<size_t>((kBegins - to) * 100)); i++) sum += std::pow(10, of[i] / 10), n++;
    return 10 * std::log10(sum / n + 1e-12);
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
    const Heard windy = listen(sounds, rules, kUsualWind, 0), still = listen(sounds, rules, 0, 0);
    const double wind = usual(windy.sings), nothing = most(still.all);
    printf("there the water is %.1f deep. A blow: at least %.1f LUFS. The usual wind: %.1f, and %.1f dB where the bubbles sing. Without wind: at most %.1f LUFS\n", rules.depth_at(rules.hero.x, rules.hero.y), blow, usual(windy.all), wind, nothing);

    constexpr double kWilts = RaftEnd::kWilts, kSinks = RaftEnd::kSinks, kHalf = (kWilts + kSinks) / 2;
    double before = -99, few = 0, many = 0, first = 99, later = 99, gulp = 99, loudest = -99, after = -99;
    constexpr int kTimes = 6;
    for (int i = 0; i < kTimes; i++) {
        const Heard one = listen(sounds, rules, 0, 1);
        before = std::max(before, most_of(one.all, kBegins, kWilts + 0.02)), after = std::max(after, most_of(one.all, -0.4, -kAfter));
        few += mean_of(one.sings, kWilts, kHalf) / kTimes, many += mean_of(one.sings, kHalf, kSinks) / kTimes;
        std::vector<double> over = one.sings;  // the wind as it is at that moment, a tenth of a second late
        for (size_t k = 0; k < over.size(); k++) over[k] -= wind + 20 * std::log10(1 - kWindLeaves * smooth(kWilts, kWilts - kWindTakes, kBegins - static_cast<double>(k) / 100 + 0.1));
        first = std::min(first, most_of(over, kWilts, kHalf)), later = std::min(later, most_of(over, kHalf, kSinks)), gulp = std::min(gulp, most_of(over, kSinks - 0.2, 0));
        loudest = std::max(loudest, most(listen(sounds, rules, 0, 1, 0.4).all));
    }
    const double carried = most(listen(sounds, rules, 0, 2).all), blows_on = usual(listen(sounds, rules, kUsualWind, 2).sings);
    printf("before %.1f LUFS, after it %.1f, with another raft %.1f. The bubbles have %.1f dB at first and then %.1f\n", before, after, carried, few, many);
    printf("over the wind, where they sing: the first bubbles %.1f dB, the later ones %.1f, the gulp %.1f. The loudest moment lies %.1f below a blow\n", first, later, gulp, blow - loudest);
    check(rules.depth_at(rules.hero.x, rules.hero.y) > 0, "she is on the water");
    check(before < nothing + 2, "as long as it holds, nothing is heard of it");
    check(many > few + 3, "the bubbles are few at first, and then more");
    check(first > 0 && later > 3 && gulp > 3, "one hears them over the usual wind");
    check(loudest < blow - 6, "and they are soft");
    check(after < nothing + 2, "then it is over");
    check(carried < nothing + 2 && std::fabs(blows_on - wind) < 2, "and as long as another raft carries her there, nothing changes");
    printf("%d wrong\n", wrong);
    return wrong ? 1 : 0;
}
