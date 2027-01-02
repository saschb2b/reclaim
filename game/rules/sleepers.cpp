// What lives in the water. Mud sleepers lay in the dry ground for years. They have no eyes, but they feel every ripple. The biggest of them is
// the old one: it cannot be killed, only made tired.
#include "game/rules/rules.h"

namespace reclaim {

namespace {

constexpr Point kMud[] = {{1172, 432}, {1088, 528}, {1018, 628}, {842, 712}, {900, 868}, {1168, 846}, {692, 848}, {560, 902}};
constexpr int kHuge = 22, kFirstNumber = 8, kNumberOfOld = 16;  // Beast::number
constexpr double kLeapLasts = 0.36;

}  // namespace

void Rules::make_sleepers() {
    sleepers.clear();
    int k = 0;
    for (const Point& at : kMud) {
        Beast one;
        one.kind = Beast::kMud, one.k = k, one.number = kFirstNumber + k;
        one.x = at.x, one.y = at.y, one.post = at;
        one.dir = dice.roll() * kTau;
        one.hp = 2, one.state = Beast::kUnder, one.under = true, one.side = k % 2 ? 1 : -1;
        sleepers.push_back(one);
        k++;
    }
}

bool Rules::feel(Beast& beast, double ears) {
    double nearest = 1e9;
    for (const Noise& one : ripples) {
        const double far = length(one.x - beast.x, one.y - beast.y);
        if (far >= one.r * ears || far >= nearest) continue;
        nearest = far;
        beast.has_aim = true, beast.aim = {one.x, one.y}, beast.fresh = 0;
    }
    return nearest < 1e9;
}

void Rules::step_sleepers(double dt) {
    const Hero& h = hero;
    for (Beast& f : sleepers) {
        if (f.hit_stop > 0) continue;
        f.t += dt, f.fresh += dt;
        if (f.state == Beast::kGone || wake < static_cast<double>(land.when[static_cast<size_t>(land.at(f.post.x, f.post.y))]) + 0.1 || (f.state == Beast::kUnder && depth_at(f.post.x, f.post.y) < 0.12)) continue;
        f.under = f.state == Beast::kUnder || f.state == Beast::kRise;
        push(f, dt, kLeaping, 6);
        if (!f.under) hold_in_thorns(f);
        switch (f.state) {
        case Beast::kUnder:
            feel(f, 1);
            if (f.has_aim && f.fresh < 2.6) {
                const double far = walk_to(f, f.aim.x, f.aim.y, 78, dt, kSwimming, 4);
                if ((far < 50 || (far < 74 && f.fresh > 0.5)) && f.cool <= 0 && f.fresh < 1.3) f.state = Beast::kRise, f.t = 0, tell(Event::kRises, f.aim.x, f.aim.y);
            } else if (length(f.post.x - f.x, f.post.y - f.y) > 10) {
                walk_to(f, f.post.x, f.post.y, 26, dt, kSwimming, 4);
            }
            break;
        case Beast::kRise:
            if (f.t > 0.55) {
                const double far = std::min(92.0, length(f.aim.x - f.x, f.aim.y - f.y) + 14);
                f.dir = std::atan2(f.aim.y - f.y, f.aim.x - f.x);
                f.state = Beast::kLeap, f.t = 0, f.speed = far / kLeapLasts, f.bit = false;
                tell(Event::kSplash, f.x, f.y);
            }
            break;
        case Beast::kLeap:
            go(f, std::cos(f.dir) * f.speed * dt, std::sin(f.dir) * f.speed * dt, 4, kLeaping);
            f.z = std::sin(std::min(1.0, f.t / kLeapLasts) * kPi) * 24;
            if (!f.bit && f.t > 0.16 && length(h.x - f.x, h.y - f.y) < 15) f.bit = hurt_hero(1, f.x, f.y);
            if (f.t > kLeapLasts) {
                f.z = 0, f.t = 0, f.cool = 1.1;
                if (depth_at(f.x, f.y) > 0.12) f.state = Beast::kUnder, f.has_aim = false, tell(Event::kSplash, f.x, f.y);
                else f.state = Beast::kStuck, tell(Event::kFlop, f.x, f.y);
            }
            break;
        case Beast::kStuck:
            if (f.t > 1.7) f.state = Beast::kBack, f.t = 0;
            break;
        case Beast::kBack:
            if (depth_at(f.x, f.y) > 0.14 || f.t > 7) {
                f.state = Beast::kUnder, f.has_aim = false;
                if (f.t > 7) f.x = f.post.x, f.y = f.post.y;
            } else {
                const Point water = near_water(f.x, f.y);
                f.dir = std::atan2(water.y - f.y, water.x - f.x);
                if (f.held <= 0) go(f, std::cos(f.dir) * 40 * dt, std::sin(f.dir) * 40 * dt, 3, kLeaping);
                f.stride += 40 * dt;
            }
            break;
        case Beast::kDigs:
            if (f.t > 1.2) {
                f.state = Beast::kGone, f.under = true;
                if (depth_at(f.x, f.y) < 0.05) grow(Growth::kLily, f.x, f.y, 9, 40);
            }
            break;
        default:
            break;
        }
    }
}

void Rules::wake_old() {
    Beast one;
    one.kind = Beast::kOld, one.number = kNumberOfOld;
    one.x = kBed.x, one.y = kBed.y;
    one.hp = kHuge, one.state = Beast::kUnder, one.under = true, one.cool = 3.4;
    old = {one};
    tell(Event::kRumble, kBed.x, kBed.y);
}

void Rules::step_old(double dt) {
    if (old.empty() || old_rests()) return;
    Beast& f = old[0];
    if (f.hit_stop > 0) return;
    const Hero& h = hero;
    f.t += dt, f.fresh += dt;
    f.hurt = std::max(0.0, f.hurt - dt), f.cool = std::max(0.0, f.cool - dt);
    const double wild = 1 - static_cast<double>(f.hp) / kHuge;
    feel(f, 1.9);
    for (const Noise& one : heard) {
        if (length(one.x - f.x, one.y - f.y) < std::min(300.0, one.r * 12)) f.has_aim = true, f.aim = {one.x, one.y}, f.fresh = 0;
    }
    f.under = f.state == Beast::kUnder || f.state == Beast::kBulge;
    switch (f.state) {
    case Beast::kUnder:
        // She can fall while it lies on the shore. Its whole body needs water to swim again.
        set_free(f.x, f.y, 9, kSwimming);
        if (f.has_aim && f.fresh < 4) {
            walk_to(f, f.aim.x, f.aim.y, 66 + 30 * wild, dt, kSwimming, 9);
            if (f.cool <= 0 && f.fresh < 1.6 && length(f.aim.x - f.x, f.aim.y - f.y) < 165) f.state = Beast::kBulge, f.t = 0, f.to = f.aim, tell(Event::kBulges, f.x, f.y);
        } else if (length(kBed.x - f.x, kBed.y - f.y) > 14) {
            walk_to(f, kBed.x, kBed.y, 30, dt, kSwimming, 9);
        }
        break;
    case Beast::kBulge:
        if (f.t < 0.45 && f.fresh < 0.1) f.to = f.aim;
        if (f.t > 0.95 - 0.25 * wild) f.state = Beast::kJump, f.t = 0, f.start = {f.x, f.y}, f.dir = std::atan2(f.to.y - f.y, f.to.x - f.x), tell(Event::kSplash, f.x, f.y);
        break;
    case Beast::kJump: {
        const double part = std::min(1.0, f.t / 0.6), x = lerp(f.start.x, f.to.x, part), y = lerp(f.start.y, f.to.y, part);
        const int cell = land.at(x, y);
        if (cell >= 0 && !land.solid[static_cast<size_t>(cell)]) f.x = x, f.y = y;
        f.z = std::sin(part * kPi) * 74;
        if (part < 1) break;
        f.z = 0, f.t = 0;
        tell(Event::kThud, f.x, f.y);
        rings.push_back({f.x, f.y, 0, 0.5, 74, true});
        if (length(h.x - f.x, h.y - f.y) < 64) hurt_hero(1, f.x, f.y, kGround);
        if (depth_at(f.x, f.y) > 0.4) f.state = Beast::kUnder, f.cool = 1.4, f.has_aim = false;
        else f.state = Beast::kStuck;
        break;
    }
    case Beast::kStuck:
        if (f.t > 2.7 - 0.6 * wild) {
            f.state = length(h.x - f.x, h.y - f.y) < 150 ? Beast::kMouth : Beast::kHome;
            f.t = 0, f.bit = false, f.dir = std::atan2(h.y - f.y, h.x - f.x), f.has_from = false;
        }
        break;
    case Beast::kMouth:
        if (f.t < 0.35) f.dir += turn(f.dir, std::atan2(h.y - f.y, h.x - f.x)) * std::min(1.0, dt * 7);
        if (f.t > 0.6 && f.t < 0.85 && !f.bit) {
            const Beside tongue = beside(h.x, h.y, {f.x, f.y}, {f.x + std::cos(f.dir) * 138, f.y + std::sin(f.dir) * 138});
            if (tongue.far < 11) f.bit = hurt_hero(1, f.x, f.y);
        }
        if (f.t > 1) f.state = Beast::kHome, f.t = 0, f.has_from = false;
        break;
    case Beast::kHome:
    case Beast::kTired: {  // It hops back into the lake.
        const bool is_tired = f.state == Beast::kTired;
        const double waits = is_tired ? 1.6 : 0.25;
        if (f.t < waits) return;
        if (!f.has_from) {
            f.has_from = true, f.from = {f.x, f.y};
            f.to = is_tired ? kBed : near_water(lerp(f.x, kLake.x, 0.3), lerp(f.y, kLake.y, 0.3), 0.9);
            f.dir = std::atan2(f.to.y - f.y, f.to.x - f.x);
        }
        const double part = std::min(1.0, (f.t - waits) / 0.7);
        f.x = lerp(f.from.x, f.to.x, part), f.y = lerp(f.from.y, f.to.y, part), f.z = std::sin(part * kPi) * 60;
        if (part < 1) break;
        f.z = 0, f.t = 0, f.cool = 1.6 - wild, f.has_aim = false;
        tell(Event::kSplash, f.x, f.y);
        if (is_tired) lie_down(f);
        else f.state = Beast::kUnder;
        break;
    }
    default:
        break;
    }
}

// It goes back to sleep, and its back is an island from now on.
void Rules::lie_down(Beast& beast) {
    beast.state = Beast::kRests, beast.under = true;
    beast.x = kBed.x, beast.y = kBed.y;
    land.each(kBed.x, kBed.y, 46, [&](int cell, double x, double y) {
        const double far = length((x - kBed.x) / 44, (y - kBed.y) / 30);
        if (far >= 1) return;
        const size_t i = static_cast<size_t>(cell);
        land.depth[i] = std::min(land.depth[i], far > 0.82 ? 0.3f : 0.0f);
        land.ground[i] = Ground::kGrass;
        land.full[i] = 0.55f;
        land.reed[i] = 0;
    });
    leaves.erase(std::remove_if(leaves.begin(), leaves.end(), [](const Leaf& leaf) { return length(leaf.x - kBed.x, leaf.y - kBed.y) <= 60; }), leaves.end());
    tell(Event::kCalm, kBed.x, kBed.y);
}

}  // namespace reclaim
