// Her house, where the tale begins: she shows how to sweep, which door to take and how to light the fire. Everything else follows from that.
#include "game/rules/rules.h"

namespace reclaim {

namespace {
constexpr Point kDoors[] = {{kHouse.x - kHouse.wide / 2 - 10, kHouse.y + 16}, {kHouse.x + kHouse.wide / 2 + 10, kHouse.y + 16}};  // west, east
}

void Rules::start_home() {
    new_game(true);
    hero.x = 372, hero.y = 292, hero.dir = kPi, hero.young = true;
    remember();
    wind.a = kPi, wind.lee_is_east = false, wind.next = 1e9;
    Person her;
    her.x = 262, her.y = 262;
    people = {her};
    for (const Point& at : kLeaves) swept.push_back({at.x, at.y});
    cut.kind = Cut::kFade, cut.t = 0.6, cut.hold = 2.2, cut.text = "Her house. A long time ago.";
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
    enum Told : uint32_t { kPath = 1, kUnder = 2, kLull = 4, kTurns = 8, kEar = 16, kBelow = 32 };
    constexpr int kHer = 0;
    story.t += dt;
    const auto next = [&] { story.at++, story.t = 0; };
    const auto once = [&](Told what, double after) {
        if (story.told & what || story.t <= after) return false;
        story.told |= what;
        return true;
    };
    switch (story.at) {
    case 0:
        if (once(kPath, 3.2)) say(kHer, "The path first. Every day."), show_hint(kSweep);
        if (is_swept()) next();
        break;
    case 1:
        if (once(kUnder, 0.7)) say(kHer, "And underneath? Dry?");
        if (story.t > 3.6) say(kHer, "Dry. Then all is well."), next();
        break;
    case 2:
        if (once(kLull, 2.6)) wind.phase = Wind::kLull, wind.t = 0, wind.to = 0, tell(Event::kLull, 0, 0);
        if (once(kTurns, 5)) say(kHer, "It turns. Come in. By the other door.");
        if (story.t > 6 && walk_to(people[kHer], kDoors[1].x, kDoors[1].y, 27, dt) < 9) people[kHer].inside = true;
        break;
    case 4:
        if (once(kEar, 0.4)) say(kHer, "Put your ear on the step. What do you hear?");
        break;
    case 5:
        if (once(kBelow, 0.2)) remark("Far below, something breathes.");
        if (story.t > 3.4) say(kHer, "Slow? Then it sleeps. Now the fire."), show_hint(kEmber), next();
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
    case 7:
        // She follows the smoke with her eyes.
        people[kHer].dir = wind.a;
        if (story.t > 3.2) next(), fade("She died in the autumn.", Cut::kAutumn);
        break;
    default:
        break;
    }
    if (story.at >= 9) {
        if (is_swept()) remark("Dry.", true);
        if (hero.jar && hero.x > 738) fade("Her first stone lies on the heath, where the wind lives.", Cut::kToHeath);
        else if (hero.x > 738) hero.x = 736, remark("Not without her.");
    } else if (hero.x > 700) {
        hero.x = 700;
    }
}

void Rules::enter(int side) {
    if (story.at != 2 || !(story.told & 8)) return remark(autumn ? "It is quiet in there." : "Later.");
    if ((side == 1) != wind.lee_is_east) return say(-1, "Shut. The wind stands on it.");
    story.at = 3;
    fade("", Cut::kInside);
}

}  // namespace reclaim
