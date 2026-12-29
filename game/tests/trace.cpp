// Prints what happens in a few plays, so that two versions of the rules can be compared line by line.
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "game/rules/rules.h"

using namespace reclaim;

int main(int argc, char** argv) {
    const int seed = argc > 1 ? std::atoi(argv[1]) : 7, seconds = argc > 3 ? std::atoi(argv[3]) : 60;
    const bool green = argc > 2 && !std::strcmp(argv[2], "green"), home = argc > 2 && !std::strcmp(argv[2], "home");
    Rules g(seed);
    if (home) g.start_home();
    else g.start_heath(green);
    if (green) g.have[kRoot] = true, g.garden = 2, g.wake_old();
    uint32_t r = static_cast<uint32_t>(seed) * 7919u;
    const auto dice = [&] { r = r * 1103515245u + 12345u; return r / 4294967296.0; };
    double dir = 0;
    for (int k = 0; k < seconds * 60; k++) {
        if (dice() < 0.02) dir = dice() * 6.283;
        if (!home && dice() < 0.002) {
            const double x = 200 + dice() * 1500, y = 200 + dice() * 850;
            if (g.fits(x, y, 6, Rules::kAsHero)) g.hero.x = x, g.hero.y = y, g.hero.safe = {x, y};
        }
        if (!home && dice() < 0.001) g.on[kWind] = static_cast<int8_t>(dice() * 4), g.on[kRoot] = static_cast<int8_t>(dice() * 4);
        Input in;
        in.x = std::cos(dir), in.y = std::sin(dir);
        in.sweep = dice() < 0.04, in.stone = dice() < 0.03, in.ember = dice() < 0.01, in.roll = dice() < 0.02, in.act = dice() < 0.03, in.hold = dice() < 0.5;
        g.events.clear();
        g.step(1.0 / 60, in);
        if (k % 30) continue;
        printf("%d seed %d hero %.4f %.4f %.3f hp %d wind %.3f %.3f puffs %d fires %d growth %d shots %d", k, g.dice.seed(), g.hero.x, g.hero.y, g.hero.dir, g.hero.hp, g.wind.a, g.wind.strong,
               static_cast<int>(g.puffs.size()), static_cast<int>(g.burning.size()), static_cast<int>(g.growth.size()), static_cast<int>(g.shots.size()));
        for (const Beast& w : g.wolves) printf(" w %.3f %.3f %d", w.x, w.y, w.hp);
        for (const Beast& w : g.sleepers) printf(" m %.3f %.3f %d", w.x, w.y, w.hp);
        for (const Beast& w : g.old) printf(" o %.3f %.3f %d", w.x, w.y, w.hp);
        for (const Person& p : g.people) printf(" p %.3f %.3f", p.x, p.y);
        printf(" story %d\n", g.story.at);
    }
    return 0;
}
