#include "game/look/hearths.h"

#include <algorithm>
#include <cmath>

namespace reclaim {

using namespace beyond;

namespace {
constexpr Colour kFlame{1.0f, 0.55f, 0.14f}, kFlames{1.20f, 0.52f, 0.12f}, kWarm{1.0f, 0.52f, 0.18f}, kThroughPanes{1.0f, 0.66f, 0.30f};
constexpr int kFires = 400, kWindows = 440;  // lamps (OwnEffects::lamp)
constexpr double kFarAway = 420;             // Nobody sees what lies further from her than that.
Colour tint(const Colour& a, const Colour& b, float part) { return a * (1 - part) + b * part; }
}  // namespace

bool Hearths::burns(const Thing& fire, const Rules& state) {
    if (fire.kind != Thing::kFire && fire.kind != Thing::kLamp) return false;
    return state.is_home() ? state.lamp && !state.autumn : state.night() > 0.25 && state.rain < 0.5;
}

void Hearths::show(const Rules& state, Effects& effects) {
    Fx fx(effects);
    int own = 0;
    for (const Thing& thing : state.land.things) {
        own++;
        if (length(thing.x - state.hero.x, thing.y - state.hero.y) > kFarAway) continue;
        if (burns(thing, state)) show_fire(state, thing, own, fx);
        else if (thing.kind == Thing::kHouse && is_lived_in(state)) show_house(state, thing, own, fx);
    }
    if (state.autumn) show_falling_leaves(state, fx);
}

void Hearths::show_fire(const Rules& state, const Thing& fire, int own, Fx& fx) {
    const double restless = 0.86 + 0.09 * std::sin(state.time * 7.3 + own) + 0.05 * std::sin(state.time * 17.1 + own * 3);
    const double wind = state.gust(fire.x, fire.y), c = std::cos(state.wind.a), s = std::sin(state.wind.a);
    constexpr struct { double x, y, size; } kTongues[] = {{0, -1, 11.0}, {-4.8, 1.5, 7.4}, {4.6, 1, 8.0}};
    int number = 0;
    for (const auto& tongue : kTongues) {
        const double much = restless * (0.85 + 0.15 * std::sin(state.time * 11 + number * 2.1));
        fx.flames(fx.at(fire.x + tongue.x + c * wind * 2.5, fire.y + tongue.y + s * wind * 1.5, 1.5, 3), static_cast<float>(tongue.size), kFlame, static_cast<float>(much), own * 3 + number);
        number++;
    }
    Particle top = fx.at(fire.x, fire.y - 1, 14, 2);
    if (fx.every(9, own)) fx.ember(top, kFlames, 0.7f);
    fx.pool(fx.at(fire.x, fire.y), 34, kWarm, static_cast<float>(0.22 * restless));
    fx.lamp(kFires + own % 30, fx.at(fire.x, fire.y + 3, 15), 185, kWarm * static_cast<float>(1.55 * restless), 5);
    top.z += 6;
    show_smoke(state, top, own, 1, true, fx);
}

void Hearths::show_house(const Rules& state, const Thing& house, int own, Fx& fx) {
    const bool is_hers = state.is_home();
    // As add_house builds it
    const double high = is_hers ? 31 : 26, rises = is_hers ? 27 : 23, night = state.night();
    const Particle chimney = fx.at(house.x + house.wide * 0.19, house.y - house.deep / 2 - 2, high + rises + 8);
    if (is_hers || night > 0.2) show_smoke(state, chimney, own, is_hers ? 0.9f : 0.7f, false, fx);
    if (is_hers && night > 0.3)
        fx.lamp(kWindows, fx.at(house.x, house.y + 17, 12), 92, kThroughPanes * static_cast<float>(0.85 * smooth(0.3, 0.6, night)), 4),
        fx.glow(fx.at(house.x, house.y + 2, 14, 3), 17, kThroughPanes, static_cast<float>(0.42 * smooth(0.3, 0.6, night)));
}

// Puffs that follow one another closely, so that they are one plume. It begins thick and narrow and ends wide and thin.
void Hearths::show_smoke(const Rules& state, const Particle& from, int own, float much, bool from_fire, Fx& fx) {
    if (!fx.every(7, own * 3)) return;
    const float dark = static_cast<float>(state.night());
    Particle smoke = from;
    smoke.shape = Particle::kPuff;
    smoke.light = Particle::kBurns;
    smoke.seed = static_cast<uint8_t>(fx.between(0, 63));
    smoke.across = fx.around(0, 0.05f);
    smoke.up = fx.between(0.30f, 0.40f);
    smoke.drag = 0.004f;
    smoke.wind = 1.15f;
    smoke.size = fx.between(2.7f, 3.7f);
    smoke.grows = 0.062f;
    smoke.life = static_cast<int>(fx.between(170, 230));
    smoke.opens = 5;
    smoke.fades = 0.75f;
    smoke.strength = (0.46f + 0.16f * dark) * much;
    smoke.last = tint(Colour{0.80f, 0.79f, 0.78f}, Colour{0.54f, 0.54f, 0.57f}, dark);
    smoke.colour = from_fire ? tint(smoke.last, Colour{0.84f, 0.60f, 0.42f}, 0.35f + 0.35f * dark) : smoke.last;
    smoke.cools = 0.3f;
    fx.add(smoke, Particles::kTells);  // Without it nobody sees where the wind comes from.
}

void Hearths::show_falling_leaves(const Rules& state, Fx& fx) {
    constexpr Colour kTurned[] = {{0.80f, 0.55f, 0.18f}, {0.68f, 0.33f, 0.14f}, {0.74f, 0.62f, 0.22f}};
    if (!fx.every(16)) return;
    std::vector<const Thing*> trees;
    for (const Thing& thing : state.land.things) if (thing.kind == Thing::kTree && length(thing.x - state.hero.x, thing.y - state.hero.y) < kFarAway) trees.push_back(&thing);
    if (trees.empty()) return;
    const Thing& tree = *trees[static_cast<size_t>(fx.chance() * 0.999f * static_cast<float>(trees.size()))];
    fx.leaf(fx.at(tree.x + static_cast<double>(fx.around(0, 24)) * tree.r, tree.y + 6, static_cast<double>(fx.between(24, 52)) * tree.r), fx.between(1.3f, 2.0f), kTurned[static_cast<size_t>(fx.chance() * 2.99f)]);
}

}  // namespace reclaim
