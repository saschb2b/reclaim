// The people of the heath, their dog and their sheep. Everybody lives on the side that the wind does not reach.
#include "game/rules/rules.h"

namespace reclaim {

namespace {

constexpr int kStages = 4, kMostLines = 3;  // before the water, with it, once the old one rests, and before the water once they have spoken about Gran (talks.cpp)
constexpr const char* kLines[][kStages][kMostLines] = {
    {},  // her
    {
        {"The beans aren't for the dog.", "Sit down. You make a draught."},
        {"There's water for the beans now. I hope it lasts."},
        {"Still here? Then fetch wood."},
    },
    {
        {"Why are they allowed up?", "Why do they run to a stone?", "Did you know they're warm?"},
        {"How does it see without eyes?", "How long can you stand still?", "Are you allowed on the leaves?"},
        {"Did the island just move?"},
    },
    {
        {"Mind the sparks. The barn...", "If you feed him once, he..."},
        {"They drink right beside my...", "A fence would be..."},
        {"Somebody keeps giving him..."},
        {"If you feed him once, he...", "Not so near the fire, or..."},
    },
    {
        {"Want to buy a mill?", "That tree cost me an axe."},
        {"Not for sale any more.", "A bitten wheel. Who pays that?"},
        {"I'd pay you to stop it at night."},
    },
};

}  // namespace

// A half circle with their backs to the wind, 24 pixels or more from one to the next. When they change sides, Okka goes round the south of the fire. The others
// go round the north one after the other, so nobody has to pass anybody. In the west they sit farther north, as the smoke of the near house crosses the south.
Point Rules::seat_of(Person::Kind who) const {
    constexpr Point kEast[] = {{34, 19}, {0, -43}, {39, -7}, {25, -30}}, kWest[] = {{-41, 2}, {-40, -24.5}, {0, -43}, {-26, -46}};  // Okka, Fenna, Tjark and Jelle
    const Point& from = (sits_east() ? kEast : kWest)[who - Person::kOkka];
    return {kFire.x + from.x, kFire.y + from.y};
}

double Rules::to_wood(const Point& at) {
    const Point from{at.x - kFire.x, at.y - kFire.y};
    double least = 1e9;
    for (const auto& log : kLogs) {
        const double x = log.to.x - log.from.x, y = log.to.y - log.from.y, along = clamp(((from.x - log.from.x) * x + (from.y - log.from.y) * y) / (x * x + y * y), 0.0, 1.0);
        least = std::min(least, length(from.x - log.from.x - along * x, from.y - log.from.y - along * y));
    }
    for (const Point& stump : kStumps) least = std::min(least, length(from.x - stump.x, from.y - stump.y));
    return least;
}

// Taper often rests just south of the fire. Then Okka goes round her and the dog. The others step aside for whoever is in the way, away from the fire.
Point Rules::way_round(const Person& one, const Point& seat) const {
    const double side = sits_east() ? 1 : -1, past = side * (one.x - kFire.x), far = length(seat.x - one.x, seat.y - one.y);
    if (far < 1 || std::abs(past) > 60 || std::abs(one.y - kFire.y) > 76) return seat;
    if (one.kind != Person::kOkka) {
        const double x = (seat.x - one.x) / far, y = (seat.y - one.y) / far;
        const auto is_in_the_way = [&](const Body& other) {
            const double to_x = other.x - one.x, to_y = other.y - one.y, ahead = to_x * x + to_y * y;
            return length(other.x - seat.x, other.y - seat.y) >= 14 && ahead > 0 && ahead < std::min(far, 30.0) && std::abs(to_x * y - to_y * x) < 14;
        };
        if (!is_in_the_way(hero) && std::none_of(people.begin(), people.end(), [&](const Person& other) { return other.seat && is_in_the_way(other); })) return seat;
        const double out = (one.x - kFire.x) * y - (one.y - kFire.y) * x > 0 ? 30 : -30;
        return {one.x + out * y, one.y - out * x};
    }
    const bool is_shut = one.y > kFire.y + 50 || (std::abs(hero.x - kFire.x) < 48 && side * (hero.x - one.x) > 4 && hero.y > kFire.y && hero.y < kFire.y + 35);
    if (!is_shut) return past < -4 ? Point{kFire.x, kFire.y + 21} : seat;
    if (past >= 11) return seat;
    return {kFire.x + side * (one.y < kFire.y + 58 ? -32 : 12), kFire.y + 60};
}

void Rules::step_people(double dt) {
    const bool reading = lesson(dt);
    int number = 0;
    const bool watch = awake && (passed || std::any_of(wolves.begin(), wolves.end(), [](const Beast& w) {
        return w.trip == Beast::kToLake || w.trip == Beast::kOut;
    }));
    for (Person& one : people) {
        if (reading && number < 2) { number++; continue; }
        const bool talking = talk.on() && number == talk.who;
        if (one.paused && one.work == Person::kIdle) one.walks = true;
        one.paused = (one.walks || one.work != Person::kIdle) && (talking || (saying.there() && saying.who == number));
        if (one.paused) one.walks = false;
        if (talking || one.paused) { number++; continue; }  // The wind can wait.
        if (one.kind == Person::kOkka && wash(one, dt)) { number++; continue; }
        if ((one.kind == Person::kJelle || one.kind == Person::kTjark) && at_work(one, dt)) { number++; continue; }
        if ((watch || (!awake && (clock >= kToTheFire || is_first_afternoon()))) && clock < kDawn) {
            constexpr Point by_the_road[] = {{339, 815}, {325, 792}, {334, 838}, {300, 779}};
            constexpr Point bank[] = {{388, 818}, {426, 793}, {396, 838}, {388, 779}};
            const bool bed = !watch && passed == 6 && quiet >= 2.5;
            const bool follow = watch && passed == 6 && quiet >= (one.kind == Person::kFenna ? 0.6 : 1.4);
            const Point seat = bed ? (one.kind == Person::kTjark ? one.east : one.west) : follow ? bank[one.kind - Person::kOkka] : watch ? by_the_road[one.kind - Person::kOkka] : seat_of(one.kind);
            const bool at_fire = !bed && !watch;
            const Point at = at_fire ? way_round(one, seat) : seat;
            // Taper or somebody else may be in the place or in the way. Then they sit down where they have got to.
            const bool is_taken = at_fire && length(hero.x - seat.x, hero.y - seat.y) < 14 && length(hero.x - one.x, hero.y - one.y) < 16;
            one.wait = 0;
            const bool sets_out = clock >= kGoRound && clock - dt / kDay < kGoRound;
            if (!at_fire || sets_out || length(one.x - seat.x, one.y - seat.y) > 45) one.long_way = 0;
            const double far = one.inside || is_taken || one.long_way > 2 ? 0 : walk_to(one, at.x, at.y, 48, dt, kOnFoot, 5);
            one.walks = far >= (at_fire ? 1 : 4);
            if (one.walks && at_fire) one.long_way += dt;
            one.seat = !bed && !follow && !one.walks;
            if (!one.walks && watch) one.dir += turn(one.dir, passed ? -0.25 : kPi) * std::min(1.0, dt * 5);
            else if (one.seat) one.dir = std::atan2(kFire.y - one.y, kFire.x - one.x);
            one.inside = bed && !one.walks;
            number++;
            continue;
        }
        // The first water of their lives comes down to the mill, and nobody stays where they were.
        constexpr double kFirstGoes = 9 / kDay, kNextGoes = 3.5 / kDay, kStay = 0.3;
        if (awake && wake < kStay) {
            constexpr Point kBank[] = {{424, 926}, {448, 900}, {404, 948}, {440, 944}};
            const Point& at = kBank[one.kind - Person::kOkka];
            one.wait = 0;
            if (wake < kFirstGoes + kNextGoes * number++) continue;
            one.inside = one.seat = false, one.long_way += dt;
            one.walks = one.long_way < 24 && walk_to(one, at.x, at.y, 56, dt, kOnFoot, 5) >= 4;
            if (!one.walks) one.dir = std::atan2(kWheel.y - one.y, kWheel.x - one.x), one.long_way = 24;
            continue;
        }
        if (one.long_way >= 24) one.long_way = 0, one.walks = true, one.seat = one.kind == Person::kOkka;
        if (one.inside || (one.seat && one.kind != Person::kOkka)) {
            one.inside = false, one.walks = true, one.seat = one.kind == Person::kOkka;
        }
        // Finish a walk begun by day. A turn at night can wait until morning.
        if (is_night()) one.wait = 0;
        else if (one.is_east != wind.lee_is_east && wind.phase != Wind::kLull) {
            one.wait += dt;
            if (one.wait > 0.6 + number * 0.7) one.is_east = wind.lee_is_east, one.wait = 0, one.walks = true;
        }
        number++;
        if (!one.walks) continue;
        const Point& at = one.is_east != one.seat ? one.east : one.west;  // Who sits at the fire sits on its other side.
        if (walk_to(one, at.x, at.y, 48, dt, kOnFoot, 5) >= 4 && (one.long_way += dt) <= 14) continue;
        one.walks = false, one.long_way = 0, one.dir = one.seat ? std::atan2(kFire.y - one.y, kFire.x - one.x) : kPi / 2;
    }
    if (dog.there) {
        dog.t += dt;
        dog.nose = std::any_of(puffs.begin(), puffs.end(), [&](const Puff& puff) { return length(puff.x - dog.x, puff.y - dog.y) < puff.r + 9; });
        if (dog.state == Dog::kLies) {
            if (dog.nose) {  // It knows this smell, but only when the wind brings it.
                dog.state = Dog::kComes, dog.t = 0;
                tell(Event::kBark, dog.x, dog.y);
                for (size_t i = 0; i < people.size(); i++) {
                    if (people[i].kind == Person::kTjark && !dog.knows && !talk.on()) say(static_cast<int>(i), "You didn't feed him, did...");
                }
                dog.knows++;
            }
        } else if (dog.state == Dog::kComes) {
            if (length(hero.x - dog.x, hero.y - dog.y) > 26) walk_to(dog, hero.x, hero.y, 88, dt, kOnFoot, 4);
            if (dog.t > 16 || length(dog.x - dog.home.x, dog.y - dog.home.y) > 230) dog.state = Dog::kGoes, dog.t = 0;
        } else if (walk_to(dog, dog.home.x, dog.home.y, 52, dt, kOnFoot, 4) < 5 || dog.t > 14) {
            dog.state = Dog::kLies, dog.t = 0;
        }
    }
    for (Sheep& one : sheep) {
        // They flee the flame, but let the wind pick a side. The fire can follow.
        Point flame;
        if (one.bolt <= 0 && nearest_fire(one.x, one.y, 52, flame)) {
            const Point way = wind_at(one.x, one.y);
            const double a = std::atan2(one.y - flame.y + way.y * 0.6, one.x - flame.x + way.x * 0.6);
            one.to = {one.x + 120 * std::cos(a), one.y + 120 * std::sin(a)};
            one.bolt = 1.2;
            one.goes = true;
        }
        if (one.bolt > 0) {
            walk_to(one, one.to.x, one.to.y, 100, dt, kOnFoot, 5);
            one.bolt = std::max(0.0, one.bolt - dt);
            if (!one.bolt) one.goes = false, one.t = 1;
            continue;
        }
        if (move_flock(one, dt)) continue;
        one.t -= dt;
        if (one.t < 0) {
            one.t = 3 + dice.roll() * 6;
            one.goes = dice.roll() >= 0.5;
            if (one.goes) {
                one.to.x = one.home.x + (dice.roll() - 0.5) * 110;
                one.to.y = one.home.y + (dice.roll() - 0.5) * 70;
            }
        }
        if (one.goes && walk_to(one, one.to.x, one.to.y, 17, dt, kOnFoot, 5) < 4) one.goes = false;
    }
}

void Rules::speak_with(Person& person) {
    if (person.kind == Person::kOkka) waits_for_okka = false;
    const int who = static_cast<int>(&person - people.data());
    if (const int next = talk_with(person); next != Talk::kNothing) return begin_talk(next, who);
    const int stage = old_rests() ? 2 : turns_mill() ? 1 : is_told(person) && kLines[person.kind][3][0] ? 3 : 0;
    if (person.stage != stage) person.stage = stage, person.talks = 0;
    const auto& lines = kLines[person.kind][stage];
    int many = 0;
    while (many < kMostLines && lines[many]) many++;
    person.dir = std::atan2(hero.y - person.y, hero.x - person.x);
    if (many) say(who, lines[person.talks++ % many]);
}

}  // namespace reclaim
