// The map follows Taper, even while the picture follows the water.
#include "play.h"

using namespace reclaim;
using beyond::check;

int main() {
    Play g(1);
    g.start_home();
    check(g.has_seen(kHouse.step.x, kHouse.step.y), "the step is known at home");
    check(g.seen.size() == g.land.cells() && !g.has_seen(-1, 200), "one flag per cell, none outside");
    g.start_heath();
    check(g.has_seen(30, 620) && !g.has_seen(kHouse.step.x, kHouse.step.y), "the yard has its own map");
    check(g.has_seen(236, 620) && !g.has_seen(244, 620), "210 to either side");
    check(g.has_seen(28, 748) && !g.has_seen(28, 756) && !g.has_seen(228, 740), "135 up and down, rounded at the corners");
    check(!g.has_seen(kFire.x, kFire.y), "nothing tells the way to the fire");
    check(g.walk(300, 848) && g.has_seen(kFire.x, kFire.y), "the fire is known after walking there");
    g.put(1230, 345);
    g.press();
    g.place_ashes();
    g.run(30);
    check(g.has_seen(30, 620) && g.has_seen(kFire.x, kFire.y) && g.has_seen(kSpring.x, kSpring.y), "water keeps the walk");
    check(!g.has_seen(kPod.x, kPod.y), "the camera alone cannot uncover the isle");
    g.start_heath(true);
    check(g.has_seen(g.hero.x, g.hero.y) && !g.has_seen(30, 620), "a new journey only knows its start");
    printf("Heath %zu cells, %zu bytes on disk.\n", g.seen.size(), (g.seen.size() + 7) / 8);
    return beyond::result();
}
