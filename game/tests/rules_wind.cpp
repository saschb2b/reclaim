// The dry heath. Can someone who walks straight to the stone lay the ashes down?
#include "play.h"

using namespace reclaim;
using beyond::check;

namespace {

Play heath(int seed, double a = 0, double hour = 0.2) {
    Play g(seed);
    g.start_heath();
    g.clock = hour;
    g.blow(a);
    for (Beast& w : g.wolves) {
        g.lie_to(w);
        w.x = w.post.x, w.y = w.post.y;
    }
    return g;
}

void scent() {
    for (int seed : {1, 2, 3}) {
        Play g = heath(seed);
        g.put(1102, 380);
        check(g.wait(9, [&] { return g.hunted(); }) && g.notes.smelled == 1, "the wind carries her scent to them");
        g = heath(seed);
        g.put(1582, 380);
        check(!g.wait(15, [&] { return g.hunted(); }) && !g.notes.smelled, "no scent against the wind");
    }
}

void sleep() {
    Play g = heath(1, 0, 0.55);
    g.run(14);
    const auto count = [&](Beast::State state) {
        return std::count_if(g.wolves.begin(), g.wolves.end(), [&](const Beast& w) { return w.state == state; });
    };
    check(count(Beast::kGuard) == 1 && count(Beast::kSleep) == 5, "one keeps watch while five sleep");
    g.clock = 0.945;
    g.run(3);
    check(!count(Beast::kSleep), "all wake in the morning");

    for (bool night : {false, true}) {
        g = heath(2, 0, night ? 0.65 : 0.2);
        g.run(12);
        const Beast& wolf = g.wolves.at(2);
        const Point start{wolf.x, wolf.y};
        g.blow(kPi);
        g.run(16);
        const double far = length(wolf.x - start.x, wolf.y - start.y);
        check(night ? far < 1 : far > 120, night ? "the sleeper stays" : "the pack follows the wind by day");
    }
}

void throw_and_run() {
    Play g = heath(1, kPi);
    g.put(960, 420);
    g.hero.dir = -0.54;
    g.press(button(&Input::stone));
    g.run(1.1);
    check(std::any_of(g.wolves.begin(), g.wolves.end(), [](const Beast& w) { return w.state == Beast::kAlert && w.why == Beast::kHeard; }),
          "a stone draws their attention");
    check(!g.hunted(), "a stone alone starts no hunt");

    g = heath(1, kPi);
    g.put(1010, 340);
    check(g.wait(8, [&] { return g.hunted(); }), "the pack gives chase");
    for (int i = 0; i < 16 * 60; i++) {
        g.hero.hp = kHearts;
        g.press(g.to(300, 700));
    }
    check(!g.hunted() && !g.notes.fell, "the pack gives up far from home");

    // Give each wolf one heart and finish the fight with one sweep.
    for (Beast& w : g.wolves) w.hp = 1, w.x = g.hero.x, w.y = g.hero.y;
    g.press(button(&Input::sweep));
    g.run(4);
    for (const Beast& w : g.wolves) check(w.under && w.hp <= 0, "the beaten pack lies where it fell");
    g.clock = 0.939;
    g.run(1);
    for (const Beast& w : g.wolves) check(!w.under && w.hp > 0, "it comes back next morning");
}

void doors() {
    Play g(3);
    g.start_heath();
    g.wind.next = 4, g.wind.to = kPi;  // A turn west while everybody is up.
    const bool east = g.wind.lee_is_east;
    check(g.wait(10, [&] { return east != g.wind.lee_is_east; }), "the other door opens after the lull");
    g.run(12);
    for (const Person& p : g.people) {
        const Point at = p.seat != g.wind.lee_is_east ? p.east : p.west;
        check(length(p.x - at.x, p.y - at.y) < 12, "each person reaches the other side");
    }
}

void spread() {
    Play g = heath(1);
    g.put(600, 1100);
    g.kindle(700, 480, 14, 0);
    g.run(14);
    int up = 0, down = 0;
    for (size_t i = 0; i < g.ash.size(); i++) {
        if (g.ash[i] > 0) (g.land.middle(static_cast<int>(i)).x < 700 ? up : down)++;
    }
    printf("Burnt grass downwind %d, upwind %d\n", down, up);
    check(down > up * 3, "fire spreads with the wind");
    check(down >= 1000, "the smoke must not slow the front at each cell");
}

int light_fire(Play& g) {
    g.press(button(&Input::ember));
    std::vector<bool> fled(g.wolves.size());
    int calm = 0;
    g.wait(20, [&] {
        for (const Beast& w : g.wolves) {
            if (w.state == Beast::kFlee || w.state == Beast::kWary || w.state == Beast::kBeaten) fled.at(static_cast<size_t>(w.k)) = true;
        }
        calm++;
        for (int cell : g.burning) {
            const Point p = g.land.middle(cell);
            if (length(p.x - kSpring.x, p.y - 345) < 50) calm = 0;
        }
        return (g.time > 5 && calm > 15) || g.dead > 0;
    });
    return static_cast<int>(std::count(fled.begin(), fled.end(), true));
}

enum Approach { kWith, kAgainst, kBefore, kAfter, kWithFire };

void approach(Approach how) {
    constexpr double kFrom[] = {0, kPi, kPi / 2};
    constexpr double kTurned[] = {kPi / 2, kPi / 2, 1.5 * kPi};
    const bool fire = how == kWithFire, night = how == kBefore || how == kAfter;
    int laid = 0, smelled = 0, fled = 0;
    for (int i = 0; i < 40; i++) {
        const int seed = i / (fire ? 2 : 3) + 1;
        const double a = kFrom[i % (fire ? 2 : 3)];
        Play g = heath(seed * (fire ? 17 : 31), a, night ? 0.65 : 0.2);
        if (fire) {
            g.put(kSpring.x - std::cos(a) * 190, 350);
            g.hero.dir = a;
            fled += light_fire(g);
        } else {
            g.run(8 + seed);
            const double now = how == kAfter ? kTurned[i % 3] : a;
            g.blow(now);
            g.run(1);
            const int side = how == kAgainst || how == kAfter ? 1 : -1;
            g.put_near(kSpring.x + side * std::cos(now) * 320, std::max(95.0, kSpring.y + side * std::sin(now) * 280));
        }
        const auto stop = [&] { return g.awake || g.dead > 0 || (!fire && g.hunted()); };
        g.walk(kSpring.x, 345, false, !fire, fire ? 12 : 20);
        if (!stop()) g.wait(3, stop, button(&Input::hold));
        check(stop() || fire, "the way ends at the stone or the pack finds her");
        laid += g.awake;
        smelled += g.notes.smelled;
    }
    const char* names[] = {"Day with the wind", "Day against", "Night before", "Night after", "Day with fire"};
    printf("%s. Laid %d/40, smelled %d, fled %d\n", names[how], laid, smelled, fled);
    if (!night && !fire) check(laid <= 3, "the pack guards the stone by day");
    if (how == kBefore) check(laid <= 3 && smelled >= 13, "at night the old wind still betrays her");
    if (how == kAfter) check(laid >= 24, "the turn opens a way at night");
    if (fire) check(fled >= 80 && laid >= 15, "fire drives them off long enough to lift the stone");
}

}  // namespace

int main() {
    scent();
    sleep();
    throw_and_run();
    doors();
    spread();
    for (Approach how : {kWith, kAgainst, kBefore, kAfter, kWithFire}) approach(how);
    return beyond::result();
}
