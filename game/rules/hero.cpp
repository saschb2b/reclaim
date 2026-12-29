// The hero: how she moves, and what happens to her.
#include "game/rules/rules.h"

namespace reclaim {

void Rules::step_hero(double dt, const Input& input) {
    constexpr double kPace = 98, kRun = 150, kRolls = 250, kGlides = 262, kStep = 30;
    Hero& h = hero;
    for (double& left : h.cool) left = std::max(0.0, left - dt);
    for (double* const left : {&h.immune, &h.sweep, &h.throwing, &h.laid}) *left = std::max(0.0, *left - dt);
    h.moves = false;
    const double much = std::min(1.0, length(input.x, input.y));
    if (!input.run || !much || hold > 0 || h.sits || h.roll > 0) h.run = 0;
    if (h.sits) {
        if (much > 0.5) h.sits = false;
        return;
    }
    const int here = land.at(h.x, h.y);
    const size_t i = static_cast<size_t>(here);
    const double depth = depth_of(here);
    h.wet = depth;
    const bool hedge = growth_at(Growth::kHedge, h.x, h.y), reed = !hedge && is_wet(here) && static_cast<double>(land.reed[i]) > 0.35 && fire[i] <= 0;
    h.hidden = hedge ? 1 : reed ? 0.9 : static_cast<double>(land.grass[i]) > 0.6 && !is_wet(here) ? 0.45 : 0;

    if (input.roll && h.roll <= 0 && h.cool[kRoll] <= 0 && hold <= 0) {
        h.run = 0;
        if (input.dodge_dir.x || input.dodge_dir.y) h.dir = std::atan2(input.dodge_dir.y, input.dodge_dir.x);
        else if (much > 0) h.dir = std::atan2(input.y, input.x);
        roll_it();
    }
    if (h.roll > 0) {
        h.roll -= dt;
        const double speed = h.flies ? kGlides + 70 * std::max(0.0, std::cos(turn(h.dir, wind.a))) : kRolls, x = h.x, y = h.y;
        const double ahead_x = x + std::cos(h.dir) * 12, ahead_y = y + std::sin(h.dir) * 12;
        if (has(kRoot, kRoll) && depth_at(ahead_x, ahead_y) > 0.3 && !is_carried(ahead_x, ahead_y)) grow(Growth::kRaft, ahead_x, ahead_y, 15, 14);
        go(h, std::cos(h.dir) * speed * dt, std::sin(h.dir) * speed * dt, 5, h.flies ? kFlying : kAsHero);
        if (has(kRoot, kRoll)) {
            h.sown += length(h.x - x, h.y - y);
            if (h.sown > 15) {
                h.sown = 0;
                if (depth_at(h.x, h.y) < 0.05) grow(Growth::kHedge, h.x, h.y, 12, 7);
            }
        }
        if (h.roll <= 0) {
            if (h.flies && depth_at(h.x, h.y) > kDeep && !is_carried(h.x, h.y)) {
                fall_in();
            } else if (depth_at(h.x, h.y) > 0.05 && !is_carried(h.x, h.y)) {
                ripple(h.x, h.y, 90);
                tell(Event::kSplash, h.x, h.y);
            }
            h.flies = false;
        }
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
            if (!h.moves) h.run = 0;
            // Count the ground she covered in full steps. A wall stops her boots and their sound together.
            h.reach = lerp(20, Hero::kCycle, much) / Hero::kCycle;
            const double walked = length(h.x - from.x, h.y - from.y) / h.reach;
            h.stride += walked;
            h.walked += walked;
            if (h.stride > kStep) {
                h.stride = 0;
                const bool wades = depth > 0.05 && !is_carried(h.x, h.y);
                tell(wades ? Event::kWade : Event::kFoot, h.x, h.y);
                if (wades) ripple(h.x, h.y, 84);
                else hear(h.x, h.y, 38);
            }
        }
        if (input.sweep && h.cool[kSweep] <= 0 && hold <= 0) sweep_it();
        if (input.stone && h.cool[kThrow] <= 0 && hold <= 0) throw_it(kThrow);
        if (input.ember && h.cool[kEmber] <= 0 && hold <= 0) throw_it(kEmber);
    }
    h.still = h.moves || h.roll > 0 ? 0 : h.still + dt;
    if (fire[static_cast<size_t>(land.at(h.x, h.y))] > 0) hurt_hero(1, h.x, h.y);
    if (h.roll > 0) return;
    if (depth_at(h.x, h.y) > kDeep && !is_carried(h.x, h.y)) fall_in();
    else if (depth_at(h.x, h.y) <= kDeep) {
        // The last leaf can go while one foot still needs it. Set both feet on the bank.
        if (depth_at(h.x, h.y) > 0) set_free(h.x, h.y, 5, kAsHero);
        if (depth_at(h.x, h.y) < 0.3 && fire[static_cast<size_t>(land.at(h.x, h.y))] <= 0 && fits(h.x, h.y, 5, kOnFoot)) h.safe = {h.x, h.y};
    }
}

void Rules::fall_in() {
    tell(Event::kSplash, hero.x, hero.y);
    ripple(hero.x, hero.y, 150);
    hero.x = hero.safe.x, hero.y = hero.safe.y;
    hero.roll = 0, hero.immune = 0;
    hurt_hero(1, hero.x, hero.y);
}

bool Rules::hurt_hero(int much, double x, double y) {
    Hero& h = hero;
    if (h.immune > 0 || h.roll > 0 || cut.on() || h.sits || dead > 0) return false;
    h.hp -= much;
    h.immune = 1;
    hold = 0;
    const double far = length(h.x - x, h.y - y);
    if (far > 0) {
        const double dx = (h.x - x) / far * 4, dy = (h.y - y) / far * 4;
        for (int k = 0; k < 6; k++) {
            if (!fits(h.x + dx, h.y + dy, 5, kAsHero)) break;
            h.x += dx, h.y += dy;
        }
    }
    tell(Event::kHurt, h.x, h.y);
    if (h.hp <= 0) dead = 2.2, notes.fell++;
    return true;
}

// She wakes where she rested last, and so does everybody else.
void Rules::come_back() {
    Hero& h = hero;
    h.x = rest.x, h.y = rest.y, h.hp = kHearts, h.immune = 1.5, h.roll = 0, h.sits = h.flies = false;
    set_free(h.x, h.y, 5, kAsHero);
    puffs.clear();
    hold = 0;
    for (Beast& wolf : wolves) {
        if (wolf.hp <= 0 || wolf.under || wolf.rising > 0) continue;
        wolf.hp = 4;
        lie_to(wolf);
        wolf.x = wolf.post.x, wolf.y = wolf.post.y;
        wolf.state = is_night() && !wolf.keeps ? Beast::kSleep : Beast::kRest;
        wolf.suspects = wolf.t = 0;
    }
    for (Beast& one : sleepers) {
        if (one.hp > 0) one.state = Beast::kUnder, one.x = one.post.x, one.y = one.post.y;
    }
    for (Beast& one : old) {
        if (one.state != Beast::kRests) one.hp = std::min(22, one.hp + 5), one.state = Beast::kUnder, one.t = 0;
    }
}

}  // namespace reclaim
