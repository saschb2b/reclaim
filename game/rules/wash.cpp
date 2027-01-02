#include "game/rules/wash.h"

#include "game/rules/rules.h"

namespace reclaim {

namespace {

// If Taper stands right at the tub, bend over it from the side. If she stands in the way, step around her.
Point approach(const Body& one, const Body& hero, Point object, double reach) {
    Point at{object.x, object.y - reach};
    if (length(at.x - hero.x, at.y - hero.y) < 14) at = {object.x + (hero.x > object.x ? -reach : reach), object.y};
    const double dx = at.x - one.x, dy = at.y - one.y, far = length(dx, dy);
    if (far < 1) return at;
    const double x = hero.x - one.x, y = hero.y - one.y;
    const double ahead = (dx * x + dy * y) / far, across = (dx * y - dy * x) / far;
    if (ahead <= 0 || ahead >= far || std::abs(across) >= 14) return at;
    const double side = across < 0 ? 18 : -18;
    return {hero.x - side * dy / far, hero.y + side * dx / far};
}

}  // namespace

bool Rules::wash(Person& one, double dt) {
    const double morning = (clock < kDawn ? clock + 1 - kDawn : clock - kDawn) * kDay;
    // The first meeting and the first water have their own walks. A rest until morning wakes Taper at 48 seconds.
    constexpr double kStart = 26, kLift = 51, kLeave = 66;
    if (awake || waits_for_okka || opening != kJourney || morning < kStart || morning >= kLeave) {
        if (one.work != Person::kIdle) {
            one.work = Person::kIdle, one.worked = 0;
            one.walks = one.seat = true;
        }
        return false;
    }
    if (one.work == Person::kIdle) {
        // A save keeps where she stands and whether she left the fire. The gestures themselves are brief.
        if (morning >= kLift && (one.seat || one.inside)) return false;
        one.work = morning < kLift ? Person::kToTub : Person::kCarries;
        one.worked = one.long_way = one.wait = 0;
        one.inside = one.seat = false;
    }
    if (one.work == Person::kBackToFire) {
        const Point& seat = one.is_east ? one.west : one.east;
        if (length(one.x - seat.x, one.y - seat.y) < 4) one.work = Person::kIdle;
        else one.walks = true;  // A question on the way back interrupted her walk.
        return false;
    }
    const bool full = one.work == Person::kCarries || one.work == Person::kWaters;
    const Point object = full ? Wash::kBeans : Wash::kTub;
    const Point at = approach(one, hero, object, full ? 10 : 13);
    one.walks = walk_to(one, at.x, at.y, full ? 36 : 48, dt, kOnFoot, 5) >= 1;
    if (one.walks || length(object.x - one.x, object.y - one.y) > (full ? 11 : 14)) return true;
    one.dir = std::atan2(object.y - one.y, object.x - one.x);
    one.worked += dt;
    if (!full) {
        one.work = Person::kWashes;
        if (morning >= kLift && one.worked >= 2) one.work = Person::kCarries, one.worked = 0;
        return true;
    }
    one.work = Person::kWaters;
    if (one.worked < Wash::kPour) return true;
    one.work = Person::kBackToFire, one.worked = 0;
    one.seat = one.walks = true;  // find her place out of the smoke again
    return false;
}

}  // namespace reclaim
