// The people wait for morning to follow a turn of the wind.
#include "play.h"

using namespace reclaim;
using beyond::check;

int main() {
    {
        Play g(3);
        g.start_heath(false);
        g.clock = Rules::kToTheFire;
        g.run(15);
        bool there = g.clock < Rules::kSunset;
        for (const Person& p : g.people) {
            there = there && p.seat && length(p.x - kFire.x, p.y - kFire.y) < 56;
            for (const Person& other : g.people)
                if (&other != &p) check(length(p.x - other.x, p.y - other.y) > 24, "room between neighbours at the fire");
        }
        check(there, "before the sun goes, all four sit at the dry fire");
    }
    // Taper often rests just south of the fire, in Okka's way. The other places are on the seats and on the way of the others.
    for (const Point stands : {Point{300, 848}, Point{290, 845}, Point{316, 846}, Point{334, 841}, Point{288, 798}, Point{338, 802}}) {
        Play g(3);
        g.start_heath(false);
        g.clock = Rules::kGoRound - 20 / kDay;
        g.blow(0);
        g.put(stands.x, stands.y);
        g.run(19);
        check(g.clock < Rules::kGoRound && g.people.front().seat && g.people.front().x < kFire.x, "Okka sits west of the fire while the smoke goes east");
        double closest = 100, takes = 0;
        bool all = false, jumps = false;
        Point stool;
        g.stool_place(stool);
        for (; takes < 8 && !all; takes += 1.0 / 60) {
            g.press();
            closest = std::min(closest, length(g.people.front().x - stands.x, g.people.front().y - stands.y));
            const Point was = stool;
            jumps |= !g.stool_place(stool) || length(stool.x - was.x, stool.y - was.y) > 3;
            all = g.clock > Rules::kGoRound && std::all_of(g.people.begin(), g.people.end(), [](const Person& p) { return p.seat && p.x > kFire.x - 20; });
        }
        printf("Taper at %.0f %.0f: all sit east after %.1f s, Okka comes as near as %.1f pixels\n", stands.x, stands.y, takes - 1, closest);
        check(all && takes < 4.6, "all get past Taper, and sit again before the first hill");
        check(!jumps, "the stool comes along with Okka");
        check(length(g.hero.x - stands.x, g.hero.y - stands.y) < 1, "nobody pushes Taper");
    }
    // From the morning to the night: nobody sits where the smoke goes, and all sit again before the first hill comes by.
    for (const unsigned seed : {1u, 2u, 3u, 4u}) {
        Play g(seed);
        g.start_heath(false);
        g.put_near(300, 700);
        g.waits_for_okka = false;
        double smoke = 0, walks = 0;
        bool sat = false, passes = false, ready = false, on_wood = true;
        while (g.clock < 0.62 && !passes) {
            g.press();
            int sit = 0;
            bool is_lee = false;
            for (const Person& p : g.people) if (p.seat && length(p.x - kFire.x, p.y - kFire.y) < 56) sit++, is_lee |= (p.x - kFire.x) * std::cos(g.wind.a) > 4;
            if (g.clock > Rules::kToTheFire && is_lee) smoke += 1.0 / 60;
            sat |= sit == 4;
            if (sit == 4) for (const Person& p : g.people) on_wood &= Rules::to_wood({p.x, p.y}) < 6;  // figures.cpp
            if (sat && sit < 4) walks += 1.0 / 60;
            for (const Event& e : g.events) if (e.kind == Event::kPasses) passes = true, ready = sit == 4;
        }
        printf("Seed %u: %.1f s with somebody in the smoke, %.1f s on the way round the fire, %s when the first hill comes by\n", seed, smoke, walks, ready ? "all sit" : "not all sit");
        check(sat && smoke < 4, "nobody sits in the smoke for longer than a moment");
        check(on_wood, "a log or a stump is under everybody who sits at the fire");
        check(passes && ready && walks > 1, "they have walked round the fire before the first hill comes by");
    }
    for (bool green : {false, true}) {
        Play g(3);
        g.start_heath(green);
        g.clock = Rules::kSunset;
        g.blow(kPi);
        g.run(10);  // Gather at the fire before the first one passes.
        const auto before = g.people;
        bool still = true;
        for (int i = 0; i < 6 * 60; i++) {
            g.press();
            for (size_t j = 0; j < before.size(); j++) {
                const Person& p = g.people.at(j);
                if (p.walks || p.x != before[j].x || p.y != before[j].y || p.is_east != before[j].is_east) still = false;
            }
        }
        check(still, green ? "all stay at night on the green heath" : "all stay at night on the dry heath");
        g.clock = Rules::kDawn;
        g.run(12);
        for (const Person& p : g.people) {
            const Point at = p.seat ? p.east : p.west;
            check(!p.is_east && !p.walks && length(p.x - at.x, p.y - at.y) < 12, "in the morning each reaches the other side");
        }
    }
    return beyond::result();
}
