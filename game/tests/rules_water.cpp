// The first rain, the lake and what each piece does on its own and with the other.
#include "play.h"

using namespace reclaim;
using beyond::check;

namespace {

Play green(int seed) {
    Play g(seed);
    g.start_heath(true);
    return g;
}

void water() {
    Play g(1);
    g.start_heath();
    g.put(1230, 344);
    for (Beast& w : g.wolves) w.x = 700, w.y = 300;
    const auto deep = [&] {
        int cells = 0;
        for (size_t i = 0; i < g.land.cells(); i++) cells += g.depth_of(static_cast<int>(i)) > kDeep;
        return cells;
    };
    check(deep() == 0, "the lake bed is dry");
    check(g.wait(4.5, [&] { return g.awake; }, button(&Input::hold)) && !g.hero.jar, "she leaves the ashes under the stone");
    g.run(6);
    check(g.rain > 0 && deep() == 0, "first it rains on dust");
    check(g.wait(24, [&] { return g.panel.open(); }) && g.panel.kind == Panel::kBind && g.have[kWind], "the land gives the wind");
    check(deep() > 1500, "water fills the lake");
    for (const Beast& w : g.wolves) check(w.post.y < 360 && w.post.x > 1000, "the pack stays near the spring until dusk");
    check(g.sleepers.size() > 5 && g.leaves.size() > 5, "the sleepers and leaves are there");
    check(g.fits(g.hero.x, g.hero.y, 5, Rules::kAsHero), "the brook leaves her on firm ground");
    g.press(button(&Input::right));
    check(g.has(kWind, kThrow), "the wind can go on a stone");
    g.press(button(&Input::roll));
    check(g.has(kWind, kRoll) && g.panel.open(), "the roll button puts the wind on the roll at once");
    g.press(button(&Input::act));
    check(!g.panel.open(), "she can carry on");
}

void sleepers() {
    for (int seed : {1, 2}) {
        Play g = green(seed);
        g.put(kFords[0].x, kFords[0].y);
        g.run(12);
        check(g.hero.hp == kHearts, "standing still is safe");
        for (int i = 0; i < 20 * 60 && g.hero.hp == kHearts; i++) g.press({std::sin(i / 30.0) > 0 ? 0.6 : -0.6});
        check(g.hero.hp < kHearts, "they feel her wading");
    }

    int stranded = 0;
    for (int seed : {1, 2, 3}) {
        Play g = green(seed);
        g.blow(0);
        g.put(908, 484);  // throw east across the bank, just short of the ford
        g.press(button(&Input::stone));
        bool heard = false;
        g.wait(5, [&] {
            for (const Event& e : g.events) if (e.kind == Event::kPlop) heard = true;
            return g.sleepers.at(1).state == Beast::kStuck;
        });
        stranded += heard && g.sleepers.at(1).state == Beast::kStuck;
    }
    printf("A stone drew the sleeper onto land %d/3 times\n", stranded);
    check(stranded >= 2, "a stone in the brook draws a sleeper onto land");
}

void isle() {
    Play g = green(1);
    g.sleepers.clear();
    g.on[kWind] = kRoll;
    g.blow(kPi / 2);
    g.put_near(1050, 620);
    g.run(1, {0, 0.6});
    Input glide = g.to(kIsle.x, kIsle.y);
    glide.roll = true;
    g.press(glide);
    g.run(2);
    check(kIsle.inside(g.hero.x, g.hero.y) > -14 && g.hero.hp == kHearts, "a glide reaches the isle");

    g = green(2);
    g.sleepers.clear();
    g.blow(kPi);
    const Leaf leaf = g.leaves.at(4);
    g.put(leaf.x, leaf.y);
    bool sailed = false;
    for (int i = 0; i < 40 * 60; i++) {
        const double inside = kIsle.inside(g.hero.x, g.hero.y);
        if (inside > -5 && g.depth_at(g.hero.x, g.hero.y) < 0.1) break;
        Input in = g.to(1090, 765);
        if (inside < -22) {
            g.hero.dir = std::atan2(in.y, in.x);
            in = button(&Input::sweep);
        }
        g.press(in);
        sailed |= g.hero.sails;
    }
    check(sailed && kIsle.inside(g.hero.x, g.hero.y) > -5 && g.depth_at(g.hero.x, g.hero.y) < 0.1 && g.hero.hp == kHearts, "row a leaf to the isle");
}

void pieces(Skill skill, bool wind, bool root, bool awake) {
    Play g(5);
    g.start_heath(awake);
    g.blow(0);
    if (wind) g.on[kWind] = static_cast<int8_t>(skill);
    if (root) g.on[kRoot] = static_cast<int8_t>(skill);
    g.wolves.clear();
    g.sleepers.clear();
    g.put(700, 480);
    const std::string what = std::string(Rules::name_of(skill)) + (wind ? " with wind" : "") + (root ? " with root" : "") + (awake ? " green" : " dry");
    bool carried = false, burnt = false, hedge = false, thorn = false, lily = false;
    constexpr bool Input::*keys[] = {&Input::sweep, &Input::stone, &Input::ember, &Input::roll};
    for (int i = 0; i < (skill == kEmber ? 7 : 3) * 60; i++) {
        Input in{i < 30 ? 0.3 : -1.0};
        in.*keys[skill] = i == 0;
        g.press(in);
        carried |= !g.gusts.empty() || !g.sparks.empty() || g.hero.flies || (skill == kThrow && !g.shots.empty() && g.shots[0].x > 920);
        burnt |= !g.burning.empty();
        for (const Growth& one : g.growth) {
            hedge |= one.kind == Growth::kHedge;
            thorn |= one.kind == Growth::kThorn;
            lily |= one.kind == Growth::kLily;
        }
    }
    check(std::isfinite(g.hero.x + g.hero.y), what + " leaves her on the map");
    check(carried == wind, what + " travels with the wind piece");
    check(burnt == (skill == kEmber), what + " fire");
    check(hedge == (root && (skill == kSweep || skill == kRoll)), what + " hedge");
    check(thorn == (root && skill == kThrow), what + " thorns");
    check(lily == (root && skill == kEmber), what + " lilies");
}

int burnt(bool wind) {
    Play g = green(1);
    g.blow(0);
    g.on[kWind] = wind ? kEmber : kRoll;
    g.put(500, 560);
    g.press(button(&Input::ember));
    g.run(8);
    return static_cast<int>(std::count_if(g.ash.begin(), g.ash.end(), [](float ash) { return ash > 0; }));
}

void bridge() {
    Play g = green(1);
    g.sleepers.clear();
    g.on[kRoot] = kRoll;
    g.blow(0);
    g.put_near(880, 612);
    bool crossed = false;
    for (int i = 0; i < 5 * 60 && g.hero.y <= 700; i++) {
        Input in{0, 1};
        in.roll = g.hero.cool[kRoll] <= 0;
        g.press(in);
        crossed |= g.depth_at(g.hero.x, g.hero.y) > kDeep && g.growth_at(Growth::kRaft, g.hero.x, g.hero.y);
    }
    check(crossed && g.hero.y > 690 && g.hero.hp == kHearts, "the bridge carries her over deep water");
}

}  // namespace

int main() {
    water();
    sleepers();
    isle();
    for (Skill skill : {kSweep, kThrow, kEmber, kRoll}) {
        for (bool wind : {false, true}) for (bool root : {false, true}) for (bool awake : {false, true}) pieces(skill, wind, root, awake);
    }
    const int plain = burnt(false), fed = burnt(true);
    printf("On green grass %d cells burnt without the piece and %d with it\n", plain, fed);
    check(plain < 14 && fed > plain * 5, "only the wind piece feeds a fire on green ground");
    bridge();
    return beyond::result();
}
