// What her blade does, as numbers: when one hears it, how long, and that nobody can take one blow for another. Nobody hears anything here.
#include <algorithm>
#include <cmath>
#include <cstdio>

#include "game/sound/sounds.h"
#include "game/sound/tape.h"

using namespace reclaim;

namespace {

int wrong = 0;
void check(bool right, const char* what) {
    printf("%s  %s\n", right ? "right" : "WRONG", what);
    if (!right) wrong++;
}

struct Blow {
    double loud = 0, begins = 0, lasts = 0, low = 0, after = 0;  // dB, ms, ms until it is 30 dB down, dB of what lies below 200 Hz in the whole, and dB after 0.14 s
    int most = 0;
};

// `later` is how many steps after the swing the blade gets there. Without a swing it is a stone that hits.
Blow blow(std::initializer_list<Event::Kind> kinds, int bodies = 1, int later = 0, bool thrown = false) {
    constexpr int kTries = 6;
    Rules rules{7};
    Sounds sounds;
    Tape tape;
    sounds.wait();
    rules.start_heath(true);
    rules.wolves.clear(), rules.people.clear();
    rules.wind.strong = 0;
    rules.hero.x = 940, rules.hero.y = 420;
    rules.land.grass[static_cast<size_t>(rules.land.at(962, 420))] = 0;
    rules.hero.dir = 0;
    float steps = 0;
    const auto run = [&](int many) {
        for (int i = 0; i < many; i++) sounds.step(rules, 1.0 / 60, ++steps), tape.step(sounds.mixer), rules.events.clear();
    };
    rules.events.clear();
    run(120);
    Blow sum;
    for (int i = 0; i < kTries; i++) {
        const size_t from = tape.samples().size() / 2;
        for (const auto kind : kinds) {
            const bool on_her = kind == Event::kSweeps;
            if (!on_her && later && kind == Event::kHit) run(later);
            for (int k = 0; k < (on_her ? 1 : bodies); k++) rules.events.push_back({kind, rules.hero.x + (on_her ? 0 : 24 + k), rules.hero.y}), rules.events.back().blade = !on_her && !thrown;
            if (kind == Event::kYelp) for (Event& event : rules.events) event.last_hit = event.kind == Event::kHit;
        }
        run(90);
        const auto& all = tape.samples();
        const auto at = [&](size_t frame) { return (all[2 * (from + frame)] + all[2 * (from + frame) + 1]) / 65536.0; };
        const size_t frames = all.size() / 2 - from, part = Tape::kSpeed / 200;
        std::vector<double> parts;
        double whole = 0, low = 0, slow = 0, late = 0, begins = -1;
        for (size_t f = 0; f < frames; f++) {
            const double one = at(f);
            slow += (one - slow) * 0.028;  // what lies below 200 Hz
            whole += one * one, low += slow * slow;
            if (f > Tape::kSpeed * 14 / 100) late += one * one;
            if (begins < 0 && std::fabs(one) > 0.01) begins = 1000.0 * static_cast<double>(f) / Tape::kSpeed;
            if (f % part == 0) parts.push_back(0);
            parts.back() += one * one / static_cast<double>(part);
            sum.most = std::max({sum.most, std::abs(int(all[2 * (from + f)])), std::abs(int(all[2 * (from + f) + 1]))});
        }
        const double top = *std::max_element(parts.begin(), parts.end());
        size_t last = 0;
        for (size_t p = 0; p < parts.size(); p++) if (parts[p] > top / 1000) last = p;
        sum.loud += 10 * std::log10(top) / kTries, sum.begins += begins / kTries, sum.lasts += static_cast<double>(last + 1) * 5 / kTries;
        sum.low += 10 * std::log10(low / whole) / kTries, sum.after += 10 * std::log10(late / whole + 1e-9) / kTries;
    }
    return sum;
}

}  // namespace

int main() {
    const auto show = [](const char* name, const Blow& one) {
        printf("%-12s %6.1f dB, begins after %4.1f ms, is over after %4.0f ms, below 200 Hz %5.1f dB, after 0.14 s %5.1f dB, most %d\n", name, one.loud, one.begins, one.lasts, one.low, one.after, one.most);
    };
    const Blow air = blow({Event::kSweeps}), peat = blow({Event::kSweeps, Event::kHit}), stone = blow({Event::kSweeps, Event::kDull});
    const Blow last = blow({Event::kSweeps, Event::kHit, Event::kYelp}), crowd = blow({Event::kSweeps, Event::kHit}, 5), alone = blow({Event::kHit}, 1, 0, true), late = blow({Event::kSweeps, Event::kHit}, 1, 13), both = blow({Event::kSweeps, Event::kHit}, 1, 5, true);
    show("a miss", air), show("into peat", peat), show("on stone", stone), show("the last", last), show("through five", crowd), show("a throw hits", alone), show("a late hit", late), show("a throw meanwhile", both);
    check(peat.begins < 5 && stone.begins < 5 && last.begins < 5, "a blow is heard in the step in which the blade touches");
    check(peat.lasts > 60 && peat.lasts < 200, "it lasts about as long as the two stand still");
    check(peat.loud > air.loud + 4, "a hit is louder than a miss");
    check(peat.low > stone.low + 5, "peat is low and stone is not");
    check(last.after > peat.after + 5, "after the last one something falls");
    check(std::fabs(late.loud - peat.loud) < 1.5 && late.lasts < peat.lasts + 1000.0 * 13 / 60 + 20, "a blade that arrives later hits as hard");
    check(both.loud < late.loud - 2, "a stone that hits while she swings is no blow of her blade");
    check(crowd.loud > peat.loud && crowd.loud < peat.loud + 5, "one stroke through five is one blow");
    check(std::max({air.most, peat.most, stone.most, last.most, crowd.most}) < 20000, "nothing is cut off, even at the loudest setting");
    printf("%d wrong\n", wrong);
    return wrong ? 1 : 0;
}
