// Her house, where the tale begins: she shows how to sweep, which door to take and how to light the fire. Everything else follows from that.
#include "game/rules/rules.h"

namespace reclaim {

namespace {
constexpr Point kByFire = Indoors::at(25, -44);  // where she stands in there: beside her chair
constexpr double kByTheFire = 8;                  // seconds that the two of them have there, before the tale goes on
}  // namespace

// The door in the lee is open at any hour and the other one is shut, for the wind stands on it. Nobody is shut out of the doorway in which she stands. Going in and out changes nothing.
void Rules::step_indoors(double dt) {
    const bool is_in = Indoors::has(hero.x, hero.y);
    const bool in_door = is_in && std::fabs(hero.x - kHouse.x) > Indoors::kHalf - Indoors::kThick - 6;
    if (!in_door) for (const int side : {0, 1}) Indoors::open(land, side, (side == 1) == wind.lee_is_east);
    // The roof begins to give way while she is still on the stone and walks towards the open door, and so it is out of her way when she goes below it.
    constexpr double kStone = 16;
    const bool is_east = hero.x > kHouse.x, comes = hero.still == 0 && std::cos(hero.dir) * (is_east ? -1 : 1) > 0.5;
    const bool on_stone = comes && std::fabs(std::fabs(hero.x - kHouse.x) - Indoors::kHalf) < kStone && std::fabs(hero.y - Indoors::door(0).y) < 8 && Indoors::is_open(land, is_east);
    indoors.step(is_in || on_stone, dt);
    constexpr double kSettles = 1.2;
    for (Person& her : people) her.inside = Indoors::has(her.x, her.y);
    if (story.at == 2 && indoors.since > kSettles && people.front().inside) story.at = 3, story.t = 0;
    if (story.at != 3) return;
    if (!is_in) story.t = 0;  // She waits at the fire for whoever goes out again.
    else if (story.t > kByTheFire) fade("", Cut::kEvening);
}

void Rules::start_home(bool yard) {
    new_game(make_home(yard));
    hero.x = 372, hero.y = 292, hero.dir = kPi, hero.young = true;
    remember();
    wind.a = kPi, wind.lee_is_east = false, wind.next = 1e9;
    Person her;
    her.x = 262, her.y = 262;
    people = {her};
    for (const Point& at : kLeaves) swept.push_back({at.x, at.y});
    cut.kind = Cut::kFade, cut.t = 0.6, cut.hold = 1;
}

// Whether no leaf is left on the path
bool Rules::is_swept() {
    int left = 0;
    for (Swept& leaf : swept) {
        if (leaf.gone > 0) {
            leaf.gone += 0.02;
        } else if (hero.sweep > 0 && length(leaf.x - hero.x, leaf.y - hero.y) < 40 && std::fabs(turn(hero.dir, std::atan2(leaf.y - hero.y, leaf.x - hero.x))) < 1.5) {
            leaf.gone = 0.01, leaf.dir = hero.dir;
            tell(Event::kLeaves, leaf.x, leaf.y);
        } else {
            left++;
        }
    }
    return left == 0;
}

void Rules::step_home(double dt) {
    if (cut.on()) return;
    step_indoors(dt);
    enum Told : uint32_t { kPath = 1, kUnder = 2, kLull = 4, kTurns = 8, kEar = 16, kBelow = 32 };
    constexpr int kHer = 0;
    // The twelve seconds run only while she is neither opening nor holding.
    if (story.at != 7 || story.phase != Story::kAround) story.t += dt;
    const auto next = [&] { story.at++, story.t = 0; };
    const auto once = [&](Told what, double after) {
        if (story.told & what || story.t <= after) return false;
        story.told |= what;
        return true;
    };
    const bool goes_in = story.at == 2 && story.t > 6;
    if (story.at < 3 && !goes_in) step_beside(dt);
    else at_hand = 0;
    switch (story.at) {
    case 0:
        if (once(kPath, 3.2)) say(kHer, "Sweep the path first."), show_hint(kSweep);
        if (is_swept()) next();
        break;
    case 1:
        if (once(kUnder, 0.7)) say(kHer, "That'll do.");
        if (story.t > 3.6) next();
        break;
    case 2:
        if (once(kLull, 2.6)) wind.phase = Wind::kLull, wind.t = 0, wind.to = 0, tell(Event::kLull, 0, 0);
        if (once(kTurns, 5)) say(kHer, "Take the other door!");
        if (goes_in) go_in(people[kHer], dt);
        break;
    case 3:
        go_in(people[kHer], dt);
        break;
    case 4:
        if (once(kEar, 0.4)) say(kHer, "Put your ear on the step.");
        break;
    case 5:
        if (once(kBelow, 0.2)) remark("It's breathing.");
        if (story.t > 3.4) say(kHer, "Still asleep? Light the fire."), show_hint(kEmber), next();
        break;
    case 6:
        for (auto shot = shots.begin(); shot != shots.end(); ++shot) {
            if (shot->kind != kEmber || length(shot->x - kHouse.hearth.x, shot->y - kHouse.hearth.y) >= 26) continue;
            shots.erase(shot);  // The ember stays in the fire ring.
            hearth_lit = true;
            tell(Event::kKindle, kHouse.hearth.x, kHouse.hearth.y);
            next();
            break;
        }
        break;
    case 7: step_evening(dt); break;
    default:
        break;
    }
    if (story.at >= 9) {
        if (hero.jar && hero.x > 738) fade("", Cut::kToHeath), cut.hold = 1.4;
        else if (hero.x > 738) hero.x = 736, remark("I forgot Gran.");
    } else if (hero.x > 700) {
        hero.x = 700;
    }
}

// Whoever stops near her gets a hand on the arm. She comes to the nearer side and a little behind, so that the hat hides neither her face nor her arm.
void Rules::step_beside(double dt) {
    constexpr double kNear = 20, kAside = 11.7, kBehind = 2.5;
    auto& her = people.front();
    const double far = length(hero.x - her.x, hero.y - her.y);
    if (her.inside || hero.still < 0.7 || far > kNear) {
        at_hand = 0;
        return;
    }
    if (at_hand) return;
    const int nearer = her.x >= hero.x ? 1 : -1;
    for (const int side : {nearer, -nearer}) {
        const double x = hero.x + side * kAside, y = hero.y - kBehind;
        if (!fits(x, y, 6, kOnFoot)) continue;
        if (walk_to(her, x, y, 27, dt) < 1) at_hand = side, her.dir = kPi / 2;
        return;
    }
}

// The hand is always free. The first second under her wrap gives a restless thumb another chance.
void Rules::step_evening(double dt) {
    auto& her = people.front();
    auto& phase = story.phase;
    if (phase == Story::kComes && story.t < kGetsUp) return;  // She rises at the step.
    // At the step she kneels closer to the wall than she can walk. Take one short step out first.
    if (!her.inside && !fits(her.x, her.y, 6, kOnFoot)) {
        walk_to(her, her.x, kHouse.step.y + 16, 27, dt, kOnFoot, 3);
        return;
    }
    if (phase == Story::kAfter) {
        if (story.t >= 0.65) {
            story.at++, story.t = 0;
            fade("", Cut::kAutumn), cut.hold = 1.4;
        }
        return;
    }
    if (phase == Story::kAround) {
        if (hero.still == 0 || story.held >= 25) {
            phase = story.held >= 1 ? Story::kLeaves : Story::kAgain;
            story.held = 0;
        } else {
            if (wrap < 1) wrap = std::min(1.0, wrap + dt / 1.3);
            else story.held += dt;
            return;
        }
    }
    if (phase == Story::kAgain || phase == Story::kLeaves) {
        wrap = std::max(0.0, wrap - dt);
        if (wrap > 0) return;
        if (phase == Story::kLeaves) {
            phase = Story::kAfter, story.t = 0;
            return;
        }
        phase = Story::kComes;
    }
    if (story.t >= 12) {
        her.dir = wind.a;
        story.at++, story.t = 0;
        fade("", Cut::kAutumn), cut.hold = 1.4;
        return;
    }
    if (hero.still < 0.7) {
        if (hero.still > 0) return;
        // Wait at the fire for a runner. Do not follow her round the yard.
        if (walk_to(her, kHouse.hearth.x - 16, kHouse.hearth.y - 5, 27, dt) < 2) her.dir = wind.a;
        return;
    }
    // Leave room for Taper on her left. At a wall she can turn to either side.
    for (double angle : {-0.09, 0.6, 1.06, 2.15, kPi}) {
        const double x = hero.x - 11 * std::cos(angle), y = hero.y - 11 * std::sin(angle);
        if (!fits(x, y, 6, kOnFoot)) continue;
        if (walk_to(her, x, y, 27, dt) < 1.5) {
            // Taper is 61 degrees to her left under the wrap. Keep this turn while it closes.
            her.dir = std::atan2(hero.y - her.y, hero.x - her.x) + 61 * kPi / 180;
            phase = Story::kAround;
        }
        return;
    }
}

// To the fire, where she looks at whoever comes
void Rules::go_in(Person& her, double dt) {
    if (walk_to(her, kByFire.x, kByFire.y, 27, dt) < 2) her.dir = std::atan2(hero.y - her.y, hero.x - her.x);
}

// At the door on which the wind stands
void Rules::knock() { say(-1, "The wind's holding it."); }

}  // namespace reclaim
