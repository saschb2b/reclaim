// Stay by the shore through sunset, then try the same evening with one shore after another dry.
#include "play.h"

using namespace reclaim;
using beyond::check;

namespace {

Play evening() {
    Play g(31);
    g.start_heath(true);
    g.clock = Rules::kLakeWalk - 0.1 / kDay;
    g.put(771, 675);
    return g;
}

void watch(const Play& base) {
    int bites = 0, all = 0, drinks = 0;
    double earliest = 1e9, latest = 0;
    double first = 0, sixth = 0;
    for (int seed = 0; seed < 40; seed++) {
        Play g = base;
        if (seed % 2) g.bring_all_water(0.42 + (seed - 1) * 0.005);
        g.blow(seed * kTau / 40);
        g.put(771 - seed % 5 * 3, 675 - seed % 4 * 3);
        bool drank[6] = {};
        bool noticed = false, together = false;
        double last = 0;
        for (int step = 0; step < 80 * 60; step++) {
            const int count = g.passed;
            g.press();
            if (g.passed != count) {
                if (!seed) printf("Board %d at %.2f, gap %.2f\n", g.passed, g.time, g.time - last);
                if (g.passed == 6) {
                    const double gap = g.time - last;
                    earliest = std::min(earliest, gap), latest = std::max(latest, gap);
                    check(std::abs(gap - 8) < 1, "the last one still comes late");
                }
                last = g.time;
            }
            together |= std::all_of(g.wolves.begin(), g.wolves.end(), [](const Beast& w) { return w.drinks; });
            for (const Beast& w : g.wolves) {
                if (w.drinks && !drank[w.k]) {
                    drank[w.k] = true, drinks++;
                    const double sunset = (g.clock - Rules::kSunset) * kDay;
                    if (!w.k) first += sunset, check(std::abs(sunset + 25) < 3, "the first drinks in sunlight");
                    if (w.k == kSnorer) sixth += sunset, check(std::abs(sunset - 20) < 4, "the sixth drinks in blue dusk");
                    if (!seed) printf("Drink %d at %.2f, %.0f %.0f\n", w.k, g.time, w.x, w.y);
                }
                noticed |= w.hunts() || w.ear.follows || w.suspects > 0;
            }
        }
        bites += kHearts - g.hero.hp;
        bool slept = true;
        for (const Beast& w : g.wolves) {
            if (!seed) printf("Hill %d %.1f %.1f trip %d bend %d state %d\n", w.k, w.x, w.y, int(w.trip), w.next, int(w.state));
            slept &= drank[w.k] && w.trip == Beast::kShore && w.state == Beast::kSleep;
        }
        if (!slept) for (const Beast& w : g.wolves) if (w.trip != Beast::kShore)
            printf("Missed %d at seed %d: %.0f %.0f trip %d bend %d going to %.0f %.0f\n", w.k, seed, w.x, w.y, int(w.trip), w.next, w.destination.x, w.destination.y);
        all += together && slept && !noticed && g.passed == 6;
        if (!seed) {
            for (const Person& p : g.people) {
                printf("Watcher %d %.0f %.0f\n", int(p.kind), p.x, p.y);
                check(!p.inside && !p.seat && !p.walks && p.x >= 380 && p.x <= g.people[1].x, "Fenna leads the four towards the lake");
            }
            g.run((Rules::kDawn - g.clock) * kDay + 4);
            for (const Beast& w : g.wolves) check(w.state == Beast::kSleep && w.trip == Beast::kShore, "still at the lake at dawn");
        }
    }
    printf("Mean first and last drinks relative to sunset %.2f and %.2f seconds\n", first / 40, sixth / 40);
    printf("The last gap lasted %.2f to %.2f seconds\n", earliest, latest);
    printf("At the shore %d/40 quiet evenings, %d bites, %d/240 drank\n", all, bites, drinks);
    check(all == 40 && !bites && drinks == 240, "all six drink and lie down beside her");
}

void too_soon(Play g) {
    g.bring_all_water(0.1);
    Play slept = g;
    slept.sleep_until(0.62);
    slept.run(3);
    for (const Beast& w : slept.wolves) check(w.trip == Beast::kBed, "sleeping through the walk still asks how high the water was then");
    g.run(90);
    for (const Beast& w : g.wolves) check(w.trip == Beast::kBed && w.state == Beast::kSleep, "the water came too late for this walk");
    g.sleep_until(0.04);
    g.run(3);
    g.clock = Rules::kLakeWalk - 0.1 / kDay;
    g.run(80);
    for (const Beast& w : g.wolves) check(w.trip == Beast::kShore && w.state == Beast::kSleep, "they come the next evening");
}

void rising(Play g) {
    g.bring_all_water(0.42);
    bool drank[6] = {};
    for (int step = 0; step < 80 * 60; step++) {
        g.press();
        for (const Beast& w : g.wolves) if (w.drinks && !drank[w.k]) {
            drank[w.k] = true;
            printf("Rising bank %d %.0f %.0f at %.2f days\n", w.k, w.x, w.y, g.wake);
            check(g.depth_at(w.x + 15 * std::cos(w.dir), w.y + 15 * std::sin(w.dir)) > 0.05, "a drink reaches the moving water");
        }
    }
    for (const Beast& w : g.wolves) check(drank[w.k] && w.trip == Beast::kShore && w.state == Beast::kSleep, "all six find the rising lake");
}

void missed(Play g) {
    g.run(28);
    g.sleep_until(0.62);
    g.run(3);
    for (const Beast& w : g.wolves) check(w.trip == Beast::kShore && w.state == Beast::kSleep && w.x < 930, "sleeping during the walk leaves all six on the bank");
}

void levels(Play g) {
    g.sleep_until(0.62);
    g.run(18);
    for (int lost = 0; lost <= 6; lost++) {
        Play level = g;
        level.sink_lake(lost);
        level.run(2);
        int hunting = 0;
        for (const Beast& w : level.wolves) hunting += w.trip == Beast::kRange;
        printf("Shores lost %d, hunters %d\n", lost, hunting);
        check(hunting == lost, "one hunter for each shore");
    }
    g.sleep_until(0.04);
    g.run(3);
    for (const Beast& w : g.wolves) check(w.trip == Beast::kShore && w.state == Beast::kSleep, "sleeping through the night leaves them at the lake");
}

// One shore lower the six walk further down to drink. What swam there is in the water again, and the brook still turns the wheel.
void lower(Play g) {
    const auto cells = [](const Play& of) { int n = 0; for (size_t i = 0; i < of.land.cells(); i++) n += of.depth_of(int(i)) > kDeep; return n; };
    const int full = cells(g);
    Play low = g;
    low.sink_lake(1);
    const int one = cells(low);
    printf("Deep cells %d, one shore lower %d\n", full, one);
    check(one < full * 0.8 && one > full * 0.3, "a shore less, and still a lake");
    check(low.turns_mill() && low.depth_at(508, 726) < 0.05, "the brook runs on, the ditch lies dry");
    low.sink_lake(0);
    check(low.land.shores_lost == 1, "it does not fill again by itself");
    for (const Leaf& leaf : low.leaves) check(low.depth_at(leaf.x, leaf.y) >= 0.3, "no leaf lies on the mud");
    for (const Beast& f : low.sleepers) check(low.depth_at(f.post.x, f.post.y) >= 0.12, "what sleeps in the mud has water over it");
    bool drank[6] = {};
    for (int step = 0; step < 80 * 60; step++) {
        low.press();
        for (const Beast& w : low.wolves) if (w.drinks && !drank[w.k]) {
            drank[w.k] = true;
            printf("Lower bank %d %.0f %.0f, %.0f inside the old shore\n", w.k, w.x, w.y, water_at(w.x, w.y).inside);
            check(low.depth_at(w.x + 15 * std::cos(w.dir), w.y + 15 * std::sin(w.dir)) > 0.05, "they drink from the water and not from the mud");
        }
    }
    for (const bool one_drank : drank) check(one_drank, "all six find the lower shore");
}

void strike(Play g) {
    auto& w = g.wolves.front();
    check(g.wait(50, [&] { return w.drinks; }), "the first begins to drink");
    g.put(w.x - 20, w.y);
    g.hero.dir = 0;
    g.press(button(&Input::sweep));
    check(g.wait(1, [&] { return w.hunts(); }) && w.hp < 4, "the one she struck defends itself");
    check(g.wait(10, [&] { return g.wolves[1].drinks; }), "the next one still drinks");
    for (const Beast& other : g.wolves) if (other.k) check(!other.hunts(), "no other hill comes to help");
}

}  // namespace

int main() {
    const Play base = evening();
    too_soon(base);
    rising(base);
    missed(base);
    levels(base);
    lower(base);
    strike(base);
    watch(base);
    return beyond::result();
}
