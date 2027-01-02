// The pack saw her go. A run round two corners is enough only if the wind keeps her secret.
#include "play.h"

using namespace reclaim;
using beyond::check;

namespace {

struct PlaceToRun {
    const char* name;
    double x, y, side;
    bool open = false;
    double offset = 0;
};

constexpr PlaceToRun kPlaces[] = {{"House", 208, 742, 48}, {"Rock", 1560, 760, 40, false, 16}, {"Open", 208, 742, 48, true}};

void chase(Play& g, Point target, Point from) {
    for (Beast& w : g.wolves) {
        w.x = from.x + (w.k % 3 - 1) * 20;
        w.y = from.y - (w.k / 3) * 16;
        w.post = {w.x, w.y};
        w.state = Beast::kChase;
        w.aim = target;
        w.has_aim = true;
        w.dir = kPi / 2;
        check(g.fits(w.x, w.y, 6, Rules::kOnFoot), "room for the pack at " + std::to_string(w.x) + ", " + std::to_string(w.y));
    }
}

void escape(const PlaceToRun& p, bool toward_her) {
    double nearest = 1e9;
    int got_away = 0;
    for (int seed = 0; seed < 40; seed++) {
        Play g(31 * (seed + 1));
        g.start_heath();
        g.clock = 0.2;
        // Take away the walls for the control. Same ground, same run, same pack.
        if (p.open) g.land.each(p.x, p.y, 48, [&](int i, double, double) { g.land.solid[static_cast<size_t>(i)] = 0; });
        g.blow(toward_her ? kPi / 2 : -kPi / 2);
        const double side = seed % 2 ? p.side : -p.side;
        g.put(p.x + side, p.y - 36);
        // The rise takes another 0.27 s. Start the chase 34 pixels earlier at their pace of 126.
        // Leave the tree on their left.
        chase(g, {g.hero.x, g.hero.y}, {p.x + p.offset, g.hero.y - 132 - seed / 2 * 2});
        // Roll past the corner, then turn and wait behind cover.
        Input roll{0, 1};
        roll.roll = true;
        g.press(roll);
        g.wait(1, [&] { return g.hero.roll <= 0; });
        Input run{-sign(side), 0};
        run.run = true;
        g.wait(1, [&] { return std::abs(g.hero.x - p.x) < 2; }, run);
        int safe = 0;
        for (int i = 0; i < 11 * 60 && g.hero.hp == kHearts; i++) {
            g.press();
            for (const Beast& w : g.wolves) for (const Beast& other : g.wolves) {
                if (w.k < other.k) nearest = std::min(nearest, length(w.x - other.x, w.y - other.y));
            }
            safe = g.hunted() ? 0 : safe + 1;
        }
        got_away += g.hero.hp == kHearts && safe >= 120;
    }
    printf("%s, wind %s her. Got away %d/40\n", p.name, toward_her ? "to" : "from", got_away);
    printf("At a run the closest pair came %.1f apart\n", nearest);
    check(nearest >= 12, "room between wolves at a run");
    check(toward_her && !p.open ? got_away >= 8 : got_away <= 2, std::string(p.name) + " needs both cover and the right wind");
}

void listen() {
    for (bool scent : {false, true}) {
        Play g(1);
        g.start_heath();
        g.blow(scent ? -kPi / 2 : kPi / 2);
        g.put(208, 780);
        g.wolves.resize(1);
        Beast& w = g.wolves[0];
        w.x = 208, w.y = 696, w.post = {208, 634};
        w.state = Beast::kChase, w.aim = {208, 702}, w.has_aim = true;
        g.press();
        check(w.state == Beast::kListen && w.aim.y == 702, "at the last mark a house hides her");
        if (scent) {
            g.run(1.5);
            check(w.state == Beast::kListen, "a wall stops even a scent blowing straight at them");
            g.blow(kPi);
            g.put(408, 696);  // Upwind, clear of the house and too far away to see.
            check(g.wait(2, [&] { return w.state == Beast::kChase; }) && w.why == Beast::kSmelled, "a fresh scent starts the hunt again");
        } else {
            g.run(3.6);
            check(w.state == Beast::kListen && w.y == 696, "still listening after three and a half seconds");
            Play glimpse = g;
            glimpse.put(208, 632);
            glimpse.press();
            const Beast& sees = glimpse.wolves.front();
            check(sees.state == Beast::kChase && sees.why == Beast::kSeen && sees.aim.y == 632, "one glimpse and it gives chase again");
            g.run(0.2);
            check(w.state == Beast::kReturn, "no fresh trail, so home");
        }
    }
}

void sail() {
    Play g(9);
    g.start_heath(true);
    g.sleepers.clear();
    g.blow(kPi);
    const Leaf leaf = g.leaves.at(3);
    g.put(leaf.x, leaf.y);
    chase(g, {g.hero.x, g.hero.y}, {1140, 584});
    int following = 0;
    for (int step = 0; step < 3 * 60; step++) {
        g.press();
        int watching = 0;
        for (const Beast& w : g.wolves) {
            if (w.state == Beast::kBank && w.why == Beast::kSeen && w.aim.x < leaf.x - 20) watching++;
        }
        following = std::max(following, watching);
    }
    printf("As the leaf passed, %d of six followed it with their eyes\n", following);
    check(g.hero.sails && following >= 3, "the pack follows a moving leaf from shore");
}

void sleeping() {
    Play g(5);
    g.start_heath();
    g.blow(0);
    g.clock = 0.20;
    g.run(10);
    const auto before = g.wolves;
    double nearest = 1e9;
    for (int step = 0; step < 30 * 60; step++) {
        g.press();
        for (const Beast& w : g.wolves) for (const Beast& b : g.wolves) {
            if (w.k < b.k) nearest = std::min(nearest, length(w.x - b.x, w.y - b.y));
        }
    }
    for (const Beast& w : g.wolves) {
        const Beast& start = before.at(static_cast<size_t>(w.k));
        check(w.state == Beast::kSleep && length(w.x - start.x, w.y - start.y) < 1, "each sleeper stays in its own bed");
    }
    printf("By day the closest pair lay %.1f apart\n", nearest);
    check(nearest >= 12, "room between the sleepers");
}

void bank() {
    Play g(7);
    g.start_heath(true);
    g.blow(0);
    g.put(1090, 780);
    chase(g, {g.hero.x, g.hero.y}, {1140, 584});
    bool paced[6]{}, watched[6]{};
    double nearest = 1e9;
    for (int step = 0; step < 4 * 60; step++) {
        const auto before = g.wolves;
        g.press();
        for (const Beast& w : g.wolves) {
            for (const Beast& other : g.wolves) if (other.k < w.k) nearest = std::min(nearest, length(other.x - w.x, other.y - w.y));
            if (w.state != Beast::kBank) continue;
            const Beast& old = before.at(static_cast<size_t>(w.k));
            if (length(w.x - old.x, w.y - old.y) > 0.3) paced[w.k] = true;
            else watched[w.k] = true;
            check(g.depth_at(w.x, w.y) <= kDeep, "the pack stays on the shore");
        }
    }
    printf("At the water the closest pair stood %.1f apart\n", nearest);
    check(nearest >= 12, "room between wolves on the bank");
    for (int i = 0; i < 6; i++) {
        check(paced[i], "moves along the shore " + std::to_string(i));
        check(watched[i], "stops to watch " + std::to_string(i));
    }
}

void room() {
    Play g(7);
    g.start_heath(true);
    double nearest = 1e9, readers = 1e9;
    for (int step = 0; step < 60 * 60; step++) {
        if (step % 600 == 0) g.blow(step % 1200 == 0 ? kPi : 0);
        g.press();
        std::vector<const Body*> all;
        for (const Person& p : g.people) all.push_back(&p);
        for (const Sheep& s : g.sheep) all.push_back(&s);
        for (const Beast& w : g.wolves) all.push_back(&w);
        for (size_t i = 0; i < all.size(); i++) for (size_t j = 0; j < i; j++) {
            const double apart = length(all[i]->x - all[j]->x, all[i]->y - all[j]->y);
            // Only Okka and Fenna share a seat. Keep counting everybody who passes them.
            if (i == 1 && j == 0 && g.people[0].by_book() && g.people[1].by_book()) readers = std::min(readers, apart);
            else nearest = std::min(nearest, apart);
        }
    }
    printf("On the green heath the closest pair stood %.1f apart\n", nearest);
    check(nearest >= 10, "room to graze and pass by the doors");
    check(readers >= 7.99 && readers < 10, "the two readers have eight pixels between their seats");
}

}  // namespace

int main() {
    for (const auto& place : kPlaces) for (bool toward_her : {false, true}) escape(place, toward_her);
    listen();
    bank();
    sail();
    sleeping();
    room();
    return beyond::result();
}
