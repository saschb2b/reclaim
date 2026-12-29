// Give her the same time to run from the first sign and from the first flame.
#include "play.h"

using namespace reclaim;
using beyond::check;

namespace {

Play throw_back(int seed) {
    Play g(seed);
    g.start_heath();
    g.clock = 0.2;
    g.blow(0);
    g.wolves.clear();
    g.put(700, 700);
    g.hero.dir = kPi;
    g.press(button(&Input::ember));
    check(g.wait(3, [&] { return !g.smoke.empty(); }), "the first grass smokes");
    return g;
}

bool hit(Play g, bool from_flame, int& flights, int& short_signs) {
    if (from_flame) check(g.wait(2, [&] { return !g.burning.empty(); }), "the grass catches");
    const int hp = g.hero.hp;
    std::vector<int> warned(g.land.cells(), -1);
    for (int step = 0; step < 300; step++) {
        for (const Smoke& one : g.smoke) {
            int& since = warned[static_cast<size_t>(one.cell)];
            if (since == -1) since = step;
        }
        for (const Ember& one : g.embers) {
            if (!from_flame && one.left == kFireWarning) {
                flights++;
                const int cell = g.land.at(one.to.x, one.to.y);
                if (cell >= 0 && warned[static_cast<size_t>(cell)] < 0) warned[static_cast<size_t>(cell)] = step;
            }
        }
        g.press(step < 48 ? Input{} : Input{1, 0});
        if (!from_flame) {
            for (const int cell : g.burning) {
                int& since = warned[static_cast<size_t>(cell)];
                if (since == -2) continue;
                if (since < 0 || step + 1 - since < 30) short_signs++;
                since = -2;
            }
        }
    }
    return g.hero.hp < hp;
}

// A hunter is already running at her. Throw into its path.
int chased() {
    int fled = 0;
    for (int seed = 1; seed <= 40; seed++) {
        Play g(seed);
        g.start_heath();
        g.clock = 0.2;
        g.blow(0);
        g.put(700, 700);
        g.hero.dir = 0;
        g.wolves.resize(1);
        auto& w = g.wolves.front();
        w.x = 820 + seed * 3, w.y = 700 + 48 * (g.dice.roll() - 0.5);
        w.post = {w.x, w.y}, w.state = Beast::kChase, w.dir = kPi;
        w.aim = {g.hero.x, g.hero.y}, w.has_aim = true;
        g.press(button(&Input::ember));
        g.wait(3, [&] { return w.state == Beast::kFlee || g.hero.hp < kHearts; });
        fled += w.state == Beast::kFlee && g.hero.hp == kHearts;
    }
    printf("Hunts turned before a wound %d/40.\n", fled);
    return fled;
}

void run() {
    int early = 0, late = 0, flights = 0, short_signs = 0;
    for (int seed = 1; seed <= 60; seed++) {
        const Play g = throw_back(seed);
        early += hit(g, false, flights, short_signs);
        late += hit(g, true, flights, short_signs);
    }
    printf("Hit after 0.8 seconds from smoke %d/60, from flame %d/60. Flights %d. Short signs %d.\n", early, late, flights, short_signs);
    check(early < 20 && late < 20, "she has time to run");
    check(flights > 0 && !short_signs, "the wind shows every leap half a second ahead");
}
}  // namespace

int main() {
    chased();
    run();
    return beyond::result();
}
