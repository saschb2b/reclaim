// This course belongs to the trial only. rules_bridge has the channel of the heath. Follow the old brook from the spring into the lake.
#include "play.h"

using namespace reclaim;
using beyond::check;

namespace {

void cut(Play& g, std::vector<Channel::Section> line) {
    Land& l = g.land;
    for (size_t i = 1; i < line.size(); i++) check(line[i].floor <= line[i - 1].floor, "the old floor runs downhill");
    l.channel.line = std::move(line), l.bridge.clear();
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
    // At the spring the old cut opens east. Its first bend turns south, then runs to the lake.
    cut(g, {{1240, 352, 48, 24, 12}, {1176, 352, 48, 24, 11}, {1176, 408, 48, 24, 10},
            {1160, 448, 48, 24, 9}, {1128, 480, 48, 24, 7}, {1064, 552, 48, 24, 4}, {1016, 616, 48, 0, 0}});
}

bool pass(Play g, int way, int& arrived, int& smelled) {
    if (!way) {
        g.put_near(1016, 616);
        if (!g.walk(1128, 480, false, true, 6) || !g.walk(1176, 352, false, true, 6) ||
            !g.walk(1230, 352, false, true, 6)) return false;
    } else {
        // The north flank and east throw from rules_hours. Stand beside the open end.
        const Point side = way == 1 ? Point{0, -1} : Point{1, 0};
        g.put_near(kSpring.x + side.x * 260, 345 + side.y * 260);
        const double a = std::atan2(-side.y, -side.x) - 0.46;
        Input aim{std::cos(a), std::sin(a)};
        aim.stone = way == 2;
        g.press(aim);
        g.run(1.3);
        if (g.hunted() || !g.walk(kSpring.x + side.x * 115 + side.y * 75, 345 + side.y * 115 - side.x * 75, false, true, 8) ||
            !g.walk(1252, 340, false, true, 6)) return false;
    }
    check(g.land.channel.at(g.hero.x, g.hero.y).low() == (way == 0), "hold in the cut or on the bank as planned");
    arrived++;
    const int before = g.notes.smelled;
    g.wait(4.5, [&] { return g.awake || g.hunted(); }, button(&Input::hold));
    smelled += g.notes.smelled > before;
    return g.awake;
}

// Same start, same wind and end. The present road has no bridge. The cut exists only in this trial.
void road_or_bed() {
    for (bool bed : {false, true}) {
        int arrived = 0, laid = 0, bitten = 0, called = 0;
        double seconds = 0;
        for (int seed = 1; seed <= 40; seed++) {
            Play g(31 * seed);
            g.start_heath();
            if (bed) brook(g);
            g.blow(0);
            g.run(seed * 0.13);
            g.put_near(1016, 616);
            const double start = g.time;
            const bool there = bed ? g.walk(1128, 480) && g.walk(1176, 352) : g.walk(955, 401) && g.walk(1056, 369);
            if (there && g.walk(1230, 352)) {
                arrived++;
                g.wait(4.5, [&] { return g.awake || g.hero.hp < kHearts; }, button(&Input::hold));
            }
            laid += g.awake;
            bitten += g.hero.hp < kHearts;
            called += g.notes.smelled + g.notes.heard + g.notes.seen > 0;
            seconds += g.time - start;
        }
        printf("Day %s. %d/40 reached, %d laid, %d hunted, %d bitten, mean %.2f s\n",
               bed ? "bed" : "road", arrived, laid, called, bitten, seconds / 40);
    }
}

void hours() {
    constexpr double kHours[] = {0.14, 0.30, 0.56, 0.75};
    constexpr const char* kNames[] = {"Morning", "Noon", "Dusk", "Night"};
    int score[3][2][4]{}, both[3][4]{}, arrived[3][4]{}, smelled[3][4]{};
    for (int seed = 1; seed <= 20; seed++) {
        Play g(31 * seed);
        g.start_heath();
        brook(g);
        bool first[3][4]{};
        for (int day = 0; day < 2; day++) for (int hour = 0; hour < 4; hour++) {
            const double until = kHours[hour] - g.clock;
            g.run((until < 0 ? 1 + until : until) * kDay);
            for (int way = 0; way < 3; way++) {
                const bool laid = pass(g, way, arrived[way][hour], smelled[way][hour]);
                score[way][day][hour] += laid;
                if (!day) first[way][hour] = laid;
                else both[way][hour] += first[way][hour] && laid;
            }
        }
    }
    for (int day = 0; day < 2; day++) {
        check(score[0][day][0] <= 3 && score[0][day][3] >= 16, "the cut is a night walk");
        check(score[2][day][0] <= 3 && score[2][day][3] >= 16, "the east throw no longer gets past the sleepers");
    }
    check(smelled[0][0] >= 32 && !smelled[0][3], "a nose at the mouth explains the difference");
    const char* names[] = {"Channel", "North flank", "East throw"};
    for (int way = 0; way < 3; way++) {
        printf("%s. Arrived, smelled holding, laid day one, two, both", names[way]);
        for (int hour = 0; hour < 4; hour++) printf(" | %s %d %d %d %d %d", kNames[hour], arrived[way][hour], smelled[way][hour], score[way][0][hour], score[way][1][hour], both[way][hour]);
        printf("\n");
    }
}

void shelter() {
    Play g(1);
    g.start_heath();
    g.land.high.clear();  // This one lies on level ground. The edge of the heath would shelter it from the north.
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
    check(std::any_of(g.puffs.begin(), g.puffs.end(), [](const Puff& p) { return p.y > 744; }), "scent can leave the mouth");
    g.run(0.5, {1, 0});
    check(g.hero.x < 664, "no climbing a wall");
    g.start_heath();
    check(g.land.channel.line.front().x == 498, "the next heath has its own channel again");
}

void mouth() {
    for (int side : {-1, 1}) {
        Play g(1);
        g.start_heath();
        brook(g);
        g.blow(side == 1 ? 0 : kPi);
        g.put(1200, 352);
        g.wolves.resize(1);
        Beast& w = g.wolves[0];
        w.x = 1300, w.y = 352, w.post = {w.x, w.y}, w.dir = kPi, w.t = 0, w.wind = g.wind.a;
        g.run(1.3);
        check(side > 0 ? w.sign == Beast::kSmelled : !w.suspects, "only a wind out of the mouth tells the sentry");
    }
}

void sail(double x, double y) {
    Play g(1);
    g.start_heath(true);
    brook(g);
    g.blow(-kPi / 2);
    g.leaves.clear();
    check(g.is_blocked(x, y, Rules::kAsHero), "the old walk is under water");
    g.leaves.push_back({x, y});
    g.put(x, y);
    const double start = g.time;
    const bool across = g.wait(3.2, [&] { return g.hero.y > 616; });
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
    mouth();
    sail(1176, 408);
    sail(1224, 352);
    turn_back(250);
    turn_back(400);
    road_or_bed();
    hours();
    return beyond::result();
}
