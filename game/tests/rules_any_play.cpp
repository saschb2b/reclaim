// Presses anything at any time, for a whole day of the land in each play. Nothing may break, whatever happens.
#include <cmath>
#include <string>

#include "game/rules/rules.h"
#include "system_checks.h"

using namespace reclaim;
using beyond::check;

namespace {

enum Where { kAtHome, kDry, kGreen, kEverything };
constexpr const char* kNames[] = {"at home", "dry", "green", "green with everything"};

// What is wrong right now, or nothing.
std::string wrong(const Rules& g) {
    const auto is_somewhere = [](const Body& one) { return std::isfinite(one.x) && std::isfinite(one.y); };
    const Hero& hero = g.hero;
    if (!is_somewhere(hero)) return "the hero is nowhere";
    for (const std::vector<Beast>* const all : {&g.wolves, &g.sleepers, &g.old}) for (const Beast& one : *all) if (!is_somewhere(one)) return "a beast is nowhere";
    for (const Person& one : g.people) if (!is_somewhere(one)) return "one of the people is nowhere";
    for (const Sheep& one : g.sheep) if (!is_somewhere(one)) return "a sheep is nowhere";
    if (!is_somewhere(g.dog)) return "the dog is nowhere";
    const int cell = g.land.at(hero.x, hero.y);
    if (cell < 0 || g.is_blocked(hero.x, hero.y, Rules::kFlying)) return "the hero is inside something";
    const bool plays = !g.cut.on() && !g.panel.open() && !g.over && g.dead <= 0;
    if (plays && hero.roll <= 0 && hero.immune <= 0 && g.depth_at(hero.x, hero.y) > kDeep && !g.is_carried(hero.x, hero.y)) return "the hero stands in deep water";
    if (g.growth.size() > 90 || g.puffs.size() >= 60 || g.shots.size() >= 60 || g.rings.size() > 90) return "something piles up";
    return {};
}

void play(Where where, int seed) {
    Rules g(seed);
    if (where == kAtHome) g.start_home();
    else g.start_heath(where != kDry);
    if (where == kEverything) g.have[kRoot] = true, g.garden = 2, g.wake_old();
    uint32_t r = static_cast<uint32_t>(seed) * 7919u;
    const auto dice = [&] { r = r * 1103515245u + 12345u; return r / 4294967296.0; };
    double dir = 0;
    std::string bad;
    int step = 0;
    for (; step < kDay * 60 && bad.empty(); step++) {
        if (dice() < 0.02) dir = dice() * kTau;
        if (where != kAtHome && dice() < 0.0006) {  // and somewhere else
            const double x = 200 + dice() * 1500, y = 200 + dice() * 850;
            if (g.fits(x, y, 6, Rules::kAsHero)) g.hero.x = x, g.hero.y = y, g.hero.safe = {x, y};
        }
        if (where != kAtHome && dice() < 0.001) for (int8_t& on : g.on) on = static_cast<int8_t>(dice() * kSkills);
        Input in;
        in.x = std::cos(dir), in.y = std::sin(dir);
        in.sweep = dice() < 0.04, in.stone = dice() < 0.03, in.ember = dice() < 0.01, in.roll = dice() < 0.02, in.act = dice() < 0.03, in.hold = dice() < 0.5;
        in.up = dice() < 0.02, in.down = dice() < 0.02, in.left = dice() < 0.01, in.right = dice() < 0.01, in.back = dice() < 0.005;
        g.events.clear();
        g.step(1.0 / 60, in);
        bad = wrong(g);
    }
    check(bad.empty(), std::string(kNames[where]) + ", " + std::to_string(seed) + ": after " + std::to_string(step / 60) + " s " + bad + " at " +
                           std::to_string(static_cast<int>(g.hero.x)) + ", " + std::to_string(static_cast<int>(g.hero.y)));
}

}  // namespace

int main() {
    for (const Where where : {kAtHome, kDry, kGreen, kEverything}) for (int seed = 1; seed <= 6; seed++) play(where, seed);
    return beyond::result();
}
