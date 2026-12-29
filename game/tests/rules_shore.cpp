// One foot on the bank, one on the last leaf. Both need a place when it goes.
#include "play.h"

using namespace reclaim;
using beyond::check;

int main() {
    int walked = 0, swam = 0;
    for (int seed = 1; seed <= 40; seed++) {
        Play g(seed);
        g.start_heath(true);
        g.leaves.clear();
        const double x = 952 + 24 * g.dice.roll(), y = 614.2 + g.dice.roll();
        g.growth.push_back({Growth::kRaft, x, y, 15, 0.025, 14});
        g.put(x, y);
        g.press();
        g.run(0.5, {0, -1});
        walked += g.hero.y < 600 && g.hero.hp == kHearts && g.fits(g.hero.x, g.hero.y, 5, Rules::kOnFoot);

        // Taper fell while the old one was still on the isle. It has to swim home.
        g.wake_old();
        Beast& one = g.old.front();
        one.x = 976 + 8 * g.dice.roll(), one.y = 746 + 6 * g.dice.roll();
        one.state = Beast::kStuck, one.under = false;
        g.hero.hp = 0, g.dead = 0.01;
        g.press();
        swam += g.wait(3, [&] { return length(one.x - kBed.x, one.y - kBed.y) < 16; });
    }
    printf("Walked off the last leaf %d/40. Swam back from the isle %d/40.\n", walked, swam);
    check(walked == 40, "a step away from the water still works");
    check(swam == 40, "the old one can come back after she falls");
    return beyond::result();
}
