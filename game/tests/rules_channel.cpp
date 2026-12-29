// The ruined works belong to this trial only. Follow the old brook from the spring into the lake.
#include "play.h"

using namespace reclaim;
using beyond::check;

namespace {

void cut(Play& g, std::vector<Channel::Section> line) {
    Land& l = g.land;
    for (size_t i = 1; i < line.size(); i++) check(line[i].floor <= line[i - 1].floor, "the old floor runs downhill");
    l.channel.line = std::move(line);
    for (size_t i = 0; i < l.cells(); i++) {
        const Point p = l.middle(static_cast<int>(i));
        const auto bed = l.channel.at(p.x, p.y);
        if (bed.along <= 0 || bed.along >= 1 || bed.far >= bed.width / 2 + kCell) continue;
        l.solid[i] = !bed.inside() && bed.depth > 0;
        l.ground[i] = l.solid[i] ? Ground::kWall : Ground::kBed;
        l.grass[i] = l.full[i] = l.reed[i] = 0;
        l.when[i] = static_cast<float>(0.02 + 0.26 * bed.along);
        l.depth[i] = bed.inside() ? 0.9f : 0;
    }
}

void brook(Play& g) {
    cut(g, {{1224, 344, 48, 0, 12}, {1192, 408, 48, 24, 10}, {1160, 448, 48, 24, 9},
            {1152, 456, 48, 24, 8}, {1128, 480, 48, 24, 7}, {1120, 488, 48, 24, 6},
            {1064, 552, 48, 24, 4}, {1016, 616, 48, 0, 0}});
}

bool pass(Play g, int way, int& arrived) {
    if (way == 2) g.land.channel.line[3].deep = g.land.channel.line[4].deep = 12;
    if (way == 3) {
        // Only the east wall still stands above the rim at the spring. Take cover beside it.
        g.land.each(1224, 344, 78, [&](int cell, double x, double y) {
            const size_t i = static_cast<size_t>(cell);
            if (g.land.ground[i] == Ground::kWall && x > g.land.channel.at(x, y).centre.x) {
                g.land.ground[i] = Ground::kRock;
                g.land.shelter[i] = 32;
            }
        });
    }
    if (way == 4) g.land.channel.line.front().deep = 24;  // What if the cut shelters the stone itself?
    g.put_near(1016, 616);
    if (!g.walk(1128, 480, false, true, 6) || !g.walk(1230, 345, false, true, 6)) return false;
    arrived++;
    g.wait(3, [&] { return g.awake || g.hunted(); }, button(&Input::hold));
    return g.awake;
}

void hours() {
    constexpr double kHours[] = {0.14, 0.30, 0.56, 0.75};
    constexpr const char* kNames[] = {"Morning", "Noon", "Dusk", "Night"};
    int score[5][2][4]{}, both[5][4]{}, arrived[5][4]{};
    for (int works = 0; works <= 1; works++) {
        for (int seed = 1; seed <= 20; seed++) {
            Play g(31 * seed);
            g.start_heath();
            if (works) brook(g);
            bool first[5][4]{};
            for (int day = 0; day < 2; day++) for (int hour = 0; hour < 4; hour++) {
                const double until = kHours[hour] - g.clock;
                g.run((until < 0 ? 1 + until : until) * kDay);
                for (int way = works; way < (works ? 5 : 1); way++) {
                    const bool laid = pass(g, way, arrived[way][hour]);
                    score[way][day][hour] += laid;
                    if (!day) first[way][hour] = laid;
                    else both[way][hour] += first[way][hour] && laid;
                }
            }
        }
    }
    const char* names[] = {"Open", "Deep", "Sand", "East wall", "Under the stone"};
    for (int way = 0; way < 5; way++) {
        printf("%s. Arrived, laid day one, two, both", names[way]);
        for (int hour = 0; hour < 4; hour++) printf(" | %s %d %d %d %d", kNames[hour], arrived[way][hour], score[way][0][hour], score[way][1][hour], both[way][hour]);
        printf("\n");
    }
}

void shelter() {
    Play g(1);
    g.start_heath();
    cut(g, {{640, 400, 48, 0, 4}, {640, 472, 48, 24, 3}, {640, 672, 48, 24, 1}, {640, 744, 48, 0, 0}});
    g.put(640, 576);
    g.wolves.resize(1);
    Beast& guard = g.wolves[0];
    guard.x = 688, guard.y = 576, guard.post = {688, 576}, guard.dir = kPi;
    g.blow(0);
    check(g.gust(640, 576) < 0.01 && g.gust(688, 576) > 0.4, "a crosswind passes overhead");
    check(!g.is_in_view(g.hero, guard) && !g.is_in_view(guard, g.hero), "neither sees over the rim");
    g.run(1);
    check(guard.suspects == 0, "no scent reaches the guard above");
    for (auto& s : g.land.channel.line) s.deep = std::min(s.deep, 12.0);
    check(g.is_in_view(guard, g.hero) && g.gust(640, 576) > 0.4, "a sand bank exposes her to eyes and wind");
    g.land.channel.line[1].deep = g.land.channel.line[2].deep = 24;
    g.blow(kPi / 2);
    guard.wind = g.wind.a, guard.t = 0;
    guard.x = 640, guard.y = 672, guard.post = {640, 672}, guard.dir = kPi / 2;
    check(g.is_in_view(g.hero, guard), "one can see a guard down the channel");
    g.run(1.2);
    check(guard.sign == Beast::kSmelled, "wind along the floor takes scent to a guard inside");
    for (const Puff& p : g.puffs) check(p.y < 691, "no scent climbs out at the ramp");
    g.run(0.5, {1, 0});
    check(g.hero.x < 664, "no climbing a wall");
    g.start_heath();
    check(g.land.channel.line.empty(), "the next heath has no trial channel");
}

void sail() {
    Play g(1);
    g.start_heath(true);
    brook(g);
    g.blow(-kPi / 2);
    g.leaves.clear();
    check(g.is_blocked(1192, 408, Rules::kAsHero), "the old walk is under water");
    g.leaves.push_back({1192, 408});
    g.put(1192, 408);
    const double start = g.time;
    const bool across = g.wait(2.4, [&] { return g.hero.y > 616; });
    printf("Rode to %.1f %.1f in %.2f seconds\n", g.hero.x, g.hero.y, g.time - start);
    check(across && g.hero.sails && g.hero.x < 1030 && g.is_carried(g.hero.x, g.hero.y), "the current carries her round the bends into the lake");
}

// A lone sentry faces the entrance. Turn back half a second after seeing it, even if it has given no sign.
void turn_back(int span) {
    double latest = 0;
    int escaped = 0, hunted = 0;
    for (int seed = 1; seed <= 40; seed++) {
        Play g(31 * seed);
        g.start_heath();
        g.blow(seed % 2 ? kPi / 2 : -kPi / 2);
        cut(g, {{640, 320, 48, 0, 4}, {640, 392, 48, 24, 3}, {640, 320.0 + span - 72, 48, 24, 1}, {640, 320.0 + span, 48, 0, 0}});
        g.put(640, 320);
        g.wolves.resize(1);
        Beast& w = g.wolves[0];
        w.state = Beast::kGuard, w.t = 0, w.wind = g.wind.a, w.dir = -kPi / 2;
        w.x = 640, w.y = 320 + span * (0.50 + g.dice.roll() * 0.25), w.post = {w.x, w.y};
        check(g.wait(4, [&] { return g.is_in_view(g.hero, w); }, {0, 1}), "she sees the sentry");
        g.run(0.5, {0, 1});
        const double turn = g.time;
        const bool out = g.wait(4, [&] { return g.hero.y <= 320; }, {0, -1});
        latest = std::max(latest, g.time - turn);
        hunted += g.hunted();
        escaped += out && g.hero.hp == kHearts;
    }
    check(escaped == 40, "there is time to turn back");
    printf("%d between exits, %d of 40 out unhurt, %d hunted, longest retreat %.2f seconds\n", span, escaped, hunted, latest);
}

}  // namespace

int main() {
    shelter();
    sail();
    turn_back(250);
    turn_back(400);
    hours();
    return beyond::result();
}
