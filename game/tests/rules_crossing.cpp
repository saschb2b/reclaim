// Three hands, the same forty winds and starting strides. A bite costs the hold.
#include "play.h"

using namespace reclaim;
using beyond::check;

namespace {

enum Hand { kRun, kWalk, kListen };

struct Score {
    int won = 0, hurt = 0, bites = 0, noticed = 0;
    double seconds = 0;

    void add(const Play& g, bool done, double start) {
        won += done;
        hurt += g.hero.hp < kHearts;
        bites += kHearts - g.hero.hp;
        noticed += g.notes.smelled + g.notes.seen + g.notes.heard > 0;
        seconds += g.time - start;
    }
    void show(const char* where, Hand hand) const {
        printf("%s %s. %d/40 finished, %d hunted, %d bitten, %d bites, mean %.2f s\n",
               where, hand == kRun ? "run" : hand == kWalk ? "walk" : "listen", won, noticed, hurt, bites, seconds / 40);
    }
};

void day(Play g, Hand hand, Score& score) {
    g.blow(hand == kListen ? kPi / 2 : 0);
    g.put(1230, 478);
    const double start = g.time;
    for (int i = 0; i < 8 * 60 && !g.awake && g.hero.hp == kHearts; i++) {
        Input in;
        if (g.hero.y > 344) in.y = -1, in.run = hand == kRun;
        else in.hold = true;
        g.press(in);
    }
    score.add(g, g.awake, start);
}

void night(Play g, Hand hand, Score& score) {
    const auto& road = g.land.pack.out;
    g.put(road[7].x, road[7].y);
    const double start = g.time;
    int next = 6;
    double wait = 0;
    for (int i = 0; i < 22 * 60 && next >= 2 && !g.dead; i++) {
        const Point to = road[size_t(next)];
        if (length(g.hero.x - to.x, g.hero.y - to.y) < 4) {
            next--;
            continue;
        }
        Input in = g.to(to.x, to.y);
        in.run = hand == kRun;
        if (hand == kListen) {
            // Wait at the fork for a pair to go by, then run. Since they walk over the bridge the fork is no place to wait any more: that is below the bridge, in `rules_bridge`.
            const bool near = std::any_of(g.wolves.begin(), g.wolves.end(), [&](const Beast& w) {
                const double x = w.x - g.hero.x, y = w.y - g.hero.y;
                return length(x, y) < 170 && x * in.x + y * in.y > 0;
            });
            if (next == 6 && near && wait < 6 && !g.hunted()) in = {}, wait += 1.0 / 60;
            else if (near || g.hunted()) in.run = true;
        }
        g.press(in);
    }
    score.add(g, next < 2, start);
}

}  // namespace

int main() {
    Score days[3], nights[3];
    for (int seed = 1; seed <= 40; seed++) {
        Play g(31 * seed);
        g.start_heath();
        g.run(seed * 0.13);
        g.hero.stride = seed * 0.74;
        for (Hand hand : {kRun, kWalk, kListen}) day(g, hand, days[hand]);
        g.sleep_until(0.62);
        g.run(5 + seed * 2.4);
        for (Hand hand : {kRun, kWalk, kListen}) night(g, hand, nights[hand]);
    }
    for (Hand hand : {kRun, kWalk, kListen}) {
        days[hand].show("Stone", hand);
        nights[hand].show("Road", hand);
    }
    check(days[kRun].hurt >= 38, "a dash in the usual wind costs a bite before the lift");
    check(days[kListen].won >= 38, "a southerly turn opens the stone");
    for (const Score& road : nights) check(road.won >= 38, "the old road can be crossed");
    check(nights[kRun].hurt < nights[kWalk].hurt, "a quick crossing saves bites");
    return beyond::result();
}
