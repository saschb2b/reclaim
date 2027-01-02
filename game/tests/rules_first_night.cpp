// The last two hills at the mud on the first night. Leave the other four on their real rounds.
#include "play.h"

using namespace reclaim;
using beyond::check;

namespace {

Play first() {
    Play g(31);
    g.start_home();
    g.cut = {};
    g.cut.kind = Cut::kFade, g.cut.then = Cut::kToHeath;
    check(g.wait(3, [&] { return g.waits_for_okka; }) && g.bowl.waits(), "the first walk brings the bowl");
    g.put(300, 848);
    Play walk = g;
    walk.waits_for_okka = false;
    walk.run((0.62 - walk.clock) * kDay);
    check(walk.passed == 6 && walk.bowl.holds(walk.wolves[kDigger]) && walk.bowl.holds(walk.wolves[kSnorer]), "watch all six go by and find the last pair at the mud");
    walk.clock = Rules::kDawn - 0.1 / kDay;
    walk.run(0.2);
    check(walk.bowl.state == Bowl::kAfter && walk.bowl.laps == 3 && walk.wolves[kDigger].trip == Beast::kIn && walk.wolves[kSnorer].trip == Beast::kIn,
          "leave them alone and at first light they go home with half the water");
    g.sleep_until(0.62);
    g.run(3);
    check(g.passed == 6 && g.bowl.holds(g.wolves[kDigger]) && g.bowl.holds(g.wolves[kSnorer]), "sleep through the walk and find two at the mud");
    g.blow(kPi);
    return g;
}

bool has(const Play& g, Event::Kind what) {
    return std::any_of(g.events.begin(), g.events.end(), [&](const Event& e) { return e.kind == what; });
}

void watch(Play g) {
    const Point at = g.land.pack.out.back();
    g.put(at.x - 115, at.y);
    int laps = 0;
    double last = 0;
    for (int step = 0; step < 26 * 60; step++) {
        g.press();
        if (!has(g, Event::kLap)) continue;
        check(g.time - last > 1 && g.bowl.laps == ++laps, "one lap at a time");
        last = g.time;
    }
    check(laps == 3 && g.bowl.state == Bowl::kHalf, "three laps leave half");
    for (int k : {kDigger, kSnorer}) {
        const auto& w = g.wolves[size_t(k)];
        check(length(w.x - at.x, w.y - at.y) > 100, "both have gone on");
    }
}

void dawn(Play g) {
    check(g.wait(3, [&] { return has(g, Event::kScrape); }), "she can hear digging from the camp");
    g.run(25);
    check(g.bowl.laps == 0, "nobody has seen the water yet");
    g.sleep_until(0.04);
    g.run(3);
    check(g.bowl.state == Bowl::kAfter && g.bowl.laps == 3, "she slept through the first night");
    g.sleep_until(0.62);
    g.run(6);
    check(!g.bowl.waits() && g.wolves[kDigger].trip == Beast::kRange, "the second night is an ordinary hunt");
}

void caught(Play g) {
    const Point mud = g.land.pack.out.back();
    g.put(mud.x - 31, mud.y);
    g.hero.hp = 1;
    g.bowl.seconds = 17;
    check(g.wait(5, [&] { return g.hunted(); }), "when they see her they hunt");
    check(g.wait(10, [&] { return g.dead > 0; }), "a bite catches her");
    check(!g.bowl.laps, "no drinking during a fight");
    check(g.wait(5, [&] { return g.hero.hp == kHearts; }), "the fire brings her back");
    check(g.is_night() && length(g.hero.x - kFire.x, g.hero.y - kFire.y) < 42 && g.bowl.state == Bowl::kHalf, "the same night at the fire with half left");
    for (int k : {kDigger, kSnorer}) {
        const auto& w = g.wolves[size_t(k)];
        check(!w.hunts() && length(w.x - mud.x, w.y - mud.y) > 150, "the pair has gone");
    }
}

void heap(Play g) {
    Beast& digs = g.wolves[kDigger];
    Beast& late = g.wolves[kSnorer];
    const Point at = g.land.pack.out.back();
    g.put(at.x - 75, at.y - 59);
    g.hero.dir = 0;
    g.press(button(&Input::stone));
    check(g.wait(1, [&] { return has(g, Event::kKnock); }), "a real throw lands beyond them");
    check(late.ear.drawn && !digs.ear.drawn, "only the late one follows the stone");
    check(g.wait(3, [&] { return length(late.x - digs.x, late.y - digs.y) > 68; }), "the late one leaves");
    check(length(digs.x - at.x, digs.y - at.y) < 15, "the digger stays");
    int hits = 0;
    bool called = false;
    for (int step = 0; step < 5 * 60 && !digs.under; step++) {
        Input in = g.to(digs.x, digs.y);
        in.sweep = length(digs.x - g.hero.x, digs.y - g.hero.y) < 27;
        g.press(in);
        if (has(g, Event::kHit)) hits++;
        called |= has(g, Event::kHowl);
    }
    printf("At the mud %d blows, %d hearts left, called %d\n", hits, g.hero.hp, int(called));
    check(digs.under && hits == 4 && !called, "four blows leave a heap before the late one returns");
    check(!late.hunts(), "the blow does not recall the late one");
    bool howled = false, fled = false, looked = false, breathed = false;
    int breaths = 0;
    for (int i = 0; i < 10 * 60; i++) {
        g.press();
        howled |= has(g, Event::kHowl);
        looked |= g.bowl.state == Bowl::kLooking;
        fled |= late.state == Beast::kFlee;
        if (has(g, Event::kHeapBreath)) breaths++;
        breathed |= digs.breath() > 0.9;
    }
    printf("Late one looked %d, fled %d, howled %d. Heap took %d breaths. Water lost %d laps.\n", int(looked), int(fled), int(howled), breaths, int(g.bowl.laps));
    check(looked && fled && !howled && g.bowl.state == Bowl::kSaved, "it comes back, looks, and runs without a howl");
    check(breathed && breaths >= 2 && digs.under, "the heap still breathes");
    g.clock = Rules::kDawn - 0.1 / kDay;
    g.run(0.2);
    check(!digs.under && digs.hp > 0 && digs.rising > 0, "the heap gets up with the light");
}

}  // namespace

int main() {
    const Play night = first();
    watch(night);
    dawn(night);
    caught(night);
    heap(night);
    return beyond::result();
}
