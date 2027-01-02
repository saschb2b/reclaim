// Bodies need time to rise. Sheep need to get out of the way of fire.
#include "play.h"

using namespace reclaim;
using beyond::check;

namespace {

void wake() {
    Play g(1);
    g.start_heath();
    g.blow(0);
    g.clock = 0.25;
    g.wolves.resize(2);
    for (Beast& w : g.wolves) {
        w.x = 1300 + w.k * 60, w.y = 344, w.post = {w.x, w.y};
        w.state = Beast::kSleep;
    }
    g.put(1276, 344);
    g.hero.dir = 0;
    g.press(button(&Input::sweep));
    g.run(0.85);
    for (const Beast& w : g.wolves) check(w.hunts() && w.x == w.post.x && w.y == w.post.y, "stand up before running");
    g.run(0.3);
    check(g.wolves[1].x < 1350, "comes running once up");
}

void after_a_fall() {
    Play g(1);
    g.start_heath();
    Beast& wolf = g.wolves.front();
    wolf.state = Beast::kChase, wolf.suspects = 1, wolf.has_aim = true;
    wolf.ear.listen({{wolf.x, wolf.y, 140, true}}, wolf, false, 0);
    g.hero.hp = 0, g.dead = 0.01;
    g.press();
    check(wolf.state == Beast::kSleep && !wolf.has_aim && !wolf.ear.follows, "the hunt ends when she wakes");
    check(wolf.ear.listen({{wolf.x, wolf.y, 38}}, wolf, true, 0) == Ear::kFirst, "the old knock cannot hide a new step");
}

void water() {
    Play g(1);
    g.start_heath();
    g.wolves.resize(1);
    Beast& w = g.wolves[0];
    w.state = Beast::kSleep;
    const Point at{w.x, w.y};
    g.place_ashes();
    g.run(1.45);
    check(w.state == Beast::kSleep && w.x == at.x && w.y == at.y, "sleep through the first rain");
    g.run(4);
    g.bring_all_water();
    g.clock = Rules::kLakeWalk - 0.1 / kDay;
    g.run(1.45);
    check(w.rising > 0 && w.x == at.x && w.y == at.y, "stand up slowly before sunset");
    g.run(0.3);
    check(w.x != at.x || w.y != at.y, "leave for the lake once up");
}

void heap(bool rest) {
    Play g(1);
    g.start_heath();
    g.blow(0);
    g.wolves.resize(1);
    Beast& w = g.wolves.front();
    w.hp = 1, w.x = 1300, w.y = 344, w.dir = 1;
    g.put(1276, 344);
    g.hero.dir = 0;
    g.press(button(&Input::sweep));
    check(g.wait(0.25, [&] { return w.hp <= 0; }), "the last blow lands");
    const double facing = w.dir;  // It can turn towards her while the blade is on its way.
    g.run(5);
    check(w.state == Beast::kBeaten && w.x == 1300 && w.y == 344 && w.dir == facing, "the heap stays where it fell");
    g.put(700, 500);
    g.clock = Rules::kDawn - 0.2 / kDay;
    if (rest) {
        g.sleep_until(0.04);
        g.run(1);
    } else g.run(0.3);
    check(w.state == Beast::kRest && !w.under && w.hp > 0, "rise from the heap at dawn");
    g.run(2);
    check(w.x == 1300 && w.y == 344 && w.rising > 0, "rise in place");
    g.run(0.8);
    check(w.state == Beast::kReturn && length(w.x - w.post.x, w.y - w.post.y) < length(1300 - w.post.x, 344 - w.post.y), "walk home once up");
}

void sheep() {
    for (int side : {-1, 1}) {
        Play g(1);
        g.start_heath(true);
        g.blow(side == 1 ? 0 : kPi);
        g.sheep.resize(1);
        Sheep& s = g.sheep[0];
        s.x = 560, s.y = 770, s.t = 6;
        check(g.kindle(560, 770, 12, 0) > 0, "the meadow catches");
        g.run(0.6);
        check(s.bolt > 0 && side * (s.x - 560) > 38, "a frightened sheep runs with the wind");
    }
}

}  // namespace

int main() {
    wake();
    after_a_fall();
    water();
    heap(false);
    heap(true);
    sheep();
    return beyond::result();
}
