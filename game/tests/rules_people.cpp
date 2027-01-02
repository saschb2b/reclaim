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
            there = there && p.seat && length(p.x - kFire.x, p.y - kFire.y) < 40;
            for (const Person& other : g.people)
                if (&other != &p) check(length(p.x - other.x, p.y - other.y) > 24, "room between neighbours at the fire");
        }
        check(there, "before the sun goes, all four sit at the dry fire");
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
