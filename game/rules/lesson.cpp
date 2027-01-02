// Okka shows Fenna one word at a time. Neither reads on alone.
#include "game/rules/rules.h"

namespace reclaim {

bool Rules::lesson(double dt) {
    if (people.size() < 2 || people[0].kind != Person::kOkka || people[1].kind != Person::kFenna) return false;
    Person& okka = people[0];
    Person& fenna = people[1];
    constexpr double kBegin = kDawn - 1 + 110 / kDay, kEnd = kDawn - 1 + 153 / kDay;
    if (opening != kJourney || waits_for_okka || clock < kBegin || clock >= kEnd || (awake && wake < 0.3)) {
        for (Person* one : {&okka, &fenna}) if (one->by_book()) {
            one->work = Person::kIdle, one->worked = one->finger = 0;
            one->seat = one == &okka;
            one->walks = true;
        }
        return false;
    }

    const bool asks = (talk.on() && (talk.who == 0 || talk.who == 1)) || (saying.there() && (saying.who == 0 || saying.who == 1));
    if (asks && !okka.by_book()) return false;
    const auto sit = [&](Person& one, double x, Person::Work work) {
        if (!one.by_book()) {
            one.work = Person::kToBook, one.worked = one.finger = one.long_way = one.wait = 0;
            one.inside = false;
        }
        one.paused = asks;
        if (asks) { one.walks = false; return; }
        one.walks = walk_to(one, x, kBookSeat.y, 48, dt, kOnFoot, 5) >= 1;
        one.seat = !one.walks;
        one.work = one.walks ? Person::kToBook : work;
        if (one.seat) one.dir = kPi / 2 + (work == Person::kTeaches ? -1 : 1) * kPi / 15;
    };
    sit(okka, kBookSeat.x - 4, Person::kTeaches);
    sit(fenna, kBookSeat.x + 4, Person::kReads);
    if (asks || !okka.seat || !fenna.seat) return true;

    // She points, holds the word for the child, then lets her catch up before the next one.
    constexpr double kWords[] = {0.19, 0.52, 0.68, 1};
    for (double end : kWords) {
        if (fenna.finger >= end) continue;
        if (okka.finger < end) okka.finger = std::min(end, okka.finger + 0.48 * dt);
        else if ((fenna.worked += dt) > 0.6) {
            fenna.finger = std::min(end, fenna.finger + 0.23 * dt);
            if (fenna.finger == end) fenna.worked = 0;
        }
        return true;
    }
    if ((okka.worked += dt) >= 1.2) okka.finger = fenna.finger = okka.worked = 0;
    return true;
}

}  // namespace reclaim
