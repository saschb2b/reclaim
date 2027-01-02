// The pack of the heath. It smells far, hears well and sees little at night. A heap gets up again at dawn.
#include "game/rules/rules.h"

namespace reclaim {

namespace {

constexpr int kTough = 4;
// Seconds of stillness on contact. One sweep through a crowd takes only the longest pause.
constexpr double kBladeStop = 0.07, kStruckStop = 0.10, kLastStop = 0.10, kFallStop = 0.13;
constexpr double kDullStop = 0.10, kBiteStop = 0.08, kOtherStop = 0.05;
constexpr double kWarning = 1.55;
constexpr Point kRidge[] = {{560, 110}, {610, 150}, {650, 96}, {700, 140}, {530, 160}, {740, 100}};          // where they live once there is water,
constexpr Point kDrink[] = {{900, 610}, {880, 640}, {925, 598}, {1010, 560}, {985, 566}, {860, 668}};        // and where they drink in the evening
constexpr int kWolves = 6;

}  // namespace

// A change of wind leaves the hills where they are.
void Rules::lie_to(Beast& wolf) {
    wolf.trip = Beast::kBed, wolf.next = 0, wolf.drinks = false, wolf.boards = 0;
    wolf.wind = wind.a;
    wolf.post = awake ? kRidge[wolf.k] : land.pack.beds[static_cast<size_t>(wolf.k)];
    set_free(wolf.post.x, wolf.post.y, 6, kOnFoot);
}

void Rules::make_wolves() {
    wolves.clear();
    for (int k = 0; k < kWolves; k++) {
        Beast wolf;
        wolf.k = wolf.number = k;
        wolf.state = awake ? Beast::kRest : Beast::kSleep;
        wolf.hp = kTough;
        wolf.dir = dice.roll() * kTau;
        wolf.t = dice.roll() * 3;
        wolf.side = k % 2 ? 1 : -1;
        wolves.push_back(wolf);
    }
    for (Beast& wolf : wolves) {
        lie_to(wolf);
        wolf.x = wolf.post.x, wolf.y = wolf.post.y;
    }
}

void Rules::push(Beast& beast, double dt, How how, double r) {
    beast.hurt = std::max(0.0, beast.hurt - dt), beast.held = std::max(0.0, beast.held - dt), beast.cool = std::max(0.0, beast.cool - dt);
    if (std::fabs(beast.push_x) + std::fabs(beast.push_y) < 4) return;
    go(beast, beast.push_x * dt, beast.push_y * dt, r, how);
    const double decay = beast.swept ? 15 : 7;
    beast.push_x -= beast.push_x * std::min(1.0, dt * decay), beast.push_y -= beast.push_y * std::min(1.0, dt * decay);
}

bool Rules::bite(Beast& beast) {
    if (!hurt_hero(1, beast.x, beast.y, kBite)) return false;
    hero.hit_stop = std::max(hero.hit_stop, kBiteStop);
    beast.hit_stop = std::max(beast.hit_stop, kBiteStop);
    return true;
}

void Rules::strike(Beast& beast, int much, double from_x, double from_y, double hard, bool blade) {
    const double far = length(beast.x - from_x, beast.y - from_y), away = far > 0 ? far : 1;
    const double dx = (beast.x - from_x) / away, dy = (beast.y - from_y) / away;
    if (is_hard(beast)) {
        if (blade) hero.hit_stop = std::max(hero.hit_stop, kDullStop);
        tell(Event::kDull, beast.x, beast.y, dx, dy);
        events.back().blade = blade;
        return;
    }
    if (!blade && beast.state == Beast::kSleep) much++;
    beast.hp -= much;
    const bool last = beast.hp <= 0;
    beast.hurt = 0.25;
    if (blade) hero.hit_stop = std::max(hero.hit_stop, last ? kLastStop : kBladeStop);
    beast.hit_stop = std::max(beast.hit_stop, blade ? (last ? kFallStop : kStruckStop) : kOtherStop);
    beast.swept = blade;
    if (beast.kind == Beast::kOld || last) hard = 0;
    beast.push_x = dx * hard, beast.push_y = dy * hard;
    tell(Event::kHit, beast.x, beast.y, dx, dy);
    events.back().blade = blade;
    events.back().last_hit = last;
    if (beast.kind == Beast::kWolf) answer_hit(beast);
    if (beast.hp > 0) return;
    beast.t = 0;
    if (beast.kind == Beast::kWolf) beast.state = Beast::kBeaten, beast.under = true, tell(Event::kYelp, beast.x, beast.y);
    if (beast.kind == Beast::kMud) beast.state = Beast::kDigs, tell(Event::kDigsIn, beast.x, beast.y);
    if (beast.kind == Beast::kOld) beast.state = Beast::kTired, tell(Event::kTires, beast.x, beast.y);
}

void Rules::hold_in_thorns(Beast& beast) {
    Growth* const thorns = const_cast<Growth*>(growth_at(Growth::kThorn, beast.x, beast.y));
    const uint32_t bit = 1u << beast.number;
    if (!thorns || thorns->held & bit) return;
    thorns->held |= bit;
    beast.held = 1.4;
    strike(beast, 1, beast.x, beast.y, 0);
}

Ear::Heard Ear::listen(const std::vector<Noise>& sounds, const Body& who, bool asleep, double dt) {
    left = std::max(0., left - dt);
    // Once it knows where to look, it can finish walking there even after its ear is free.
    if (!left) drawn = false;
    const Noise* pick = nullptr;
    for (const Noise& one : sounds) {
        if (length(who.x - one.x, who.y - one.y) > one.r * (asleep ? kSleeping : 1)) continue;
        if (one.knock || !pick) pick = &one;
    }
    if (!pick || (drawn && !pick->knock)) return kQuiet;
    at = {pick->x, pick->y};
    drawn = pick->knock;
    follows = drawn || left > 0;
    left = kSpell;
    return drawn ? kKnock : follows ? kFound : kFirst;
}

const Puff* Rules::scent_at(const Body& wolf, double& smell) const {
    smell = 0;
    const Puff* from = nullptr;
    for (const Puff& puff : puffs) {
        if (std::fabs(puff.x - wolf.x) > 44 || length(puff.x - wolf.x, puff.y - wolf.y) > puff.r + 12) continue;
        if (puff.low != is_low(wolf) && (land.bridge_at(puff.x, puff.y) == kPassage || land.bridge_at(wolf.x, wolf.y) == kPassage)) continue;  // The bridge is between them.
        if (stops_scent(puff.x, puff.y, wolf.x, wolf.y)) continue;
        smell += puff.strong;
        if (!from || puff.t < from->t) from = &puff;
    }
    return from;
}

bool Rules::sense(Beast& wolf, double dt) {
    const bool is_asleep = wolf.state == Beast::kSleep;
    const double far = length(hero.x - wolf.x, hero.y - wolf.y);
    double smell = 0;
    const Puff* from = scent_at(wolf, smell);
    bool sure = false;
    if (from) {
        wolf.suspects += std::min(1.6, smell) * dt * (is_asleep ? 0.72 : 0.95);
        wolf.has_aim = true, wolf.aim = {from->from_x, from->from_y}, wolf.why = Beast::kSmelled, sure = true;
    }
    const auto sound = bowl.holds(wolf) && wolf.k == kDigger ? Ear::kQuiet : wolf.ear.listen(heard_by(wolf), wolf, is_asleep || wolf.rising > 0, dt);
    // A first footstep can interrupt a walk, but it takes two to replace a place it already knows.
    const bool listening = sound == Ear::kFirst && wolf.state == Beast::kAlert;
    if (!sure && !listening && sound != Ear::kQuiet) {
        wolf.suspects = std::max(wolf.suspects, 0.7), wolf.has_aim = true, wolf.aim = wolf.ear.at, wolf.why = Beast::kHeard;
    }
    if (dead > 0 || hero.sits) return false;
    const double range = std::max(18.0, lerp(wolf.hunts() ? 138 : 110, 82, night()) * (1 - 0.8 * hero.hidden));
    if (!is_asleep && far < range && (far < 32 || wolf.hunts() || std::fabs(turn(wolf.dir, std::atan2(hero.y - wolf.y, hero.x - wolf.x))) < 1.15) && is_in_view(wolf, hero)) {
        wolf.suspects += dt * (3.4 - 2.4 * far / range);
        wolf.has_aim = true, wolf.aim = {hero.x, hero.y}, wolf.why = Beast::kSeen, sure = true;
    }
    wolf.suspects = std::min(1.2, sure ? wolf.suspects : std::max(0.0, wolf.suspects - dt * 0.13));
    return sure;
}

void Rules::step_wolves(double dt) {
    std::vector<Beast*> hunters;
    int busy = 0;
    for (Beast& wolf : wolves) {
        if (wolf.state == Beast::kChase && !wolf.rising) hunters.push_back(&wolf);
        busy += wolf.state == Beast::kCrouch || wolf.state == Beast::kLeap;
    }
    std::stable_sort(hunters.begin(), hunters.end(), [](const Beast* a, const Beast* b) { return a->near < b->near; });
    for (Beast* const wolf : hunters) wolf->may = busy++ < 2;  // The others wait for their turn.
    for (Beast& wolf : wolves) step_wolf(wolf, dt);
}

// Spread out along the bank, turn to watch and try the other way. Follow a moving trail along the water.
void Rules::pace_bank(Beast& w, double ahead, double dt) {
    const double beat = w.t + 0.31 * w.k;
    const int side = std::fmod(beat, 4.8) < 2.4 ? w.side : -w.side;
    if (std::fmod(beat, 2.4) < 1.6) {
        for (double offset : {0.0, 0.6, 1.1, 1.5, 1.9, 2.4}) {
            const double a = ahead + side * offset;
            const double x = w.x + std::cos(a) * 22, y = w.y + std::sin(a) * 22;
            if (!fits(x, y, 6, kOnFoot)) continue;
            walk_to(w, x, y, 42, dt);
            return;
        }
    }
    w.dir += turn(w.dir, ahead) * std::min(1.0, dt * 7);
}

void Rules::step_wolf(Beast& w, double dt) {
    if (w.hit_stop > 0) return;
    const Hero& h = hero;
    w.t += dt;
    w.near = length(h.x - w.x, h.y - w.y);
    if (w.under) {
        if (w.state == Beast::kBeaten && w.t >= Beast::kFallen && std::fmod(w.t - Beast::kFallen, Beast::kBreath) < dt) tell(Event::kHeapBreath, w.x, w.y);
        if (w.hp > 0 && w.t >= Beast::kFallen) rise(w);  // Dawn came while it was still falling apart.
        return;
    }
    if (w.k == kSnorer && bowl.state == Bowl::kLooking) return;
    if (w.rising > 0) {
        w.rising = std::max(0.0, w.rising - dt);
        w.push_x = w.push_y = 0;
        if (w.state == Beast::kRest && !w.rising) {
            w.state = Beast::kReturn, w.t = 0;
            set_free(w.x, w.y, 6, kOnFoot);  // The lake may have returned overnight.
        }
        if (w.state != Beast::kAlert) return;
    }
    push(w, dt, kOnFoot, 6);
    hold_in_thorns(w);
    if (w.under) return;
    if (!awake && (w.trip == Beast::kRange || w.state == Beast::kDrops) && listen_down(w, dt)) return;
    // Only a blow takes a thirsty hill out of line. It can still follow the one who struck it.
    const bool passing = w.trip == Beast::kOut || w.trip == Beast::kIn;
    const bool sure = w.state != Beast::kReturn && (!passing || w.hunts()) && sense(w, dt);
    const double home = length(w.x - w.post.x, w.y - w.post.y);
    w.look -= dt;
    if (w.look <= 0) {  // Fire scares them more than anything.
        w.look = 0.15;
        Point flame;
        if (nearest_fire(w.x, w.y, w.state == Beast::kFlee ? 92 : 50, flame) && w.state != Beast::kLeap) {
            if (w.state == Beast::kSleep) w.rising = 1.5;
            if (w.state != Beast::kFlee) w.t = 0, tell(Event::kYelp, w.x, w.y);
            w.state = Beast::kFlee, w.from = flame, w.t = std::min(w.t, 0.8);
        }
        if (fire[static_cast<size_t>(land.at(w.x, w.y))] > 0 && w.hurt <= 0) {
            w.hurt = 0.7, w.hp--;
            if (w.hp <= 0) w.state = Beast::kBeaten, w.under = true, w.t = 0;
        }
    }
    switch (w.state) {
    case Beast::kFlee: {
        if (w.rising > 0) return;
        const double a = std::atan2(w.y - w.from.y, w.x - w.from.x);
        walk_to(w, w.x + std::cos(a) * 60, w.y + std::sin(a) * 60, 142, dt);
        if (w.t > 2.4) w.state = Beast::kWary, w.t = 0, w.suspects = 0;
        break;
    }
    case Beast::kWary:  // After a fire they keep away for a while.
        w.dir += turn(w.dir, std::atan2(w.post.y - w.y, w.post.x - w.x)) * std::min(1.0, dt * 5);
        if (w.t > 13 + w.k || (w.near < 60 && w.suspects >= 1)) w.state = Beast::kReturn, w.t = 0;
        break;
    case Beast::kRest:
    case Beast::kGuard:
    case Beast::kSleep:
        if (sure || w.suspects >= 0.6) {
            if (w.state == Beast::kSleep) w.rising = 1.45;
            w.state = Beast::kAlert, w.sign = w.why, w.t = 0;
            return;
        }
        if (!awake) {
            pack_day(w, dt);
        } else if (const Point& at = kDrink[w.k]; clock > 0.4 && clock < 0.6 && near_water(at.x, at.y, 0.05, 40).x != at.x) {
            if (length(at.x - w.x, at.y - w.y) > 8) walk_to(w, at.x, at.y, 74, dt);
            else w.drinks = true;
        } else if (home > 12) {
            w.drinks = false;
            walk_to(w, w.post.x, w.post.y, 58, dt);
        }
        break;
    case Beast::kAlert:
        if (w.sign == Beast::kHeard && sure) w.sign = w.why, w.t = 0;
        if (w.has_aim) {
            // Test the wind with the nose. Keep an eye on a movement. Go and look where a sound came from.
            const double toward = std::atan2(w.aim.y - w.y, w.aim.x - w.x);
            const bool sniff = w.sign == Beast::kSmelled && w.t < kWarning;
            const double head = sniff ? wind.a + kPi + 0.3 * std::sin(w.t * 6) * w.side : toward;
            w.dir += turn(w.dir, head) * std::min(1.0, dt * 6);
            const double pause = w.sign == Beast::kHeard ? 0.6 : kWarning;
            if ((w.sign != Beast::kHeard || w.ear.follows) && !w.rising && w.t > pause && w.suspects > 0.42 && length(w.aim.x - w.x, w.aim.y - w.y) > 14 && home < 170) walk_to(w, w.aim.x, w.aim.y, 44, dt);
        }
        if (sure && w.t >= kWarning && w.suspects >= 1) hunt(w, w.sign);
        else if (!sure && w.t >= kWarning && w.suspects < 0.1) w.state = Beast::kReturn, w.t = 0;
        break;
    case Beast::kReturn:
        if (walk_to(w, w.post.x, w.post.y, 66, dt) < (!awake && w.trip == Beast::kBed ? 1.5 : 10) || w.t > 22) {
            w.state = !awake && w.trip == Beast::kBed ? Beast::kSleep : Beast::kRest;
            w.t = 0, w.suspects = 0, w.has_aim = false, w.ear = {};
        }
        break;
    case Beast::kChase:
    case Beast::kListen:
    case Beast::kBank: {
        const double trail = length(w.aim.x - w.x, w.aim.y - w.y);
        const double ahead = std::atan2(w.aim.y - w.y, w.aim.x - w.x);
        const bool in_sight = sure && w.why == Beast::kSeen;
        const bool across_water = awake && (depth_at(w.aim.x, w.aim.y) > kDeep || (is_isle() && kIsle.inside(w.aim.x, w.aim.y) > -8));
        const bool bank = across_water && depth_at(w.x + std::cos(ahead) * 24, w.y + std::sin(ahead) * 24) > kDeep;
        w.lost = sure ? 0 : w.lost + dt;
        if (too_far(w, home, dt) || dead > 0 || (w.state == Beast::kListen && !sure && w.t > 3.75)) {
            w.state = Beast::kReturn, w.t = 0, w.suspects = 0, w.has_aim = false;
        } else if (w.state == Beast::kListen && !sure) {
            w.dir += turn(w.dir, wind.a + kPi + 0.6 * std::sin(w.t * 4) * w.side) * std::min(1.0, dt * 5);
        } else if (!sure && (w.lost > 3 || trail < 10)) {
            w.state = Beast::kListen, w.t = 0;
        } else if (bank || (w.state == Beast::kBank && across_water)) {
            if (w.state != Beast::kBank) w.state = Beast::kBank, w.t = 0;
            pace_bank(w, ahead, dt);
        } else {
            if (w.state != Beast::kChase) w.state = Beast::kChase, w.t = 0;
            if (in_sight && w.may && w.near < 60 && w.cool <= 0 && w.held <= 0) {
                w.state = Beast::kCrouch, w.t = 0, w.dir = ahead;
                tell(Event::kGrowl, w.x, w.y);
            } else if (!in_sight || w.may || w.near > 104) {
                walk_to(w, w.aim.x, w.aim.y, trail > 56 ? 126 : 34, dt);
            } else {  // They circle only while they can see her.
                const double a = std::atan2(w.y - h.y, w.x - h.x) + 0.55 * w.side;
                walk_to(w, h.x + std::cos(a) * 82, h.y + std::sin(a) * 82, 84, dt);
                w.dir += turn(w.dir, ahead) * std::min(1.0, dt * 8);
            }
        }
        break;
    }
    case Beast::kCrouch:
        if (w.held > 0) {
            w.state = Beast::kChase;
            return;
        }
        if (w.t < 0.25 && sure && w.why == Beast::kSeen) w.dir = std::atan2(h.y - w.y, h.x - w.x);
        if (w.t > 0.42) w.state = Beast::kLeap, w.t = 0, w.bit = false;
        break;
    case Beast::kLeap:
        go(w, std::cos(w.dir) * 238 * dt, std::sin(w.dir) * 238 * dt, 5, kOnFoot);
        if (!w.bit && length(h.x - w.x, h.y - w.y) < 14 && !is_apart(w)) w.bit = bite(w);
        if (w.t > 0.26) w.state = Beast::kPant, w.t = 0;
        break;
    case Beast::kPant:
        if (w.t > 0.7) w.state = Beast::kChase, w.t = 0, w.cool = 0.5 + dice.roll() * 0.8;
        break;
    default:
        break;
    }
}

// The last wind put them to bed. The dawn wind chooses where they go back to.
void Rules::raise_pack() {
    if (bowl.waits()) {
        const auto beaten = [](const Beast& w) { return w.k == kDigger && w.under; };
        if (!std::any_of(wolves.begin(), wolves.end(), beaten)) bowl.laps = 3;
    }
    if (bowl.tonight()) bowl.state = Bowl::kAfter;
    for (Beast& w : wolves) {
        w.hp = kTough;
        if (w.state == Beast::kBeaten && w.t >= Beast::kFallen) rise(w);
    }
}

void Rules::rise(Beast& w) {
    lie_to(w);
    w.state = Beast::kRest, w.under = false, w.rising = 2.6, w.ear = {};
    w.suspects = w.t = w.held = w.hurt = w.follow_until = 0;
    w.push_x = w.push_y = 0;
    w.has_aim = false;
}

void Rules::begin_morning() {
    for (Beast& one : sleepers) {
        if (one.state == Beast::kGone) one.state = Beast::kUnder, one.hp = 2, one.x = one.post.x, one.y = one.post.y, one.has_aim = false;
    }
}

}  // namespace reclaim
