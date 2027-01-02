#include "game/look/hearths.h"

#include <algorithm>
#include <cmath>

#include "game/look/fires.h"
#include "game/look/her_room.h"
#include "game/look/trees.h"

namespace reclaim {

using namespace beyond;

namespace {
constexpr Colour kWarm{1.0f, 0.52f, 0.18f}, kThroughPanes{1.0f, 0.66f, 0.30f}, kGlows{1.0f, 0.30f, 0.08f};
constexpr int kFires = 400, kWindows = 440;  // lamps (OwnEffects::lamp)
constexpr double kFarAway = 420;             // Nobody sees what lies further from her than that.
Colour tint(const Colour& a, const Colour& b, float part) { return a * (1 - part) + b * part; }
}  // namespace

bool Hearths::burns(const Thing& fire, const Rules& state) {
    if (fire.kind != Thing::kFire) return false;
    return state.is_home() ? state.hearth_lit && !state.autumn : state.night() > 0.01 && state.rain < 0.5;
}

double Hearths::high(const Rules& state) {
    constexpr double kEmbers = 0.14;
    if (state.is_home()) return 1;
    // Somebody lights it while there is still sun, and it grows as the light goes, so that nobody sees it switched on.
    return state.clock < 0.6 ? lerp(kEmbers, 1, smooth(0.49, 0.575, state.clock)) : lerp(1, kEmbers, smooth(0.62, 0.77, state.clock));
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
    morning_ = state.at_bench && state.hearth_lit;
    if (state.is_home() && state.indoors.much > 0) show_inside(state, fx);
    if (state.autumn) show_falling_leaves(state, fx);
}

void Hearths::show_fire(const Rules& state, const Thing& fire, int own, Fx& fx) {
    const double restless = 0.86 + 0.09 * std::sin(state.time * 7.3 + own) + 0.05 * std::sin(state.time * 17.1 + own * 3);
    const double burns = state.at_bench ? 0.22 : high(state), low = 1 - burns;
    if (state.at_bench && !state.autumn) morning_smoke(state, fire, fx);
    Fires::hearth(state, fx.at(fire.x, fire.y, 1.5, 3), own, burns, fx);
    const Colour light = tint(kWarm, kGlows, static_cast<float>(low));
    if (low > 0.4) fx.glow(fx.at(fire.x, fire.y, 3, 3), 11, kGlows, static_cast<float>(0.55 * low * restless));
    fx.pool(fx.at(fire.x, fire.y), static_cast<float>(lerp(20, 34, burns)), light, static_cast<float>(0.22 * restless));
    fx.lamp(kFires + own % 30, fx.at(fire.x, fire.y + 3, 15), static_cast<float>(lerp(82, 185, burns)), light * static_cast<float>(lerp(0.70, 1.55, burns) * restless), 5);
}

// A slow fire in the yard. Give each puff the wind at the grate when it left it.
// The older ones drift on while the new ones rise straight up. On the title the fire
// has already been burning for a while.
void Hearths::morning_smoke(const Rules& state, const Thing& fire, Fx& fx) {
    constexpr int kLife = 174, kEvery = 4;
    if (morning_ && !fx.every(kEvery)) return;
    const auto wind = state.wind_at(fire.x, fire.y);
    const double part = smooth(4, 38, length(wind.x, wind.y));
    for (int age = 0; age < (morning_ ? 1 : kLife); age += kEvery) {
        Particle p = fx.at(fire.x, fire.y, 6, 3);
        p.shape = Particle::kPuff;
        p.light = Particle::kBurns;
        p.seed = static_cast<uint8_t>(fx.between(0, 63));
        p.across = static_cast<float>(wind.x / 42) + fx.around(0, 0.025f);
        p.down = static_cast<float>(wind.y / 42) + fx.around(0, 0.035f);
        p.up = static_cast<float>(lerp(0.54, 0.14, part)) * fx.between(0.8f, 1.2f);
        p.size = fx.between(4.5f, 6.5f);
        p.grows = 0.070f;
        p.strength = static_cast<float>(lerp(0.25, 0.50, part));
        p.life = kLife, p.opens = 4, p.fades = 0.68f;
        p.colour = p.last = {0.91f, 0.89f, 0.83f};
        p.age = age;
        p.x += static_cast<float>(age) * p.across;
        p.y += static_cast<float>(age) * p.down;
        p.z += static_cast<float>(age) * p.up;
        fx.add(p, Particles::kTells);
    }
}

// The fire that never goes out, and what it does to the room
void Hearths::show_inside(const Rules& state, Fx& fx) {
    constexpr int kOwn = 77;
    const double restless = 0.88 + 0.08 * std::sin(state.time * 6.1) + 0.05 * std::sin(state.time * 15.7), much = smooth(0.2, 1, state.indoors.much), night = state.night();
    if (much < 0.05) return;
    // The day lies on the boards at the open door.
    const double door = (state.wind.lee_is_east ? 1 : -1) * (Indoors::kHalf - 14);
    fx.pool(fx.at(kHouse.x + door, Indoors::kFront + Indoors::kDoor), 22, Colour{0.62f, 0.74f, 0.95f}, static_cast<float>(0.22 * (1 - clamp(night, 0, 1)) * much));
    if (state.autumn) {  // The hearth is grey. Under the ash it still glows, and nobody sees that before they stand at it.
        const double near = (state.hearth_lit ? 1.6 : 1 - smooth(24, 42, length(state.hero.x - kHearth.x, state.hero.y - kHearth.y))) * much * restless;
        fx.glow(fx.at(kHearth.x + 2, kHearth.y + 1, 3, 6), 9, kGlows, static_cast<float>(0.95 * near));
        fx.lamp(kFires - 1, fx.at(kHearth.x + 2, kHearth.y + 6, 8), 60, kGlows * static_cast<float>(1.1 * near), 3);
        return;
    }
    Fires::hearth(state, fx.at(kHearth.x, kHearth.y + 1, 3, 6), kOwn, 0.8 * much, fx);
    const Particle lamp = fx.at(kHearth.x, kHearth.y + 13, 15);
    fx.lamp(kFires - 1, lamp, static_cast<float>(lerp(140, 170, night)), kWarm * static_cast<float>(lerp(1.2, 1.7, night) * much * restless), 9);
    fx.pool(fx.at(kHearth.x, kHearth.y + 16), 30, kWarm, static_cast<float>(lerp(0.12, 0.26, night) * much * restless));
}

void Hearths::show_house(const Rules& state, const Thing& house, int own, Fx& fx) {
    const bool is_hers = state.is_home();
    if (is_hers && state.indoors.much > 0) return;
    // As add_house builds it
    const double high = is_hers ? 31 : 26, rises = is_hers ? 36 : 23, night = state.night();
    const Particle chimney = fx.at(is_hers ? kHearth.x : house.x + house.wide * 0.19, house.y - house.deep / 2 - 2, high + rises + 8);
    if (is_hers || night > 0.2) show_smoke(state, chimney, own, is_hers ? 0.9f : static_cast<float>(0.75 * Hearths::high(state)), fx);
    if (is_hers && night > 0.3)
        fx.lamp(kWindows, fx.at(house.x, house.y + 17, 12), 92, kThroughPanes * static_cast<float>(0.85 * smooth(0.3, 0.6, night)), 4),
        fx.glow(fx.at(house.x, house.y + 2, 14, 3), 17, kThroughPanes, static_cast<float>(0.42 * smooth(0.3, 0.6, night)));
}

// Puffs that follow one another closely, so that they are one plume. It begins thick and narrow and ends wide and thin.
void Hearths::show_smoke(const Rules& state, const Particle& from, int own, float much, Fx& fx) {
    if (!fx.every(much < 0.5 ? 3 : 7, own * 3)) return;
    const float dark = static_cast<float>(state.night());
    Particle smoke = from;
    smoke.shape = Particle::kPuff;
    smoke.light = Particle::kBurns;
    smoke.seed = static_cast<uint8_t>(fx.between(0, 63));
    smoke.across = fx.around(0, 0.05f);
    smoke.up = fx.between(0.30f, 0.40f);
    smoke.drag = 0.004f;
    smoke.wind = 1.15f;
    const float thick = std::min(0.52f + 0.60f * much, 1.0f);
    smoke.size = fx.between(2.7f, 3.7f) * thick;
    smoke.grows = 0.062f * thick;
    smoke.life = static_cast<int>(fx.between(170, 230));
    smoke.opens = 5;
    smoke.fades = 0.75f;
    smoke.strength = (0.46f + 0.16f * dark) * std::max(much, 0.42f);
    smoke.last = tint(Colour{0.80f, 0.79f, 0.78f}, Colour{0.54f, 0.54f, 0.57f}, dark);
    smoke.colour = smoke.last;
    smoke.cools = 0.3f;
    fx.add(smoke, Particles::kTells);  // Without it nobody sees where the wind comes from.
}

void Hearths::show_falling_leaves(const Rules& state, Fx& fx) {
    constexpr Colour kTurned[] = {{0.80f, 0.55f, 0.18f}, {0.68f, 0.33f, 0.14f}, {0.74f, 0.62f, 0.22f}};
    if (!fx.every(5)) return;
    std::vector<const Thing*> trees;
    for (const Thing& thing : state.land.things) if (thing.kind == Thing::kTree && !keeps_its_leaves(thing) && length(thing.x - state.hero.x, thing.y - state.hero.y) < kFarAway) trees.push_back(&thing);
    if (trees.empty()) return;
    const Thing& tree = *trees[static_cast<size_t>(fx.chance() * 0.999f * static_cast<float>(trees.size()))];
    // It comes from the outside of the crown, and light as it is it takes its time and goes some way with the wind.
    Particle leaf = fx.at(tree.x + static_cast<double>(fx.around(0, 27)) * tree.r, tree.y + static_cast<double>(fx.between(8, 24)), static_cast<double>(fx.between(16, 52)) * tree.r);
    leaf.shape = Particle::kLeaf;
    leaf.seed = static_cast<uint8_t>(fx.between(6, 63));
    leaf.size = fx.between(1.7f, 2.5f);
    leaf.weight = 0.010f, leaf.drag = 0.050f, leaf.bounce = 0, leaf.wind = 0.9f;
    leaf.sways = 0.40f, leaf.turn = fx.between(0, 6.2f), leaf.spin = fx.around(0, 0.05f), leaf.flips = fx.between(0.05f, 0.12f);
    leaf.life = static_cast<int>(fx.between(320, 460)), leaf.opens = 10, leaf.fades = 0.25f, leaf.shades = 0.38f;
    leaf.colour = leaf.last = kTurned[static_cast<size_t>(fx.chance() * 2.99f)];
    fx.add(leaf);
}

}  // namespace reclaim
