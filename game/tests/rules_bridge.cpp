// The road crosses the old channel on a bridge. She can walk below it while the six walk above.
#include "play.h"

using namespace reclaim;
using beyond::check;

namespace {

constexpr Point kWest{582, 606}, kEast{698, 722}, kOver{628, 652}, kNorth{700, 612}, kSouth{576, 690};
constexpr Point kUpstream{606, 625}, kDownstream{650, 684};

Play begin(int seed = 1, double clock = 0.3) {
    Play g(seed);
    g.start_heath();
    g.clock = clock;
    g.blow(0);
    return g;
}

bool is_in(const Play& g) { return g.land.channel.at(g.hero.x, g.hero.y).inside(); }

// Straight along the floor, from one bend to the next
bool along(Play& g, bool east, Input with = {}) {
    Line way{kWest, kUpstream, kDownstream, {670, 704}, kEast};
    if (!east) std::reverse(way.begin(), way.end());
    for (const Point& to : way) {
        const bool there = g.wait(6, [&] {
            Input in = g.to(to.x, to.y);
            in.run = with.run, in.roll = with.roll;
            g.press(in);
            return length(g.hero.x - to.x, g.hero.y - to.y) < 9 || g.hero.hp < kHearts;
        });
        if (!there || g.hero.hp < kHearts) return false;
    }
    return true;
}

void both_ends() {
    for (const bool east : {true, false}) for (const int how : {0, 1, 2}) {
        Play g = begin();
        g.wolves.clear();
        const Point from = east ? kWest : kEast;
        g.put(from.x, from.y);
        Input with;
        with.run = how == 1, with.roll = how == 2;
        check(along(g, east, with), "she gets through below the bridge");
        check(!g.is_below(g.hero) && is_in(g), "and comes out in the channel");
        g.run(1);  // out of the roll
        g.put(from.x, from.y);
        const Point other = east ? kEast : kWest;
        check(g.wait(8, [&] { return g.is_below(g.hero) && carries(g.underfoot(g.hero.x, g.hero.y)) == 60; }, g.to(other.x, other.y)), "the mud goes on below the bridge");
    }
}

void road() {
    Play g = begin();
    g.wolves.clear();
    g.put(kNorth.x, kNorth.y);
    check(g.walk(kSouth.x, kSouth.y), "the road goes on over the bridge");
    bool low = false;
    g.put(kOver.x, kOver.y);
    check(!g.is_low(g.hero), "on the bridge she is not below it");
    for (int i = 0; i < 16; i++) {  // No way down over its edge, on foot, with a roll or shoved by a blow
        const double a = i * kTau / 16;
        for (const int how : {0, 1, 2}) {
            g.put(kOver.x, kOver.y);
            g.hero.low = false, g.hero.roll = 0, g.hero.immune = 0, g.hero.hp = kHearts;
            for (double& left : g.hero.cool) left = 0;
            Input in{std::cos(a), std::sin(a)};
            in.roll = how == 1;
            if (how == 2) g.hurt_hero(1, g.hero.x - std::cos(a) * 6, g.hero.y - std::sin(a) * 6);
            else g.wait(0.7, [&] { low |= g.is_low(g.hero); return false; }, in);
            low |= g.is_low(g.hero);
            check(!g.is_blocked(g.hero.x, g.hero.y, Rules::kOnFoot), "she stands on the road");
        }
    }
    check(!low, "nobody falls from the bridge into the channel");
}

// Shoved and rolled about below it, she stays down there.
void lips() {
    Play g = begin();
    g.wolves.clear();
    for (const Point& from : {kUpstream, kDownstream}) for (int i = 0; i < 16; i++) for (const int how : {0, 1, 2}) {
        g.put(from.x, from.y);
        g.hero.roll = 0, g.hero.hp = kHearts;
        check(g.wait(2, [&] { return g.is_below(g.hero); }, g.to(kOver.x, kOver.y)), "she walks in from the channel");
        g.run(0.1, g.to(kOver.x, kOver.y));
        for (double& left : g.hero.cool) left = 0;
        g.hero.immune = 0;
        const double a = i * kTau / 16;
        Input in{std::cos(a), std::sin(a)};
        in.roll = how == 1;
        if (how == 2) g.hurt_hero(1, g.hero.x - std::cos(a) * 6, g.hero.y - std::sin(a) * 6);
        else g.run(0.5, in);
        check(g.is_below(g.hero) || (is_in(g) && !g.land.bridge_at(g.hero.x, g.hero.y)), "a wall on each side keeps her in the channel");
    }
}

void apart() {
    Play g = begin(1, 0.7);
    g.put(kUpstream.x, kUpstream.y);
    check(g.wait(2, [&] { return g.is_below(g.hero) && length(g.hero.x - kOver.x, g.hero.y - kOver.y) < 6; }, g.to(kOver.x, kOver.y)), "she stands below");
    g.wolves.resize(1);
    Beast& w = g.wolves[0];
    w.x = kOver.x + 3, w.y = kOver.y, w.hp = 4, w.rising = 0;
    w.state = Beast::kGuard, w.post = {w.x, w.y}, w.dir = std::atan2(g.hero.y - w.y, g.hero.x - w.x), w.trip = Beast::kRange;
    check(!g.is_in_view(w, g.hero) && !g.is_in_view(g.hero, w), "neither sees the other through the road");
    const Point before{g.hero.x, g.hero.y}, above{w.x, w.y};
    w.state = Beast::kLeap, w.t = 0, w.bit = false;
    g.press(button(&Input::sweep));
    g.run(0.1);
    check(g.hero.hp == kHearts && w.hp == 4, "no bite and no blade goes through it");
    check(length(g.hero.x - before.x, g.hero.y - before.y) < 0.01, "and nobody is pushed aside by steps overhead");
    check(!w.bit && length(w.x - above.x, w.y - above.y) > 1, "the leap goes on over her");
    g.hero.low = false, g.hero.sweep = 0;
    w.x = g.hero.x + 8, w.y = g.hero.y - 4, w.state = Beast::kLeap, w.t = w.hit_stop = 0, w.dir = kPi, g.hero.immune = 0;
    g.run(0.1);
    check(g.hero.hp < kHearts, "on the road the same leap hits");
}

void winds() {
    Play g = begin();
    g.wolves.clear();
    g.blow(kPi / 4);
    g.put(kUpstream.x - 12, kUpstream.y - 10);
    g.run(1.6);
    check(std::any_of(g.puffs.begin(), g.puffs.end(), [](const Puff& p) { return p.low && p.x > 645 && p.y > 675; }), "her scent goes on below the bridge");
    check(std::none_of(g.puffs.begin(), g.puffs.end(), [&](const Puff& p) { return !p.low && g.land.bridge_at(p.x, p.y) == kPassage; }), "and never comes up through the road");
    check(g.gust(606, 625) > 0.2 && g.gust(650, 684) > 0.2, "the wind follows the bed on both sides of it");
}

void floor() {
    const Land land = make_heath();
    int loud = 0, quiet = 0;
    Play g = begin();
    for (size_t i = 0; i < land.cells(); i++) {
        const Point p = land.middle(static_cast<int>(i));
        if (land.ground[i] == Ground::kSkins) loud++, check(carries(g.underfoot(p.x, p.y)) == 60, "curled mud is loud");
        else if (land.channel.at(p.x, p.y).low() && !land.solid[i] && !land.bridge[i]) quiet++, check(carries(g.underfoot(p.x, p.y)) == 38, "the shaded strip is quiet");
    }
    printf("Floor: %d loud cells, %d quiet ones\n", loud, quiet);
    check(loud > quiet && quiet > 20, "most of the floor is loud and one strip is not");
}

// The evening walk, with her below. Counts how many of the six are overhead at once.
void evening() {
    int crossed = 0, bitten = 0, called = 0, most = 0;
    for (int seed = 1; seed <= 20; seed++) {
        Play g(31 * seed);
        g.start_heath();
        g.clock = 0.53;
        g.place_pack();
        g.put(kUpstream.x, kUpstream.y);
        g.wait(2, [&] { return length(g.hero.x - kOver.x, g.hero.y - kOver.y) < 4; }, g.to(kOver.x, kOver.y));
        uint32_t seen = 0;
        g.wait(40, [&] {
            int over = 0;
            for (const Beast& w : g.wolves) if (g.land.bridge_at(w.x, w.y) == kPassage) seen |= 1u << w.number, over++;
            most = std::max(most, over);
            return g.hunted();
        });
        for (int k = 0; k < 6; k++) crossed += (seen >> k) & 1;
        called += g.hunted(), bitten += g.hero.hp < kHearts;
    }
    printf("Evening: %d of 120 walked over her, %d hunts, %d bites, most at once %d\n", crossed, called, bitten, most);
    check(crossed == 120 && !called && !bitten, "all six pass overhead and none finds her");
}

// From the fork before the bridge to the heath behind it, forty times each way. On the floor she keeps to the shaded wall, walks over the curled mud, or does that
// and stands still whenever somebody is on the bridge.
enum Way { kRoad, kWall, kMud, kCareful, kHurries };
constexpr const char* kWays[] = {"road", "along the wall", "over the mud", "over the mud, and she waits", "along the wall, but she runs"};
struct Trip {
    int there = 0, called = 0, bitten = 0, stopped = 0, jumped = 0;
    double seconds = 0;
};
Trip travel(const std::vector<Play>& starts, Way way) {
    static const Line kLines[] = {
        {{628, 652}, {668, 624}, {753, 569}, {879, 449}, {955, 401}},
        {{628, 722}, {682, 756}, {722, 758}, {734, 738}, {706, 712}, {683, 698}, {661, 674}, {640, 647}, {622, 622}, {604, 604}, {584, 590}, {562, 581}, {526, 583}, {498, 574}},
        {{628, 722}, {682, 756}, {722, 758}, {734, 738}, {698, 726}, {664, 706}, {644, 684}, {628, 652}, {598, 628}, {574, 610}, {556, 594}, {526, 583}, {498, 574}},
    };
    Trip sum;
    for (Play g : starts) {
        g.put(588, 684);
        bool there = true, called = false, stopped = false, jumped = false;
        const double start = g.time;
        for (const Point& to : kLines[way == kHurries ? kWall : std::min<int>(way, kMud)]) {
            bool near = false;
            for (int i = 0; i < 25 * 60 && there && !near; i++) {
                const bool is_watched = std::any_of(g.wolves.begin(), g.wolves.end(), [&](const Beast& w) {
                    return w.state == Beast::kOver || (!w.hunts() && length(w.x - kOver.x, w.y - kOver.y) < 62);
                });
                const bool waits = way == kCareful && is_watched && g.is_low(g.hero) && length(g.hero.x - kOver.x, g.hero.y - kOver.y) < 92;
                Input in = waits ? Input{} : g.to(to.x, to.y);
                in.run = way == kHurries;
                g.press(in);
                called |= g.hunted();
                for (const Beast& w : g.wolves) stopped |= w.state == Beast::kOver, jumped |= w.state == Beast::kDrops;
                near = length(g.hero.x - to.x, g.hero.y - to.y) < 7;
                there = g.hero.hp == kHearts;
            }
            there = there && near;
        }
        const double took = g.time - start;
        const Point on = way == kRoad ? Point{1220, 370} : Point{434, 588};
        for (int i = 0; i < 4 * 60; i++) g.press(g.to(on.x, on.y));  // She walks on, and a hunt goes on behind her.
        called |= g.hunted();
        sum.there += there, sum.called += called, sum.bitten += g.hero.hp < kHearts, sum.stopped += stopped, sum.jumped += jumped, sum.seconds += took / 40;
    }
    return sum;
}

void trips() {
    int bitten[5]{}, hunted = 0;
    std::vector<Play> dusks, nights;
    for (int seed = 1; seed <= 40; seed++) {  // The evening passes, and so the wind turns as it does for a player.
        Play g(31 * seed);
        g.start_heath();
        g.sleep_until(0.535);
        g.run(seed * 0.3);
        dusks.push_back(g);
        g.sleep_until(0.62);
        g.run(5 + seed * 2.4);
        nights.push_back(g);
    }
    for (const bool is_dusk : {true, false}) for (const Way way : {kRoad, kWall, kMud, kCareful, kHurries}) {
        const Trip one = travel(is_dusk ? dusks : nights, way);
        printf("%s, %s. %d/40 there unhurt, one stopped over her %d, jumped down %d, hunted %d, bitten %d, %.1f s\n", is_dusk ? "Dusk" : "Night", kWays[way], one.there, one.stopped, one.jumped, one.called,
               one.bitten, one.seconds);
        if (!is_dusk) bitten[way] = one.bitten;
        if (!is_dusk && way == kRoad) hunted = one.called;
    }
    check(hunted >= 38 && bitten[kRoad] >= 14, "the pair hunts whoever walks on the road at night");
    check(bitten[kMud] >= 14 && bitten[kMud] <= 26, "whoever hurries over the mud is bitten about every second time");
    check(bitten[kWall] <= 5 && bitten[kCareful] <= 5, "quiet feet and patience get through");
}

// The sign that one can run may not come where a run is heard.
void sign() {
    Play g = begin();
    g.wolves.clear();
    g.put(kDownstream.x, kDownstream.y);
    g.signs.run = State::FirstSigns::kLasts;
    g.run(0.2);
    check(g.signs.run == -1, "in the bed the sign goes, and it may come again");
    bool seen = false;
    g.wait(8, [&] { seen |= g.signs.run > 0; return length(g.hero.x - kUpstream.x, g.hero.y - kUpstream.y) < 6; }, g.to(kUpstream.x, kUpstream.y));
    check(!seen, "and nobody is told to run there");
}

// The night is filled in for whoever sleeps through it. Then the pair of the mud goes on over the bridge, too.
void slept() {
    std::vector<Point> at;
    for (const double clock : {0.620, 0.625, 0.631, 0.638, 0.646}) {
        Play g(31);
        g.start_heath();
        g.clock = clock;
        g.place_pack();
        at.push_back({g.wolves[0].x, g.wolves[0].y});
    }
    bool moves = false;
    for (const Point& one : at) moves |= length(one.x - at[0].x, one.y - at[0].y) > 60;
    check(moves, "nobody waits on the bridge all night");
}

// At first light all six come home past the bed and over the bridge's southern road.
void morning() {
    Play g(31);
    g.start_heath();
    g.clock = 0.9;
    g.place_pack();
    g.put(40, 620);
    const bool home = g.wait(110, [&] { return std::all_of(g.wolves.begin(), g.wolves.end(), [](const Beast& w) { return w.trip == Beast::kBed && w.state == Beast::kSleep; }); });
    check(home, "all six find their beds again");
}

}  // namespace

int main() {
    both_ends();
    road();
    lips();
    apart();
    winds();
    floor();
    evening();
    morning();
    slept();
    sign();
    trips();
    return beyond::result();
}
