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

// Everybody starts at the fork. Who listens waits above the steps into the old channel until the pair of the road has gone over the bridge, and then runs through it. Down there the air is still, and they would smell her.
void night(Play g, Hand hand, Score& score) {
    const auto& road = g.land.pack.out;
    Line way{road[6], road[5], road[4], road[3], road[2]};
    constexpr size_t kWaits = 3;  // above the steps
    if (hand == kListen) way = {{628, 722}, {668, 758}, {698, 778}, {734, 738}, {747, 690}, road[5], road[4], road[3], road[2]};
    g.put(road[7].x, road[7].y);
    const double start = g.time;
    size_t next = 0;
    double wait = 0;
    for (int i = 0; i < 40 * 60 && next < way.size() && !g.dead; i++) {
        const Point to = way[next];
        if (length(g.hero.x - to.x, g.hero.y - to.y) < 4) {
            next++;
            continue;
        }
        Input in = g.to(to.x, to.y);
        in.run = hand == kRun || (hand == kListen && next >= kWaits);
        if (hand == kListen && next == kWaits && wait < 20 && !g.hunted()) {
            const bool is_open = std::all_of(g.wolves.begin(), g.wolves.end(), [&](const Beast& w) { return w.k / 2 != 2 || w.x < 650; });
            if (!is_open) in = {}, wait += 1.0 / 60;
        }
        g.press(in);
    }
    score.add(g, next == way.size(), start);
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
    check(nights[kListen].hurt < nights[kWalk].hurt && nights[kListen].noticed * 2 < nights[kWalk].noticed, "whoever waits beside the channel for the pair to go by is bitten less and hunted less");
    return beyond::result();
}
