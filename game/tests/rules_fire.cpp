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
    size_t launched[30] = {};
    std::vector<int> warned(g.land.cells(), -1);
    for (int step = 0; step < 300; step++) {
        for (const Smoke& one : g.smoke) {
            int& since = warned[static_cast<size_t>(one.cell)];
            if (since == -1) since = step;
        }
        launched[step % 30] = 0;
        for (const Ember& one : g.embers) {
            if (!from_flame && one.left == kFireWarning) {
                flights++;
                launched[step % 30]++;
                const int cell = g.land.at(one.to.x, one.to.y);
                if (cell >= 0 && warned[static_cast<size_t>(cell)] == -1) warned[static_cast<size_t>(cell)] = step;
            }
        }
        size_t in_air = 0;
        for (size_t count : launched) in_air += count;
        if (!from_flame && g.embers.size() != in_air) short_signs++;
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

// A hunter comes across the grass west of the lake. Throw into its path.
int chased() {
    int fled = 0;
    for (int seed = 1; seed <= 40; seed++) {
        Play g(seed);
        g.start_heath();
        g.clock = 0.2;
        g.blow(0);
        g.put(510, 700);
        g.hero.dir = 0;
        g.wolves.resize(1);
        auto& w = g.wolves.front();
        w.x = 630 + seed * 3, w.y = 700 + 48 * (g.dice.roll() - 0.5);
        w.post = {w.x, w.y}, w.state = Beast::kChase, w.dir = kPi;
        w.aim = {g.hero.x, g.hero.y}, w.has_aim = true;
        g.press(button(&Input::ember));
        g.wait(3, [&] { return w.state == Beast::kFlee || g.hero.hp < kHearts; });
        fled += w.state == Beast::kFlee && g.hero.hp == kHearts;
    }
    printf("Hunts turned before a wound %d/40.\n", fled);
    return fled;
}

void signs() {
    Play g = throw_back(7);
    check(g.burning.empty(), "the cast warns before burning");
    if (g.smoke.empty()) return;
    const int first = g.smoke.front().cell;
    g.awake = true, g.wake = 1.5;
    g.press();
    check(g.smoke.empty() && g.fire[static_cast<size_t>(first)] == 0, "wet grass loses its smoke without catching");

    // Even a wind-fed fire on wet grass must wait for another flying ember.
    const Point place = g.land.middle(first);
    check(g.kindle(place.x, place.y, 1, 1) == 1, "an ember can still light wet grass directly");
    check(!g.wait(2, [&] { return !g.smoke.empty() || !g.embers.empty() || g.burning.size() > 1; }),
          "wet ground cannot pass the heat on");

    g = throw_back(11);
    g.sleep_until(0.65);
    g.wait(5, [&] { return !g.cut.on(); });
    check(g.smoke.empty() && g.embers.empty() && g.burning.empty(), "no fire waits for her to wake up");

    g = Play(2);
    g.start_heath();
    g.blow(0);
    g.put(700, 700);
    g.on[kWind] = kEmber;
    g.hero.dir = 0;
    g.press(button(&Input::ember));
    if (!g.wait(2, [&] { return !g.embers.empty(); })) {
        check(false, "the wind piece throws an ember");
        return;
    }
    const Ember first_flight = g.embers.front();
    const auto at = [&](double part) {
        const Point here = g.embers.front().at();
        return length(here.x - lerp(first_flight.from.x, first_flight.to.x, part),
                      here.y - lerp(first_flight.from.y, first_flight.to.y, part)) < 0.001;
    };
    check(at(0), "the first picture starts at the source");
    g.land.each(first_flight.to.x, first_flight.to.y, 10, [&](int cell, double, double) {
        g.land.grass[static_cast<size_t>(cell)] = g.land.full[static_cast<size_t>(cell)] = 0;
    });
    g.run(0.25);
    check(!g.embers.empty() && at(0.5), "the ember is halfway across after a quarter second");
    g.run(14 / 60.0);
    check(!g.embers.empty() && at(29 / 30.0), "the ember can still be seen over bare ground");
    g.press();
    check((g.embers.empty() || !at(1)) && g.fire[static_cast<size_t>(g.land.at(first_flight.to.x, first_flight.to.y))] == 0,
          "it goes out where nothing grows");
}

void run() {
    int early = 0, late = 0, flights = 0, short_signs = 0;
    for (int seed = 1; seed <= 60; seed++) {
        const Play g = throw_back(seed);
        early += hit(g, false, flights, short_signs);
        late += hit(g, true, flights, short_signs);
    }
    printf("Hit after 0.8 seconds from smoke %d/60, from flame %d/60. Flights %d. Short signs %d.\n", early, late, flights, short_signs);
    check(early < 20, "she has time to run after the first smoke");
    check(flights > 0 && !short_signs, "the wind shows every leap half a second ahead");
}
}  // namespace

int main() {
    signs();
    check(chased() == 40, "a hunter turns at the smoke before biting");
    run();
    return beyond::result();
}
