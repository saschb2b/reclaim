// The six are there whether or not she sits by the fire.
#include "play.h"

using namespace reclaim;
using beyond::check;

namespace {

void path(const Play& g, const Line& line) {
    for (size_t i = 1; i < line.size(); i++) {
        const Point a = line[i - 1], b = line[i];
        const double far = length(b.x - a.x, b.y - a.y);
        for (double d = 0; d < far; d += 2) {
            check(g.fits(lerp(a.x, b.x, d / far), lerp(a.y, b.y, d / far), 12, Rules::kOnFoot), "room for the line");
        }
    }
}

void evening(bool missing, bool trace) {
    Play g(31);
    g.start_heath();
    g.clock = Rules::kSunset - 0.001;
    g.put(300, 848);
    const auto& way = g.land.pack;
    path(g, way.out);
    path(g, way.home);
    check(kDay == 480, "an eight minute day");
    check(g.wolves.size() == 6 && std::all_of(g.wolves.begin(), g.wolves.end(), [&](const Beast& w) {
        return w.state == Beast::kSleep && g.fits(w.x, w.y, 12, Rules::kOnFoot);
    }), "all six sleep by day");
    if (missing) {
        Beast& w = g.wolves[kSnorer];
        w.hp = 0, w.under = true, w.state = Beast::kBeaten;
    }
    double last = 0;
    int rear = 0;
    for (int i = 0; i < 60 * 60; i++) {
        const int before = g.passed;
        g.press();
        if (trace && i % 12 == 0) {
            printf("Frame %d %d", i / 12, g.passed);
            for (const Beast& w : g.wolves) printf(" %.1f %.1f %.2f %d", w.x, w.y, w.dir, int(w.state));
            for (const Person& p : g.people) printf(" %.1f %.1f %d", p.x, p.y, int(p.inside));
            printf("\n");
        }
        for (const Event& e : g.events) if (e.kind == Event::kLeavesBoards) {
            const double after = 46. / (e.k == kSnorer ? 80 : 60);
            check(e.k == rear++ && std::abs(g.time - last - after) < 0.06, "last feet follow the first across the same boards");
        }
        if (before == g.passed) continue;
        check(std::any_of(g.events.begin(), g.events.end(), [&](const Event& e) {
            return e.kind == Event::kPasses && e.k == before;
        }), "sound gets the right hill");
        const double gap = g.time - last;
        const Point here = way.out[size_t(way.boards)];
        const Beast& one = g.wolves.at(size_t(before));
        printf("Past the fire %d at %.2f, gap %.2f\n", g.passed, g.time, gap);
        check(g.passed == before + 1 && length(one.x - here.x, one.y - here.y) < 4, "count a real passage in order");
        check(g.land.boards.carry(one.x, one.y) && g.underfoot(one.x, one.y) == Footing::kBoards, "the knock comes from wood");
        check(!before || std::abs(gap - (before == kSnorer ? 8 : 3)) < 0.4, "one at a time, then a long silence");
        for (const Person& p : g.people) check(p.seat && !p.inside && !p.walks && Rules::to_wood({p.x, p.y}) < 6, "the four wait together, and each on a log or a stump");
        last = g.time;
    }
    check(rear == g.passed && g.passed == (missing ? 5 : 6), "nobody counts a heap");
    for (const Person& p : g.people) check(p.inside != missing, "bed only after the sixth");
    if (missing) return;
    g.run((0.89 - g.clock) * kDay);
    for (const Beast& w : g.wolves) check(w.trip == Beast::kRange, "all drank and went hunting");
    int last_home = -1;
    for (int i = 0; i < 60 * 68; i++) {
        g.press();
        for (const Beast& w : g.wolves) if (w.state == Beast::kSleep && w.t == 0) last_home = w.k;
    }
    for (const Beast& w : g.wolves) {
        printf("Morning %d at %.1f %.1f, state %d leg %d bend %d\n", w.k, w.x, w.y, int(w.state), int(w.trip), w.next);
        check(w.state == Beast::kSleep && length(w.x - w.post.x, w.y - w.post.y) < 11, "home in its own bed");
    }
    check(last_home == kSnorer, "the snorer comes home last");
}

void on_the_boards() {
    Play g(31);
    g.start_heath();
    g.clock = Rules::kSunset;
    const auto& way = g.land.pack;
    const Point here = way.out[size_t(way.boards)];
    g.put(here.x, here.y);
    int feet = 0;
    for (int step = 0; step < 45 * 60; step++) {
        g.press();
        for (const Event& e : g.events) if (e.kind == Event::kPasses) {
            check(std::abs(e.x - here.x) < 24 && std::abs(e.y - here.y) < 18, "they stay on the boards beside her");
            feet++;
        }
    }
    check(feet == 6 && g.passed == feet, "standing on the boards cannot stop the line");
}

void against_the_line() {
    Play line(31);
    line.start_heath();
    line.clock = Rules::kSunset;
    const Boards& bridge = line.land.boards;
    line.put(bridge.x - 48, bridge.y);
    for (int k = 0; k <= kSnorer; k++) {
        const auto& one = line.wolves[size_t(k)];
        check(line.wait(23, [&] { return length(one.x - bridge.x, one.y - bridge.y) < (k == kSnorer ? 30 : 24); }), "it comes down the road");
        for (int side : {-1, 1}) {
            Play g = line;
            g.put(bridge.x + side * 18, bridge.y + 34);
            check(g.wait(0.55, [&] { return g.passed == k + 1; }, {0, -1}), "they pass each other");
            const auto& hill = g.wolves[size_t(k)];
            check(bridge.carry(g.hero.x, g.hero.y) && bridge.carry(hill.x, hill.y), "room on the planks for both");
            g.run(0.4, {0, -1});
            check(g.hero.y < bridge.y - bridge.deep / 2 && g.hero.hp == kHearts && !g.hunted(), "she gets across beside it");
        }
    }
}

void ditch() {
    Play g(31);
    g.start_heath();
    check(g.underfoot(540, 792) == Footing::kEarth && g.land.height_at(540, 792) < 0, "dry bed below both banks");
    g.awake = true, g.wake = 0.4;
    check(g.underfoot(540, 792) == Footing::kEarth, "nothing runs in it before the lake is full");
    g.wake = 1;
    check(g.underfoot(540, 792) == Footing::kWater && g.underfoot(436, 880) == Footing::kWater, "the ditch runs to the mill house");
    check(g.depth_at(kBed.x, kBed.y) > kDeep, "her old bed is under the lake");
    for (int side : {-1, 0, 1}) {
        const double x = kCrossing.x + side * 22;
        check(g.depth_at(x, kCrossing.y) == 0 && g.underfoot(x, kCrossing.y) == Footing::kBoards && g.land.height_at(x, kCrossing.y) > 0, "dry wood to either side");
    }
    g.put(540, 822);
    g.run(0.8, {0, -1});
    check(g.hero.y < 775, "she can wade beside the bridge");
}

void thirsty() {
    Play g(19);
    g.start_heath();
    g.clock = Rules::kSunset;
    g.put(955, 421);
    g.blow(kPi / 2);
    g.run(22);
    check(!g.hunted() && g.hero.hp == kHearts && g.passed, "they walk past her even in her scent");
    check(g.wait(19, [&] {
        const auto& w = g.wolves[kSnorer];
        return w.trip == Beast::kOut && length(w.x - g.hero.x, w.y - g.hero.y) < 26;
    }), "she can meet the late one by itself");
    Beast& late = g.wolves[kSnorer];
    g.hero.dir = std::atan2(late.y - g.hero.y, late.x - g.hero.x);
    g.press(button(&Input::sweep));
    g.run(0.3);
    check(late.hunts() && std::count_if(g.wolves.begin(), g.wolves.end(), [](const Beast& w) { return w.hunts(); }) == 1,
          "only a blow makes the late one hunt");
}

void first_day() {
    Play g(17);
    g.start_home();
    g.cut = {};
    g.cut.kind = Cut::kFade, g.cut.then = Cut::kToHeath;
    g.run(45);
    check(g.waits_for_okka && g.clock == Rules::kFirstHour && g.wind.phase == Wind::kBlows, "she comes under a high sun, and the first afternoon waits");
    Play past = g;
    past.put_near(464, 780);
    past.run(1);
    check(!past.waits_for_okka && past.clock > Rules::kFirstHour, "going past the fire starts the clock too");
    past.run(20);
    check(past.clock >= Rules::kLate && past.clock < Rules::kSunset, "and then the sun goes down");
    const auto& okka = g.people.front();
    g.put_near(okka.x - 12, okka.y);
    g.press(button(&Input::act));
    check(!g.waits_for_okka && g.saying.there(), "talking to Okka ends the wait");
    check(g.wait(30, [&] { return !g.talk.on(); }) && g.clock < 0.471, "the evening comes only when she has said all of it");
    g.run(21);
    check(g.wolves.front().trip == Beast::kOut, "the first hill gets up");
    g.sleep_until(0.62);
    g.run(2);
    g.sleep_until(0.04);
    g.run(2);
    check(!g.waits_for_okka && g.clock > 0.04, "no second wait");
}

void sleep() {
    Play g(17);
    g.start_heath();
    g.put(300, 848);
    g.sleep_until(0.62);
    check(!g.wait(2, [&] {
        return std::any_of(g.events.begin(), g.events.end(), [](const Event& e) { return e.kind == Event::kPasses; });
    }), "no delayed footsteps after sleep");
    for (const Person& p : g.people) check(p.inside, "the four went to bed while she slept");
    check(g.passed == 6 && g.is_night(), "the six have already passed while she slept");
    for (const Beast& w : g.wolves) check(w.trip == Beast::kRange, "wake with the hunt under way");
    g.run(8);
    check(g.passed == 6 && !g.hunted() && g.hero.hp == kHearts, "no overdue wave of hunters at the fire");
    g.sleep_until(0.04);
    g.run(2);
    check(!g.passed && !g.is_night(), "morning clears the count");
    for (const Beast& w : g.wolves) check(w.state == Beast::kSleep, "sleep through the way home");
}

}  // namespace

int main(int argc, char**) {
    evening(false, argc > 1);
    evening(true, false);
    first_day();
    on_the_boards();
    against_the_line();
    ditch();
    thirsty();
    sleep();
    return beyond::result();
}
