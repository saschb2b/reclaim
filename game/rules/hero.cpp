// The hero: how she moves, and what happens to her.
#include "game/rules/rules.h"

namespace reclaim {

void Rules::step_hero(double dt, const Input& input) {
    constexpr double kPace = 98, kRun = 150, kStep = 30;
    Hero& h = hero;
    h.moves = h.braced = false;
    h.immune = std::max(0.0, h.immune - dt);
    h.stumble = h.stumble > dt + 1e-9 ? h.stumble - dt : 0;
    if (h.hit_stop > 0 && !(input.roll && h.stumble <= 0 && h.roll <= 0 && h.cool[kRoll] <= dt)) return;
    if (h.shove.x || h.shove.y) {
        shove_back(h.shove);
        h.shove = {};
    }
    if (h.stumble > 0) return;
    for (double& left : h.cool) left = std::max(0.0, left - dt);
    for (double* const left : {&h.sweep, &h.throwing, &h.laid}) *left = std::max(0.0, *left - dt);
    const double much = std::min(1.0, length(input.x, input.y));
    if (!input.run || !much || hold > 0 || h.sits || h.roll > 0) h.run = 0;
    if (h.sits) {
        if (much > 0.5) h.sits = false;
        return;
    }
    const int here = land.at(h.x, h.y);
    const size_t i = static_cast<size_t>(here);
    const double depth = depth_at(h.x, h.y);
    h.wet = depth;
    const bool hedge = growth_at(Growth::kHedge, h.x, h.y), reed = !hedge && is_wet(here) && static_cast<double>(land.reed[i]) > 0.35 && fire[i] <= 0;
    h.hidden = hedge ? 1 : reed ? 0.9 : static_cast<double>(land.grass[i]) > 0.6 && !is_wet(here) ? 0.45 : 0;

    if (input.roll && h.roll <= 0 && h.cool[kRoll] <= 1e-9 && hold <= 0) {
        h.run = 0;
        if (input.dodge_dir.x || input.dodge_dir.y) h.dir = std::atan2(input.dodge_dir.y, input.dodge_dir.x);
        else if (much > 0) h.dir = std::atan2(input.y, input.x);
        roll_it();
    }
    if (h.roll > 0) {
        step_roll(dt);
    } else {
        if (much > 0 && hold <= 0) {
            const double aim = std::atan2(input.y, input.x);
            // A quarter turn takes an eighth of a second at full speed. A step and a strike aim at once.
            if (h.run > 0 && !input.sweep && !input.stone && !input.ember) {
                const double arc = 2 * kTau * dt / (h.run * much);
                h.dir += clamp(turn(h.dir, aim), -arc, arc);
            } else h.dir = aim;
            if (input.run) h.run = std::min(1.0, h.run + dt / 0.35);
            const double pace = lerp(kPace, kRun, smooth(0, 1, h.run));
            const double speed = lerp(30, pace, much) * (depth > 0.05 && !is_carried(h.x, h.y) ? 0.72 : 1) * (h.sweep > 0 ? 0.5 : 1);
            const Point from{h.x, h.y};
            h.moves = walk_hero(std::cos(h.dir) * speed * dt, std::sin(h.dir) * speed * dt);
            if (!h.moves) h.run = 0, h.braced = true;
            // Count the ground she covered in full steps. A wall stops her boots and their sound together.
            h.reach = lerp(20, Hero::kCycle, much) / Hero::kCycle;
            const double walked = length(h.x - from.x, h.y - from.y) / (h.reach * h.leap());
            h.stride += walked;
            h.walked += walked;
            if (h.stride > kStep) {
                h.stride = 0;
                const bool wades = depth > 0.05 && !is_carried(h.x, h.y);
                tell(wades ? Event::kWade : Event::kFoot, h.x, h.y);
                if (wades) ripple(h.x, h.y, carries(Footing::kWater));
                else hear(h.x, h.y, carries(underfoot(h.x, h.y)) * (1 + h.run));
            }
        }
        if (!h.blade.touches.empty()) step_blade(dt);
        if (input.sweep && h.cool[kSweep] <= 0 && hold <= 0) sweep_it();
        if (input.stone && h.cool[kThrow] <= 0 && hold <= 0) throw_it(kThrow);
        if (input.ember && h.cool[kEmber] <= 0 && hold <= 0) throw_it(kEmber);
    }
    h.still = h.moves || h.braced || h.roll > 0 ? 0 : h.still + dt;
    if (looks_out()) h.dir += turn(h.dir, -kPi / 2) * std::min(1.0, 5 * dt);  // to where there is something to see
    if (fire[static_cast<size_t>(land.at(h.x, h.y))] > 0) hurt_hero(1, h.x, h.y, kGround);
    if (h.roll > 0) return;
    if (depth_at(h.x, h.y) > kDeep && !is_carried(h.x, h.y)) fall_in();
    else if (depth_at(h.x, h.y) <= kDeep) {
        // The last leaf can go while one foot still needs it. Set both feet on the bank.
        if (depth_at(h.x, h.y) > 0) set_free(h.x, h.y, 5, kAsHero);
        if (depth_at(h.x, h.y) < 0.3 && fire[static_cast<size_t>(land.at(h.x, h.y))] <= 0 && fits(h.x, h.y, 5, kOnFoot)) h.safe = {h.x, h.y};
    }
}

// The roll is small between bodies. Against stone or water it always has her full footprint.
void Rules::step_roll(double dt) {
    Hero& h = hero;
    const double x = h.x, y = h.y, c = std::cos(h.dir), s = std::sin(h.dir);
    h.roll = std::max(0.0, h.roll - dt);
    if (h.roll < 1e-9) h.roll = 0;
    if (!h.flies && std::abs(h.roll - Hero::kRise) < 1e-9) h.roll = Hero::kRise;
    double distance;
    if (h.flies) {
        distance = (262 + 70 * std::max(0.0, std::cos(turn(h.dir, wind.a)))) * dt;
        h.roll_phase += (1 - h.roll_phase) * dt / (h.roll + dt);
    } else {
        const double left = std::max(0.0, h.roll - Hero::kRise);
        const double part = left > 0 ? 0.5 * (1 - left / Hero::kTuck) : 1 - 0.5 * std::min(1.0, h.roll / Hero::kRise);
        const auto travel = [](double phase) { return phase < 0.5 ? 108 * phase : 54 + 36 * (phase - 0.5); };
        distance = travel(part) - travel(h.roll_phase);
        h.roll_phase = part;
        h.cool[kRoll] = h.roll;
    }
    const double ahead_x = x + c * 12, ahead_y = y + s * 12;
    if (has(kRoot, kRoll) && depth_at(ahead_x, ahead_y) > 0.3 && !is_carried(ahead_x, ahead_y)) grow(Growth::kRaft, ahead_x, ahead_y, 15, 14);
    h.moves = go(h, c * distance, s * distance, 5, h.flies ? kFlying : kAsHero);
    if (!h.flies && h.moves) {
        each_foe([&](const Beast& foe) {
            if (!h.moves) return;
            const double r = (foe.kind == Beast::kOld ? 34 : 6) + Hero::kTucked;
            const double before = length(foe.x - x, foe.y - y);
            if (beside(foe.x, foe.y, {x, y}, {h.x, h.y}).far < std::min(r, before) - 1e-6)
                h.x = x, h.y = y, h.moves = false;
        });
    }
    if (has(kRoot, kRoll)) {
        h.sown += length(h.x - x, h.y - y);
        if (h.sown > 15) {
            h.sown = 0;
            if (depth_at(h.x, h.y) < 0.05) grow(Growth::kHedge, h.x, h.y, 12, 7);
        }
    }
    if (h.roll > 0) return;
    if (h.flies && depth_at(h.x, h.y) > kDeep && !is_carried(h.x, h.y)) {
        fall_in();
    } else if (depth_at(h.x, h.y) > 0.05 && !is_carried(h.x, h.y)) {
        ripple(h.x, h.y, 90);
        tell(Event::kSplash, h.x, h.y);
    }
    h.flies = false;
}

void Rules::fall_in() {
    tell(Event::kSplash, hero.x, hero.y);
    ripple(hero.x, hero.y, 150);
    hero.x = hero.safe.x, hero.y = hero.safe.y;
    hero.roll = 0, hero.roll_phase = 1, hero.immune = 0;
    hurt_hero(1, hero.x, hero.y);
}

bool Rules::hurt_hero(int much, double x, double y, Harm kind) {
    Hero& h = hero;
    if (h.immune > 0 || (kind != kGround && h.roll > 0 && h.roll_phase < Hero::roll_safe_until) || cut.on() || h.sits || dead > 0) return false;
    h.hp -= much;
    h.immune = 1;
    hold = 0;
    if (kind == kBite && h.run >= 1 - 1e-9 && h.reach >= 1 - 1e-9 && !h.sweep && (h.wet <= 0.05 || is_carried(h.x, h.y))) h.stumble = 0.35;
    h.run = 0;
    const double far = length(h.x - x, h.y - y);
    if (far > 0) {
        const Point step{(h.x - x) / far * 4, (h.y - y) / far * 4};
        if (kind == kBite) h.shove = step;
        else shove_back(step);
    }
    tell(Event::kHurt, h.x, h.y);
    if (h.hp <= 0) dead = 2.2, notes.fell++;
    return true;
}

void Rules::shove_back(Point step) {
    for (int k = 0; k < 6; k++) {
        if (!fits(hero.x + step.x, hero.y + step.y, 5, kAsHero)) break;
        hero.x += step.x, hero.y += step.y;
    }
}

// She wakes where she rested last, and so does everybody else.
void Rules::come_back() {
    leave_mud();
    Hero& h = hero;
    h.blade = {};
    h.roll_phase = 1, h.stumble = h.hit_stop = h.run = 0, h.shove = {};
    h.x = rest.x, h.y = rest.y, h.hp = kHearts, h.immune = 1.5, h.roll = 0, h.sits = h.flies = false;
    set_free(h.x, h.y, 5, kAsHero);
    puffs.clear();
    hold = 0;
    for (Beast& wolf : wolves) {
        if (wolf.hp <= 0 || wolf.under || wolf.rising > 0) continue;
        wolf.hp = 4;
        if (!wolf.hunts() && wolf.state != Beast::kAlert) continue;
        wolf.x = wolf.post.x, wolf.y = wolf.post.y;
        wolf.state = !awake && wolf.trip == Beast::kBed ? Beast::kSleep : Beast::kRest;
        wolf.suspects = wolf.t = 0, wolf.has_aim = false, wolf.ear = {};
    }
    for (Beast& one : sleepers) {
        if (one.hp > 0) one.state = Beast::kUnder, one.x = one.post.x, one.y = one.post.y;
    }
    for (Beast& one : old) {
        if (one.state != Beast::kRests) one.hp = std::min(22, one.hp + 5), one.state = Beast::kUnder, one.t = 0;
    }
}

bool Rules::looks_out() const {
    constexpr double kNear = 26, kWaits = 0.9;
    if (hero.still < kWaits || hero.sweep > 0 || hero.throwing > 0 || cut.on()) return false;
    if (std::none_of(land.lookouts.begin(), land.lookouts.end(), [&](const Point& at) { return length(at.x - hero.x, at.y - hero.y) < kNear; })) return false;
    return std::none_of(wolves.begin(), wolves.end(), [](const Beast& one) { return one.hunts(); });
}

}  // namespace reclaim
