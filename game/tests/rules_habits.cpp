// A trial only. The game has none of these habits. Feed every pair the same directions and button presses.
#include "play.h"

using namespace reclaim;
using beyond::check;

namespace {

enum Hand { kFreeHand, kBlade, kCup };
enum Feet { kPlain, kListen, kTurn };
struct Pair {
    Hand hand;
    Feet feet;
    const char* name;
};
constexpr Pair kPairs[] = {{kFreeHand, kPlain, "First day"}, {kBlade, kListen, "Blade and ear"}, {kBlade, kTurn, "Blade and turn"},
                           {kCup, kListen, "Cup and ear"}, {kCup, kTurn, "Cup and turn"}};

// Held is separate from the first press, as in the hands. Release sends the line off the blade.
struct Try {
    Play g;
    Pair pair;
    Line line;
    int heat = 0, cool = 0;

    void press(Input in, bool held = false, bool light = false) {
        auto& h = g.hero;
        const bool moving = in.x || in.y;
        if (pair.feet == kTurn && h.roll > 0 && moving) h.dir = std::atan2(in.y, in.x);
        if (pair.feet == kListen && h.still >= 0.2 && !h.wet) h.stride = 0;
        const bool busy = in.roll || in.ember || in.stone || in.sweep || in.hold || in.act || held || h.roll > 0 || h.sweep > 0 || h.throwing > 0;
        if (pair.hand == kCup && light && !busy && !cool && heat < 240) {
            h.puff = std::max(h.puff, 2.0 / 60);
            heat++;
        } else {
            if (heat) h.puff = 0, cool = heat, heat = 0;
            if (cool) cool--;
        }
        if (pair.hand == kBlade && held && moving && h.roll <= 0 && !h.wet) {
            g.land.each(h.x, h.y, kCell, [&](int cell, double, double) {
                const size_t i = static_cast<size_t>(cell);
                g.fire[i] = g.land.grass[i] = 0;
            });
            if (line.empty() || length(h.x - line.back().x, h.y - line.back().y) >= 12) {
                line.push_back({h.x, h.y});
                if (line.size() > 8) line.erase(line.begin());
            }
        }
        if (!held && !line.empty()) {
            const double a = moving ? std::atan2(in.y, in.x) : h.dir;
            for (Point at : line) {
                if (g.has(kWind, kSweep)) {
                    Gust one{at.x, at.y, std::cos(a) * 175, std::sin(a) * 175};
                    one.root = g.has(kRoot, kSweep);
                    g.gusts.push_back(one);
                } else if (g.has(kRoot, kSweep)) {
                    g.growth.push_back({Growth::kHedge, at.x, at.y, 12, 7, 7, 0, g.dice.roll()});
                }
            }
            line.clear();
        }
        g.events.clear();
        g.step(1.0 / 60, in);
    }
};

// A meadow, a pool and a patch of fire or a nose downwind. Move the banks, the sleepers and the wind for every seed.
Play meadow(int seed, bool fire, bool quiet) {
    Play g(seed);
    g.start_heath();
    g.awake = true, g.wake = 1.5, g.clock = 0.75;
    g.people.clear(), g.sheep.clear(), g.wolves.clear(), g.dog.there = false;
    g.land.high.clear(), g.land.things.clear(), g.land.mark_shelter();
    g.blow(0.18 + g.dice.roll() * 0.32);
    g.time = g.dice.roll() * 10;
    const double east = 765 + 160 * g.dice.roll(), south = 758 + 94 * g.dice.roll();
    g.land.each(695, 750, 360, [&](int cell, double x, double y) {
        const size_t i = static_cast<size_t>(cell);
        const bool pool = x > 664 && x < east && y < south;
        g.land.solid[i] = 0;
        g.land.ground[i] = pool ? Ground::kBed : Ground::kGrass;
        g.land.grass[i] = g.land.full[i] = x < 560 ? 0.45f : 0;
        g.land.depth[i] = pool ? 1.f : 0.f;
        g.land.when[i] = pool ? 0.f : 2.f;
    });
    g.put(480, 700);
    const auto sleep = [&](double x, double y) {
        Beast w;
        w.x = x, w.y = y, w.post = {x, y}, w.state = Beast::kSleep, w.hp = 4;
        w.k = w.number = static_cast<int>(g.wolves.size());
        g.wolves.push_back(w);
    };
    const double side = g.dice.roll(), along = g.dice.roll(), ear = g.dice.roll();
    if (quiet) sleep(627 + along * 16, 680 - ear * 3);
    if (fire) g.kindle(537, 678 + side * 44, 13, 0);
    else sleep(640, 726 + side * 54);
    return g;
}

bool cross(Play g, Pair pair, bool fire, bool quiet) {
    Try t{std::move(g), pair, {}};
    auto& h = t.g.hero;
    if (!quiet) t.g.have[kWind] = true, t.g.on[kWind] = kRoll;
    const int launch = fire ? 78 : 156;
    for (int step = 0; step < 240; step++) {
        Input in{1, 0};
        if ((quiet || (!fire && step < launch)) && step % 26 >= 13) in = {};
        if (!quiet && step >= launch + 21) in = {0, 1};
        in.roll = !quiet && step == launch;
        in.sweep = fire && !step;
        t.press(in, fire && h.x < 560, !fire);
        if (h.hp < kHearts || std::any_of(t.g.wolves.begin(), t.g.wolves.end(), [](const Beast& w) { return w.state != Beast::kSleep; })) return false;
        if (quiet && h.x > 644) return true;
        if (!quiet && step > launch && h.roll <= 0) return h.x > 664 && h.y > 700 && !t.g.depth_at(h.x, h.y);
    }
    return false;
}

// The unaltered camp, with the old wind. Walk straight at the stone and never look at the pack.
bool blind(Play g, Pair pair) {
    Try t{std::move(g), pair, {}};
    auto& r = t.g;
    r.drive = [&](Input in) { t.press(in, false, true); };
    r.put_near(kSpring.x - 260, 345);
    if (r.walk(kSpring.x, 345, false, true, 10))
        r.wait(3, [&] { return r.awake || r.hunted(); }, button(&Input::hold));
    check(r.awake || r.hunted(), "a blind walk ends at the stone or in a hunt");
    return r.awake;
}

// Try the same meadow at four stages of the journey. Reach the far marker without a wound.
// There is a way round the bank. A glide can cut across, but landing short means a swim.
double time_across(Play g, int stage, int way) {
    Try t{std::move(g), stage >= 2 ? kPairs[2] : kPairs[0], {}};
    if (stage > 0) t.g.have[kWind] = true, t.g.on[kWind] = kRoll;
    if (stage == 3) t.g.have[kRoot] = true, t.g.on[kRoot] = kRoll;
    auto& h = t.g.hero;
    constexpr Point goal{820, 880};
    bool launched = false;
    for (int step = 0; step < 420; step++) {
        const double left = length(h.x - goal.x, h.y - goal.y);
        if (h.roll <= 0 && left < 8) return step / 60.0;
        Input in = t.g.to(goal.x, goal.y);
        if (!way && h.y < 864) in = {0, 1};
        if (way && !launched && h.x < (way == 4 ? 480 : way == 1 ? 570 : 624)) in = {1, 0};
        else if (way && !launched) in.roll = launched = true;
        if (way == 3 && h.roll > 0 && h.x > 690 && h.y < 855) in = {0, 1};
        if (way && launched && h.roll <= 0 && !h.cool[kRoll] && t.g.depth_at(h.x, h.y) > kDeep) in.roll = true;
        in.sweep = way && way != 4 && !step;
        t.press(in, way && way != 4 && h.x < 560);
        if (h.hp < kHearts) break;
    }
    return 0;
}

// Watch what the pieces do to the drawing, and what the glove does when a hand is busy.
void pieces() {
    const Play ground = meadow(1, false, false);
    for (bool root : {false, true}) for (bool wind : {false, true}) {
        Try t{ground, kPairs[1], {}};
        Play& g = t.g;
        g.wolves.clear();
        if (root) g.have[kRoot] = true, g.on[kRoot] = kSweep;
        if (wind) g.have[kWind] = true, g.on[kWind] = kSweep;
        for (int step = 0; step < 70; step++) {
            Input in{0, 1};
            in.sweep = !step;
            t.press(in, true);
        }
        check(t.line.size() == 8, "only the last stretch stays on the blade");
        const size_t hedges = g.growth.size(), gusts = g.gusts.size();
        t.press({1, 0});
        check(g.gusts.size() == gusts + (wind ? 8 : 0), "the wind takes the whole stroke");
        check(g.growth.size() == hedges + (root && !wind ? 8 : 0), "the root raises a hedge along the stroke");
        g.run(0.3);
        if (wind && root) check(g.growth.size() >= 8, "the flying line plants hedges away from the blade");
    }
    Try cup{ground, kPairs[3], {}};
    for (int step = 0; step < 240; step++) cup.press({}, false, true);
    check(cup.g.puffs.empty(), "the glove lasts four seconds");
    cup.press({}, false, true);
    check(!cup.g.puffs.empty() && !cup.heat, "a hot glove opens even when held");
    for (int step = 0; step < 239; step++) cup.press({}, false, true);
    check(!cup.heat && !cup.cool, "it takes as long to cool");
    cup.press({}, false, true);
    check(cup.heat && !cup.g.puffs.empty(), "the hand closes again and old scent stays");
    Try tap{ground, kPairs[3], {}};
    tap.press(button(&Input::ember));
    check(!tap.g.shots.empty(), "a tap throws an ember");
    for (auto action : {&Input::sweep, &Input::stone, &Input::ember, &Input::roll}) {
        Try t{ground, kPairs[3], {}};
        t.press({1, 0}, false, true);
        check(t.g.puffs.empty(), "the cup is closed");
        t.press(button(action), false, true);
        check(!t.g.puffs.empty(), "an action opens the glove at once");
    }
}

void play() {
    int clean[5][4]{}, laid[5]{};
    int wins[4]{};
    double seconds[4]{};
    for (int seed = 1; seed <= 40; seed++) {
        Play camp(seed);
        camp.start_heath();
        camp.clock = 0.65;
        camp.blow(0);
        camp.run(8 + seed % 12);
        for (int i = 0; i < 5; i++) laid[i] += blind(camp, kPairs[i]);
        for (int scene = 0; scene < 4; scene++) {
            const bool fire = scene < 2, quiet = !(scene % 2);
            Play g = meadow(seed, fire, quiet);
            for (int i = 0; i < 5; i++) clean[i][scene] += cross(g, kPairs[i], fire, quiet);
            if (scene != 1) continue;
            // Going round is safe until fire runs through the grass below the pool.
            g.kindle(428 + 46 * g.dice.roll(), 796, 15, 0);
            for (int stage = 0; stage < 4; stage++) {
                double best = 0;
                for (int way = 0; way < 5; way++) {
                    const double time = time_across(g, stage, way);
                    if (time && (!best || time < best)) best = time;
                }
                wins[stage] += best > 0;
                seconds[stage] += best;
            }
        }
    }
    for (int i = 0; i < 5; i++) {
        check(laid[i] <= 20, "even a full glove cannot replace watching the wind");
        printf("%s. Fire %d %d. Nose %d %d. Blind %d.\n", kPairs[i].name, clean[i][0], clean[i][1], clean[i][2], clean[i][3], laid[i]);
    }
    for (int stage = 0; stage < 4; stage++)
        printf("Stage %d. Unhurt %d/40 in %.2f seconds.\n", stage, wins[stage], seconds[stage] / std::max(1, wins[stage]));
}
}  // namespace

int main() {
    pieces();
    play();
    return beyond::result();
}
