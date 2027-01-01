// Hold one direction past the eight ways to catch a foot on a square rock.
#include "play.h"

using namespace reclaim;
using beyond::check;

namespace {

Play rock() {
    Play g(1);
    g.start_heath();
    g.land.each(884, 516, 80, [&](int cell, double, double) { g.land.solid[static_cast<size_t>(cell)] = 0; });
    g.land.solid[static_cast<size_t>(g.land.at(884, 516))] = 1;
    return g;
}

void corners() {
    int passed = 0, stopped = 0;
    for (bool horizontal : {true, false}) for (int way : {-1, 1}) for (int side : {-1, 1}) {
        for (double miss : {0.5, 1.5, 2.5, 3.5, 4.5, 5.5}) {
            Play g = rock();
            const double x = 884 + (horizontal ? -way * 9.5 : side * (9 - miss));
            const double y = 516 + (horizontal ? side * (7 - miss) : -way * 7.5);
            g.put(x, y);
            const Input stick{horizontal ? way * 1.0 : 0, horizontal ? 0 : way * 1.0};
            bool safe = true;
            for (int step = 0; step < 21; step++) {
                const Point last{g.hero.x, g.hero.y};
                g.press(stick);
                safe &= g.fits(g.hero.x, g.hero.y, 5, Rules::kAsHero) && length(g.hero.x - last.x, g.hero.y - last.y) <= 98.0 / 60 + 1e-8;
            }
            check(safe, "never inside the rock or faster than a walk");
            const double dx = g.hero.x - x, dy = g.hero.y - y;
            if (miss < 4) passed += way * (horizontal ? dx : dy) > 24 && std::abs(horizontal ? dy : dx) <= 4;
            else stopped += dx == 0 && dy == 0;
        }
    }
    printf("Past %d of 32 glancing hits. Stopped at %d of 16 direct hits.\n", passed, stopped);
    check(passed == 32 && stopped == 16, "only a glancing hit slips past");
}

void edge() {
    for (int danger = 0; danger < 3; danger++) {
        Play g = rock();
        g.put(893, 512);
        const size_t i = static_cast<size_t>(g.land.at(893, 508));
        if (danger == 1) g.fire[i] = 1;
        if (danger == 2) g.awake = true, g.wake = 1, g.land.when[i] = 0, g.land.depth[i] = 1;
        g.run(0.35, {-1, 0});
        if (!danger) check(g.hero.x < 870 && g.hero.y >= 508, "west at the corner that stopped the keys");
        else check(g.hero.x == 893 && g.hero.y == 512, "no help into fire or water");
    }
}

void tooth() {
    // The last cell that sticks out of an otherwise straight ledge. Start caught on it, or one step away.
    const Play ground = rock();
    int past = 0;
    for (int front : {-1, 1}) for (int side : {-1, 1}) for (double strength : {0.1, 1.}) for (double from : {5.4, 8.}) {
        Play g = ground;
        g.land.solid[static_cast<size_t>(g.land.at(884, 516))] = kSheer;
        g.put(884 + side * 0.5, 516 - front * from);
        const Input stick{side * 0.32 * strength, front * 0.948 * strength};
        for (int step = 0; step < 60 && side * (g.hero.x - 884) <= 9; step++) {
            g.press(stick);
            check(front * (g.hero.y - 516) < 0 && g.fits(g.hero.x, g.hero.y, 5, Rules::kAsHero), "stay on this side of the lip");
        }
        past += side * (g.hero.x - 884) > 9;
    }
    check(past == 16, "both directions on both banks, with a light push and a full one");
}

void ledge() {
    // At the lip above the spring path. One cell fits between the corners of her footprint.
    Play g(7);
    g.start_heath();
    g.put(668.5, 558.6);
    g.run(0.5, {0, 1});
    check(g.hero.braced && g.hero.x == 668.5 && g.hero.y == 558.6, "a square push stays on this side");
    g.press();
    check(!g.hero.braced && !g.hero.moves, "let go");
    for (int step = 0; step < 60; ++step) {
        const Point last{g.hero.x, g.hero.y};
        g.press({0.320, 0.948});
        check(g.hero.moves && length(g.hero.x - last.x, g.hero.y - last.y) <= 98. / 60 + 1e-8, "one step along the edge");
        check(g.fits(g.hero.x, g.hero.y, 5, Rules::kAsHero), "both boots stay on the ground");
    }
    printf("At the ledge, from 668.5, 558.6 to %.1f, %.1f in a second.\n", g.hero.x, g.hero.y);
    check(g.hero.x > 696, "follow the ledge to the east");
}

}  // namespace

int main() {
    corners();
    edge();
    tooth();
    ledge();
    return beyond::result();
}
