// Where she stands still and sees far over the land.
#include "play.h"

using namespace reclaim;
using beyond::check;

int main() {
    Play g(1);
    g.start_heath();
    g.wolves.clear();
    check(!g.land.lookouts.empty(), "the heath has a lookout");
    const Point at = g.land.lookouts.front();
    check(!g.is_blocked(at.x, at.y, Rules::kAsHero), "one can stand there");
    g.hero.x = at.x, g.hero.y = at.y, g.hero.still = 0;
    const auto wait = [&](double seconds) { for (int i = 0; i < std::lrint(seconds * 60); i++) g.step(1.0 / 60, {}); };
    wait(0.5);
    check(!g.looks_out(), "not at once: whoever only stops for a moment keeps the usual picture");
    wait(1.5);
    check(g.looks_out(), "after a while she looks out");
    check(std::fabs(turn(g.hero.dir, -kPi / 2)) < 0.1, "to the north, so one sees her from behind");
    Input walks;
    walks.x = 1;
    g.step(1.0 / 60, walks);
    check(!g.looks_out(), "her first step ends it");
    g.hero.x = at.x + 60, g.hero.y = at.y;
    wait(3);
    check(!g.looks_out(), "beside it nothing happens");
    return beyond::result();
}
