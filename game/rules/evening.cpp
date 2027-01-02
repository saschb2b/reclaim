// The last evening. Taper can stay on her feet, but Gran needs her arm to get home.
#include "game/rules/bench.h"

namespace reclaim {

namespace {
constexpr double kStep = 1. / 60;
constexpr Point kDoor = Indoors::door(1);
constexpr double kRadius = 20, kArm = 18;  // clear the hearth even on the inside of the bend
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
            her.y = kSeat.y - 9, her.dir = 3 * kPi / 4;
            h.x = kSeat.x, h.y = kSeat.y + 9, h.dir = -3 * kPi / 4;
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
        her.y = kHouse.hearth.y - 2 + kRadius, h.y = her.y + kArm;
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

// One arm between them. The stick gives the pace and letting go stops both.
// At the corner Gran turns first and Taper takes the outside of the bend.
void Bench::together(Input input) {
    auto& h = game.hero;
    auto& her = game.people.front();
    constexpr double bend = kHouse.hearth.x - (kSeat.x + 18);
    const double forward = game.together > bend + kRadius * kPi / 2 ? std::abs(input.x) : input.x;
    const double pace = clamp(std::max(forward, -input.y), 0, 1) * kSlow;
    her.walks = h.moves = pace > 0;
    if (!h.moves) return;
    const double before = game.together;
    game.together += pace * kStep;
    const Point from{h.x, h.y};
    const auto place = [&](Body& body, double radius) {
        const double a = clamp((game.together - bend) / kRadius, 0, kPi);
        body.x = kSeat.x + 18 + std::min(bend, game.together) + radius * std::sin(a);
        body.y = kHouse.hearth.y - 2 + radius * std::cos(a);
        body.dir = -a;
    };
    place(her, kRadius);
    place(h, kRadius + kArm);
    h.walked += length(h.x - from.x, h.y - from.y);
    her.stride = game.together;
    // Her stick lands between the two steps. The beat waits when they stop.
    const double was = game.gran.phase;
    game.gran.phase = std::fmod(game.together / Hero::kCycle, 1.);
    if (!before || game.gran.phase < was) game.tell(Event::kFoot, h.x, h.y);
    if (was < 0.25 && game.gran.phase >= 0.25) game.tell(Event::kStick, her.x, her.y);
    if (was < 0.5 && game.gran.phase >= 0.5) game.tell(Event::kGranStep, her.x, her.y);
    if (game.together < bend + kRadius * kPi) return;
    her.walks = h.moves = false;
    her.dir = -kPi / 2, h.dir = kPi / 2;
    game.wind.phase = Wind::kLull, game.wind.t = 0, game.wind.to = 0;
    game.begin_talk(Talk::kHens, 0);
    enter(kGateAlone);
}

}  // namespace reclaim
