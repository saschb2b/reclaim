// The four skills, and what the pieces of the land make of them. The wind piece lets the wind carry what the skill sends out. The root piece
// lets something grow where it touches the ground.
//
// There is no list of combinations here: two rules on one skill give the new thing by themselves.
#include "game/rules/rules.h"
#include "game/rules/blade.h"

namespace reclaim {

namespace {
constexpr uint8_t kFedByWind = 1, kRooted = 2;  // Rules::tag
uint32_t bit(const Beast& beast) { return 1u << beast.number; }
}

void Rules::sweep_it() {
    const Hero& h = hero;
    const bool root = has(kRoot, kSweep);
    hero.sweep = Blade::kLasts, hero.cool[kSweep] = 0.42;
    hero.blade = {};
    hero.blade.from = {h.x, h.y};
    tell(Event::kSweeps, h.x, h.y);
    hear(h.x, h.y, carries(underfoot(h.x, h.y)));
    if (Leaf* const leaf = leaf_below_hero()) {  // The blade is an oar, too.
        leaf->across += std::cos(h.dir) * 34, leaf->down += std::sin(h.dir) * 34;
        ripple(h.x - std::cos(h.dir) * 16, h.y - std::sin(h.dir) * 16, 100);
    }
    each_foe([&](Beast& foe) {
        if (is_apart(foe)) return;
        const double far = length(foe.x - h.x, foe.y - h.y);
        const double aside = turn(h.dir, std::atan2(foe.y - h.y, foe.x - h.x));
        if (far >= Blade::kReach + size_of(foe) || (far >= 14 && std::fabs(aside) >= 1.1)) return;
        // A soft body lets the edge in to its middle. A hard one stops it at the skin.
        const double before = is_hard(foe) ? Blade::touches(far, size_of(foe)).before * Blade::side(h.dir) : 0;
        hero.blade.touches.push_back({foe.number, Blade::arrives(h.dir, aside - before), foe.state == Beast::kSleep});
    });
    land.each(h.x + std::cos(h.dir) * 18, h.y + std::sin(h.dir) * 18, 20, [&](int cell, double, double) {
        const size_t i = static_cast<size_t>(cell);
        if (fire[i] > 0) fire[i] = 0, land.grass[i] = static_cast<float>(static_cast<double>(land.grass[i]) * 0.5);
    });
    if (has(kWind, kSweep)) {
        Gust gust{h.x + std::cos(h.dir) * 16, h.y + std::sin(h.dir) * 16, std::cos(h.dir) * 175, std::sin(h.dir) * 175};
        gust.root = root && !is_below(h), gust.low = is_low(h);
        gusts.push_back(gust);
    } else if (root && !is_below(h)) {
        for (const double a : {-0.75, 0.0, 0.75}) grow(Growth::kHedge, h.x + std::cos(h.dir + a) * 27, h.y + std::sin(h.dir + a) * 27, 12, 8);
    }
}

// The press chooses whom she caught. The edge decides when. One sweep spends only its longest pause.
void Rules::step_blade(double dt) {
    Sweep& blade = hero.blade;
    if (dead > 0) {
        blade = {};
        return;
    }
    const double spent = blade.pause;
    for (Sweep::Touch& touch : blade.touches) {
        touch.left -= dt;
        if (touch.left > 0) continue;
        each_foe([&](Beast& foe) {
            if (foe.number == touch.number) strike(foe, touch.asleep ? 2 : 1, blade.from.x, blade.from.y, 240, true);
        });
    }
    auto& left = blade.touches;
    left.erase(std::remove_if(left.begin(), left.end(), [](const Sweep::Touch& touch) { return touch.left <= 0; }), left.end());
    blade.pause = std::max(spent, hero.hit_stop);
    hero.hit_stop = blade.pause - spent;
}

void Rules::step_gusts(double dt) {
    for (Gust& one : gusts) {
        const Point way = wind_at(one.x, one.y, one.low);
        one.t += dt;
        one.across += (way.x * 3.6 - one.across * 0.7) * dt, one.down += (way.y * 3.6 - one.down * 0.7) * dt;
        one.x += one.across * dt, one.y += one.down * dt;
        one.low = land.is_low(one.low, one.x, one.y);
        const bool passes = one.low && land.bridge_at(one.x, one.y) == kPassage;
        const double speed = length(one.across, one.down);
        const int cell = land.at(one.x, one.y);
        one.r = std::min(42.0, one.r + speed * 0.09 * dt + 5 * dt);
        if (one.t > 2 || speed < 46 || cell < 0 || (land.solid[static_cast<size_t>(cell)] && !passes)) {
            one.over = true;
            continue;
        }
        each_foe([&](Beast& foe) {
            if (one.hit & bit(foe) || length(foe.x - one.x, foe.y - one.y) >= one.r + size_of(foe) || (passes && !is_low(foe))) return;
            one.hit |= bit(foe);
            strike(foe, 1, one.x - one.across, one.y - one.down, 150);
        });
        const size_t i = static_cast<size_t>(cell);
        if (fire[i] > 0) fly_ember({one.x, one.y}, {one.x + one.across / speed * 20, one.y + one.down / speed * 20}, 0, tag[i]);  // It fans a fire.
        one.sown += speed * dt;
        if (one.root && one.sown > 24) {
            one.sown = 0;
            if (depth_of(cell) < 0.05) grow(Growth::kHedge, one.x, one.y, 13, 9);
        }
    }
    gusts.erase(std::remove_if(gusts.begin(), gusts.end(), [](const Gust& one) { return one.over; }), gusts.end());
}

void Rules::throw_it(Skill kind) {
    const bool is_stone = kind == kThrow, by_wind = has(kWind, kind);
    const double speed = is_stone ? 262 : 158;
    hero.cool[kind] = is_stone ? 0.55 : 1.3, hero.throwing = 0.2;
    tell(Event::kThrows, hero.x, hero.y);
    Shot shot{kind, hero.x, hero.y, std::cos(hero.dir) * speed, std::sin(hero.dir) * speed};
    shot.lasts = is_stone ? (by_wind ? 2.7 : 0.72) : 0.55;
    shot.wind = by_wind, shot.root = has(kRoot, kind) && !is_below(hero), shot.low = is_low(hero);
    shots.push_back(shot);
}

void Rules::step_shots(double dt) {
    for (Shot& one : shots) {
        const Point way = wind_at(one.x, one.y, one.low);
        const bool is_stone = one.kind == kThrow;
        const double takes = is_stone ? (one.wind ? 7 : 1.7) : 3, slows = one.wind && is_stone ? 0.9 : 0.35;
        one.t += dt;
        one.across += (way.x * takes - one.across * slows) * dt, one.down += (way.y * takes - one.down * slows) * dt;
        one.x += one.across * dt, one.y += one.down * dt;
        one.low = land.is_low(one.low, one.x, one.y);
        const bool passes = one.low && land.bridge_at(one.x, one.y) == kPassage;
        const int cell = land.at(one.x, one.y);
        bool lands = one.t >= one.lasts;
        if (cell < 0 || (land.solid[static_cast<size_t>(cell)] && !passes)) lands = true, one.x -= one.across * dt * 2, one.y -= one.down * dt * 2;
        if (is_stone) {
            each_foe([&](Beast& foe) {
                if (one.hit & bit(foe) || length(foe.x - one.x, foe.y - one.y) > 6 + size_of(foe) || (passes && !is_low(foe))) return;
                one.hit |= bit(foe);
                strike(foe, one.wind && length(one.across, one.down) > 300 ? 2 : 1, one.x - one.across, one.y - one.down, 90);
                if (!one.wind) lands = true;
            });
            one.sown += length(one.across, one.down) * dt;
            if (one.wind && one.root && one.sown > 58) {
                one.sown = 0;
                if (depth_at(one.x, one.y) < 0.05) grow(Growth::kThorn, one.x, one.y, 13, 8);
            }
        }
        if (lands) one.over = true, land_it(one);
    }
    shots.erase(std::remove_if(shots.begin(), shots.end(), [](const Shot& one) { return one.over; }), shots.end());
}

void Rules::land_it(const Shot& shot) {
    const bool wades = depth_at(shot.x, shot.y) > 0.05;
    if (shot.kind == kThrow) {
        tell(wades ? Event::kPlop : Event::kKnock, shot.x, shot.y);
        hear(shot.x, shot.y, 140, true);
        if (wades) ripple(shot.x, shot.y, 175);
        if (shot.root && !wades) grow(Growth::kThorn, shot.x, shot.y, 22, 9);
        return;
    }
    if (wades) return tell(Event::kHiss, shot.x, shot.y);
    const uint8_t given = static_cast<uint8_t>((shot.wind ? kFedByWind : 0) | (shot.root ? kRooted : 0));
    notes.fires++;
    land.each(shot.x, shot.y, 13, [&](int cell, double, double) { ignite(cell, given, true); });
    tell(Event::kEmberFalls, shot.x, shot.y);
    if (shot.wind) sparks.push_back({shot.x, shot.y, 2.6, 0, given});
}

// A fire that the wind piece feeds: it wanders with the wind and throws sparks ahead.
void Rules::step_sparks(double dt) {
    for (Spark& one : sparks) {
        const Point way = wind_at(one.x, one.y);
        one.x += way.x * 0.8 * dt, one.y += way.y * 0.8 * dt;
        one.t -= dt, one.next -= dt;
        if (one.next > 0) continue;
        one.next = 0.17;
        const double a = wind.a + (dice.roll() - 0.5) * 0.9, far = 14 + dice.roll() * 78, x = one.x + std::cos(a) * far, y = one.y + std::sin(a) * far;
        fly_ember({one.x, one.y}, {x, y}, 9, one.tag);
    }
    sparks.erase(std::remove_if(sparks.begin(), sparks.end(), [&](const Spark& one) { return one.t <= 0 || land.at(one.x, one.y) < 0; }), sparks.end());
}

void Rules::roll_it() {
    const bool by_wind = has(kWind, kRoll);
    const double tail = std::max(0.0, std::cos(turn(hero.dir, wind.a))) * std::min(1.0, gust(hero.x, hero.y) * 1.25);
    hero.blade = {};
    hero.flies = by_wind;
    hero.roll = by_wind ? 0.2 + 0.62 * tail : Hero::kDodge;
    hero.cool[kRoll] = hero.roll + (by_wind ? 0.3 : 0);
    hero.roll_phase = hero.hit_stop = hero.sweep = hero.throwing = 0;
    hero.sown = 0;
    tell(by_wind ? Event::kGlides : Event::kRolls, hero.x, hero.y);
    hear(hero.x, hero.y, 34);
}

}  // namespace reclaim
