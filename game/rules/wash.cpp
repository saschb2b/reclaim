#include "game/rules/wash.h"

#include "game/rules/rules.h"

namespace reclaim {

bool Rules::wash(Person& one, double dt) {
    const double morning = since_dawn();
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
    const Point at = approach(one, object, full ? 10 : 13);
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
