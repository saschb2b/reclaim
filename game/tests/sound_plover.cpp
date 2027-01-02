// What the small one says. One hears each call over the usual wind from where it really stands, each says it in its own way, and none is as loud as a blow.
#include <cstdio>
#include <functional>

#include "game/rules/small_one.h"
#include "game/sound/plover.h"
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

std::vector<double> play(Sounds& sounds, Rules& rules, double seconds, double wind, double over, const std::function<void(int step)>& change = [](int) {}) {
    Tape tape;
    size_t from = 0;
    for (int i = -180; i < static_cast<int>(seconds * 60); i++) {
        if (i == 0) from = tape.samples().size() / 2;
        rules.events.clear(), rules.heard.clear(), rules.wind.strong = wind;
        if (i >= 0) change(i);
        sounds.step(rules, 1.0 / 60, static_cast<float>(wind > 0 ? i + 180 : 0)), tape.step(sounds.mixer);
    }
    return loudness(tape, from, over);
}
double usual(std::vector<double> of) { return std::sort(of.begin(), of.end()), of[of.size() / 2]; }

// Where the tone lies from one moment to the next, by how often it crosses the middle
double hertz(const Wave& of, double from, double to) {
    int turns = 0;
    for (size_t i = static_cast<size_t>(from * kRate) + 1; i < static_cast<size_t>(to * kRate) && i < of.size(); i++) turns += of[i - 1] < 0 && of[i] >= 0;
    return turns / (to - from);
}
}  // namespace

int main() {
    Sounds sounds;
    sounds.wait();
    Rules rules{7};
    rules.start_heath(), rules.wolves.clear(), rules.people.clear(), rules.cut = {};
    SmallOne small;
    small.step(rules, 1.0 / 60);
    sounds.crust.on = &small;

    double blow = 0;
    for (int i = 0; i < 12; i++) blow = std::min(blow, most(play(sounds, rules, 1, 0, 0.4, [&](int step) {
        if (step == 0) rules.events.push_back({Event::kSweeps, rules.hero.x, rules.hero.y});
        if (step == 5) rules.events.push_back({Event::kHit, rules.hero.x + 24, rules.hero.y}), rules.events.back().blade = true;
    })));
    constexpr double kUsualWind = 0.85;  // as it blows most of the time (kMean in rules/wind.cpp)
    const double wind = usual(play(sounds, rules, 12, kUsualWind, 0.1));
    printf("a blow that lands: at least %.1f LUFS. The usual wind: %.1f\n", blow, wind);

    // So far from her it is when it says that (rules/small_one.cpp): beside her, at the thing, before it hides, asleep, and at somebody whom it pulls.
    constexpr struct { const char* name; double far; } kCalls[] = {{"I found you", 24}, {"I see something", 70}, {"I am afraid", 24}, {"all is well", 24}, {"effort", 50}};
    double least = 99, loudest = -99;
    bool lasts = true;
    for (int call = 0; call < SmallOne::kCalls; call++) {
        double heard = 99, loud = -99;
        for (int i = 0; i < 6; i++) {
            const auto says = [&](int step) { if (step == 6) small.call = static_cast<SmallOne::Call>(call), small.calls++; };
            small.x = rules.hero.x + (i % 2 ? kCalls[call].far : -kCalls[call].far), small.y = rules.hero.y;
            heard = std::min(heard, most(play(sounds, rules, 1, 0, 0.1, says)) - wind);
            small.x = rules.hero.x + 13;  // as near as it gets
            loud = std::max(loud, most(play(sounds, rules, 1, 0, 0.4, says)));
        }
        const Wave one = plover(static_cast<SmallOne::Call>(call), 0);
        double end = 0;
        for (size_t i = 0; i < one.size(); i++) if (std::fabs(one[i]) > 0.001f) end = static_cast<double>(i) / kRate - 0.03;
        lasts = lasts && std::fabs(end - SmallOne::kCallLasts[call]) < 0.05;
        printf("%-16s from %2.0f pixels away %4.1f dB over the wind. Beside her %5.1f dB below a blow. It lasts %.2f s\n", kCalls[call].name, kCalls[call].far, heard, blow - loud, end);
        least = std::min(least, heard), loudest = std::max(loudest, loud);
    }
    check(least > 5, "one hears each call over the usual wind from where it stands");
    check(loudest < blow - 3, "none is as loud as a blow");
    check(lasts, "each lasts as long as the rules say, so that its head can go with it");
    const Wave afraid = plover(SmallOne::kIsAfraid, 0), well = plover(SmallOne::kIsWell, 0);
    printf("afraid: %.0f Hz and then %.0f. All is well: %.0f Hz and then %.0f\n", hertz(afraid, 0.20, 0.25), hertz(afraid, 0.41, 0.46), hertz(well, 0.235, 0.255), hertz(well, 0.29, 0.31));
    check(hertz(afraid, 0.20, 0.25) > hertz(afraid, 0.41, 0.46) + 500, "fear falls");
    check(hertz(well, 0.29, 0.31) > hertz(well, 0.235, 0.255) + 200, "and when all is well it swings up");
    printf("%d wrong\n", wrong);
    return wrong ? 1 : 0;
}
