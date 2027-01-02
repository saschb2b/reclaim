// The last evening. Taper can stay on her feet, but Gran needs her arm to get home.
#include "game/rules/bench.h"

namespace reclaim {

namespace {
constexpr double kStep = 1. / 60;
constexpr Point kDoor = Indoors::door(1);
constexpr double kSlow = 30;  // Taper's slow walk
}

void Bench::grown(Input input) {
    auto& h = game.hero;
    auto& her = game.people.front();
    if (game.gran.touch >= 0) game.gran.touch += kStep;
    if (game.talk.on()) {
        listen(input);
        return;
    }
    const auto offer = [&](Point at, const char* word) {
        if (length(h.x - at.x, h.y - at.y) > kReach) return false;
        game.near = {Act::kReach, 0, at.x, at.y, kReach, word};
        if (!input.act) return false;
        game.near = {};
        return true;
    };
    switch (stage) {
    case kArrives:
        game.step(kStep, input);
        if (!offer(kSeat, "Touch")) break;
        h.dir = std::atan2(gran.y - h.y, gran.x - h.x);
        h.moves = false;
        game.gran.touch = 0;
        game.begin_talk(Talk::kRain, 0);
        enter(kSits);
        break;
    case kSits:
        listen({});
        if (offer(kSeat, "Sit")) {
            h.sits = true;
            // Each takes half of the 36 pixel seat.
            her.y = kSeat.y - 9, her.dir = kPi;
            h.x = kSeat.x, h.y = kSeat.y + 9, h.dir = kPi - 40 * kPi / 180;
        } else if (length(input.x, input.y) <= 0.3) break;
        game.near = {};
        game.gran.touch = -1;
        game.begin_talk(Talk::kAshes, 0);
        enter(kPromise);
        break;
    case kPromise:
        listen({});
        if (!offer(kSeat, "Help up")) break;
        her.seat = h.sits = false;
        h.x = her.x = kSeat.x + 18;
        her.y = kHouse.hearth.y - 2 + WalkHome::kRadius, h.y = her.y + WalkHome::kArm;
        her.dir = h.dir = 0;
        game.begin_talk(Talk::kSlippery, 0);
        enter(kHelping);
        break;
    case kHelping:
        listen({});
        together(input);
        break;
    case kGateAlone:
        game.step(kStep, input);
        h.x = std::min(h.x, kGate.x);  // stay on the yard side as the leaf swings shut
        if (offer(kGate, "Shut gate")) enter(kCloses);
        break;
    case kCloses:
        listen({});
        if (close_gate()) enter(kReturns);
        break;
    case kReturns:
        game.step(kStep, input);
        if (length(h.x - her.x, h.y - her.y) < kReach) {
            Indoors::build(game.land);
            Indoors::open(game.land, 1, true);
            enter(kInside);
        }
        break;
    case kInside:
        listen({});
        if (her.y > kDoor.y + 1) {
            her.walks = true;
            game.walk_to(her, her.x, kDoor.y, kSlow, kStep);
            break;
        }
        her.walks = game.walk_to(her, kDoor.x - 42, kDoor.y, kSlow, kStep) > 2;
        if (her.x < kDoor.x - 16) {
            const Point from{h.x, h.y};
            const double far = game.walk_to(h, kDoor.x - 22, kDoor.y, kSlow, kStep);
            h.walked += length(h.x - from.x, h.y - from.y);
            h.moves = far > 2;
            game.step_indoors(kStep);
            if (!h.moves && !her.walks && game.indoors.much == 1) next_part();
        }
        break;
    default: break;
    }
}

WalkHome WalkHome::at(double distance) {
    const double a = clamp((distance - kBend) / kRadius, 0, kPi);
    const double x = kHouse.bench.x + 18 + std::min(kBend, distance);
    const auto at_radius = [&](double r) {
        return Point{x + r * std::sin(a), kHouse.hearth.y - 2 + r * std::cos(a)};
    };
    return {at_radius(kRadius), at_radius(kRadius + kArm), at_radius(kRadius - 6), -a};
}

// One arm between them. The stick gives the pace and letting go stops both.
// At the corner Gran turns first and Taper takes the outside of the bend.
void Bench::together(Input input) {
    auto& h = game.hero;
    auto& her = game.people.front();
    const double forward = her.dir < -kPi / 2 ? std::abs(input.x) : input.x;
    const double pace = clamp(std::max(forward, -input.y), 0, 1) * kSlow;
    her.walks = h.moves = pace > 0;
    if (!h.moves) return;
    const double before = game.together;
    game.together = std::min(WalkHome::kLength, before + pace * kStep);
    const auto now = WalkHome::at(game.together);
    h.walked += length(now.taper.x - h.x, now.taper.y - h.y);
    h.x = now.taper.x, h.y = now.taper.y;
    her.x = now.gran.x, her.y = now.gran.y;
    her.dir = h.dir = now.dir;
    her.stride = game.together;
    // Leave room for one whole step after the last knock.
    const double was = game.gran.phase;
    game.gran.phase = std::fmod(game.together / WalkHome::kStride, 1.);
    if (!before || (game.gran.phase < was && game.together < WalkHome::kLength)) game.tell(Event::kFoot, h.x, h.y);
    if (was < 0.25 && game.gran.phase >= 0.25) {
        const double foot = (std::floor(before / WalkHome::kStride) + 0.5) * WalkHome::kStride;
        const Point hole = WalkHome::at(foot).stick;
        game.tell(Event::kStick, hole.x, hole.y);
    }
    if (was < 0.5 && game.gran.phase >= 0.5) game.tell(Event::kGranStep, her.x, her.y);
    if (game.together < WalkHome::kLength) return;
    her.walks = h.moves = false;
    her.dir = -kPi / 2, h.dir = kPi / 2;
    game.wind.phase = Wind::kLull, game.wind.t = 0, game.wind.to = 0;
    game.begin_talk(Talk::kHens, 0);
    enter(kGateAlone);
}

}  // namespace reclaim
