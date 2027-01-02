// Jelle tends the wheel in the dry years. Tjark checks where the sheep sleep even when they are away.
#include "game/rules/rules.h"

namespace reclaim {

namespace {
constexpr Point kAxle{446, 957};  // the visible hub is west of kWheel, where the brook turns it
constexpr Point kPastureEdge{538, 770};
constexpr double kOut = 32, kBack = 163;
}  // namespace

// Work from the side if Taper is in the usual place. Negative reach means coming from the south.
Point Rules::approach(const Body& one, Point object, double reach) const {
    Point at{object.x, object.y - reach};
    reach = std::abs(reach);
    if (length(at.x - hero.x, at.y - hero.y) < 14) at = {object.x + (hero.x > object.x ? -reach : reach), object.y};
    const double dx = at.x - one.x, dy = at.y - one.y, far = length(dx, dy);
    if (far < 1) return at;
    const double x = hero.x - one.x, y = hero.y - one.y;
    const double ahead = (dx * x + dy * y) / far, across = (dx * y - dy * x) / far;
    if (ahead <= 0 || ahead >= far || std::abs(across) >= 14) return at;
    const double side = across < 0 ? 18 : -18;
    return {hero.x - side * dy / far, hero.y + side * dx / far};
}

bool Rules::at_work(Person& one, double dt) {
    const bool mill = one.kind == Person::kJelle;
    const double now = since_dawn();
    const bool afternoon = !mill && !sheep.empty() && now >= 153 && now < 193;
    const bool morning = mill ? now >= 16 && now < 53 : now >= 21 && now < 59;
    if (opening != kJourney || waits_for_okka || is_first_afternoon() || (awake && wake < 0.3) || (!morning && !afternoon)) {
        if (one.work != Person::kIdle) {
            one.work = Person::kIdle, one.worked = 0;
            one.walks = true;
        }
        return false;
    }
    const bool out = !sheep.empty() && now >= kOut && now < kBack;
    const Point place = mill ? kAxle : out ? kPastureEdge : kFold;
    if (one.work == Person::kIdle) {
        one.inside = one.seat = false;
        one.worked = one.long_way = one.wait = 0;
    }
    const Point at = approach(one, place, mill ? -14 : 16);
    const bool leads = !mill && !sheep.empty() && (afternoon ? now >= kBack : now >= kOut);
    one.walks = walk_to(one, at.x, at.y, leads ? 20 : 48, dt, kOnFoot, 5) >= 1;
    if (one.walks) {
        one.work = Person::kToWork;
        return true;
    }
    one.worked += dt;
    one.work = mill ? (turns_mill() ? Person::kWatchesWheel : Person::kGreases) : Person::kChecksFold;
    one.dir = std::atan2(place.y - one.y, place.x - one.x);
    return true;
}

// The pasture stays in home, also in old saves. A flame can always scatter them.
bool Rules::move_flock(Sheep& one, double dt) {
    const double now = since_dawn();
    if (wake < 0.3) return false;
    // Leave a body length of grass between the three and the last one, towards the bridge.
    constexpr struct { double x, y, facing; } kBeds[] = {{1, 4, 0.62}, {32, -2, -1.05}, {17, 26, 2.92}, {69, 18, -2.54}};
    const auto& spot = kBeds[static_cast<unsigned>(one.look) % std::size(kBeds)];
    const Point bed{kFold.x + spot.x, kFold.y + spot.y};
    if (now >= kOut && now < kBack) {
        if (one.to.x == bed.x && one.to.y == bed.y) one.to = one.home, one.goes = true, one.t = 24;
        return false;
    }
    one.to = bed;
    one.goes = walk_to(one, bed.x, bed.y, 17, dt, kOnFoot, 5) >= 3;
    if (!one.goes) one.dir = spot.facing;
    return true;
}

}  // namespace reclaim
