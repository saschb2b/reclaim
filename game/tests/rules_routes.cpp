// Six wolves have the same trail. Stop counting as soon as each gets close enough to circle.
#include <array>
#include <chrono>

#include "play.h"

using namespace reclaim;
using beyond::check;

namespace {

// A corner, then a short passage whose last cell floods. A point has no width to hide a bad diagonal.
void corners() {
    Play g(1);
    g.start_heath(true);
    Land& land = g.land;
    std::fill(land.solid.begin(), land.solid.end(), 1);
    const int start = land.at(300, 300), east = start + 1, south = start + land.columns;
    const Point from = land.middle(start), to = land.middle(south + 1);
    const auto open = [&](int i) { land.solid[static_cast<size_t>(i)] = 0; };
    const auto same = [](Point a, Point b) { return a.x == b.x && a.y == b.y; };
    Routes routes;
    open(start);
    open(south + 1);
    check(same(routes.next(g, from, to, 0, false), from), "no way between two blocked sides");
    open(east);
    check(same(routes.next(g, from, to, 0, false), land.middle(east)), "go round the blocked side");
    open(south);
    check(same(routes.next(g, from, to, 0, false), to), "both sides clear the diagonal");
    open(east + 1);
    open(east + 2);
    const Point end = land.middle(east + 2);
    check(same(routes.next(g, from, end, 0, false), end), "the passage is open");
    land.depth[static_cast<size_t>(east + 2)] = 1;
    check(same(routes.next(g, from, end, 0, false), land.middle(east + 1)), "stop at the nearest reachable place after a flood");
}

struct Chase {
    const char* name;
    Point from, to;
    bool green;
};

constexpr Chase kChases[] = {
    {"Rock", {700, 330}, {940, 330}, false},
    {"House", {208, 620}, {208, 864}, false},
    {"Brook", {590, 764}, {590, 1012}, true},
};

Play pack(const Chase& chase, bool back) {
    Play g(7);
    g.start_heath(chase.green);
    const Point from = back ? chase.to : chase.from, to = back ? chase.from : chase.to;
    g.put(to.x, to.y);
    g.blow(0);
    for (Beast& w : g.wolves) {
        const double aside = (w.k - 2.5) * 8;
        w.x = from.x + (from.x == to.x ? aside : 0);
        w.y = from.y + (from.y == to.y ? aside : 0);
        w.state = Beast::kChase, w.aim = to, w.has_aim = true, w.post = {w.x, w.y};
        check(g.fits(w.x, w.y, 6, Rules::kOnFoot), std::string(chase.name) + " starts on open ground " + std::to_string(w.k));
    }
    return g;
}

void hunt(const Chase& chase) {
    int slow = 0, arrived = 0;
    for (bool back : {false, true}) {
        Play g = pack(chase, back);
        struct Track {
            double far[31]{};
            bool slow = false, done = false;
        };
        std::array<Track, 6> tracks{};
        for (int step = 0; step < 3 * 60; step++) {
            for (const Beast& w : g.wolves) {
                Track& track = tracks.at(static_cast<size_t>(w.k));
                if (track.done) continue;
                const double far = length(w.x - g.hero.x, w.y - g.hero.y);
                if (far <= 104 || w.state != Beast::kChase) {
                    track.done = true;
                    arrived += far <= 104;
                    continue;
                }
                double& then = track.far[step % 31];
                if (step >= 31 && then - far < kCell) track.slow = true;
                then = far;
            }
            g.press();
        }
        for (const Track& track : tracks) slow += track.slow;
    }
    printf("%s. Stalled %d/12, reached %d/12\n", chase.name, slow, arrived);
    check(slow == 0 && arrived == 12, std::string("round the obstacle at a run. ") + chase.name);
}

// Once they have reached the shore, looking again every step will not bring the isle any nearer.
void shore() {
    Play g = pack({"Shore", {1090, 584}, {1050, 784}, true}, false);
    g.run(1);
    int searches = 0;
    for (int step = 0; step < 60; step++) {
        const auto before = g.wolves;
        g.press();
        for (const Beast& w : g.wolves) {
            if (w.follow_until > before.at(static_cast<size_t>(w.k)).follow_until) searches++;
        }
    }
    printf("At the shore %d new plans in 360 turns\n", searches);
    check(searches > 0 && searches <= 30, "the pack remembers that it cannot reach the isle");
}

// Time the same first second in both directions. The whole pack is still chasing.
void cost() {
    using Clock = std::chrono::steady_clock;
    std::vector<double> samples, first;
    double total = 0;
    for (const Chase& chase : kChases) for (bool back : {false, true}) {
        const Play start = pack(chase, back);
        Play g = start;
        for (int trial = 0; trial < 12; trial++) {
            // Keep the search buffers warm but give each pack the very same start.
            static_cast<State&>(g) = start;
            g.dice = start.dice;
            for (int i = 0; i < 60; i++) {
                const auto before = Clock::now();
                g.press();
                const auto after = Clock::now();
                if (!trial) continue;
                const double us = std::chrono::duration<double, std::micro>(after - before).count();
                samples.push_back(us);
                total += us;
                if (i == 0) first.push_back(us);
            }
            check(std::all_of(g.wolves.begin(), g.wolves.end(), [](const Beast& w) { return w.state == Beast::kChase && w.near > 104; }), "all six chase");
        }
    }
    std::sort(samples.begin(), samples.end());
    std::sort(first.begin(), first.end());
    printf("Six hunters, %zu steps. Mean %.1f us, median %.1f us, p95 %.1f us. First step median %.1f us\n",
           samples.size(), total / static_cast<double>(samples.size()), samples[samples.size() / 2], samples[samples.size() * 95 / 100], first[first.size() / 2]);
}

}  // namespace

int main() {
    corners();
    for (const Chase& chase : kChases) hunt(chase);
    shore();
    cost();
    return beyond::result();
}
