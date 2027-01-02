#include "game/rules/small_one.h"

namespace reclaim {

// The last drop lands before the earth cracks. She smiles only when they see each other.
void LastSip::pose(Hero& hero) const {
    hero.along = at < 0 || !busy() ? 0 : place(at) - middle.x;
    if (!busy() || !hero.sits) hero.care = Hero::kNotNow;
    else if (phase == kPour && ticks <= drops[2]) hero.care = Hero::kPours;
    else if (phase == kWake && ticks >= 60 * SmallOne::kWaking) hero.care = Hero::kIsSeen;
    else hero.care = Hero::kKneels;
}

// Start just after the hills have gone. The walk to the lake comes before this.
void Rules::start_sip() {
    start_heath();
    wolves.clear(), old.clear(), sleepers.clear();
    clock = 0.63;
    signs.run = signs.dodge = 0;
    wind.a = kPi, wind.to = 0, wind.next = (kDawn - clock) * kDay, wind.lee_is_east = false;
    hero.x = LastSip::middle.x - 137, hero.y = LastSip::middle.y, hero.dir = 0;
    sip.phase = LastSip::kWaiting;
    remember();
}

void Rules::step_sip(double dt, const Input& input) {
    using S = LastSip;
    const double x = hero.x - S::middle.x, y = hero.y - S::middle.y;
    const double far = length(std::max(0., std::abs(x) - 10), y);
    if (!sip.busy()) {
        // After getting up, let her walk clear before she can kneel again.
        if (far > 30) sip.phase = S::kWaiting;
        if (sip.phase == S::kLeave || far > 23 || hero.roll > 0) {
            Input walk;
            walk.x = input.x, walk.y = input.y, walk.run = input.run;
            step_hero(dt, walk);
            remember();
            return;
        }
        sip.phase = S::kKneel;
    }

    // One long press skips the approach. Release before another can send her away.
    sip.held = input.skip ? std::min(61, sip.held + 1) : 0;
    if (sip.phase == S::kKneel) {
        ++sip.ticks;
        // Come round the nearer end if the row is between her and the place to kneel.
        Point to = S::knees;
        if (y > -8) {
            to.x += x < 0 ? -21 : 21;
            if (std::abs(x) < 20 && y > 0) to.y = S::middle.y + 12;
        }
        const double dx = to.x - hero.x, dy = to.y - hero.y, d = length(dx, dy);
        if (d > 1 && sip.held != 60 && sip.ticks < 360) {
            Input walk;
            walk.x = 0.65 * dx / d, walk.y = 0.65 * dy / d;
            return step_hero(dt, walk);
        }
        hero.x = S::knees.x, hero.y = S::knees.y, hero.dir = kPi / 2;
        hero.moves = false, hero.run = 0, hero.sits = true;
        if (sip.ticks >= 360 || sip.held == 60) sip.phase = S::kChoose, sip.ticks = 0;
        return;
    }
    if (sip.phase == S::kChoose) {
        if (sip.held == 60) {
            hero.sits = false;
            sip = {}, sip.phase = S::kLeave;
            return;
        }
        if (input.left != input.right) {
            const int next = sip.at < 0 ? (input.left ? 0 : 2) : sip.at + (input.left ? -1 : 1);
            sip.at = static_cast<int8_t>(std::clamp(next, 0, 2));
        }
        if (sip.at < 0) return;
        const double to = S::place(sip.at);
        sip.hand += clamp(to - sip.hand, -30 * dt, 30 * dt);
        if (input.act && sip.hand == to) sip.phase = S::kPour;
        return;
    }
    if (sip.phase == S::kPour) {
        if (++sip.ticks == S::wakes) sip.phase = S::kWake, sip.ticks = 0;
        return;
    }
    // Leave them two seconds to see each other.
    if (++sip.ticks >= 60 * (SmallOne::kWaking + 2)) {
        hero.sits = false;
        sip.phase = S::kSeen;
    }
}

}  // namespace reclaim
