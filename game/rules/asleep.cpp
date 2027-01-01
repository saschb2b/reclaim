// The title and the first two games in the yard. A journey remembers the part and the ground she swept.
#include "game/rules/bench.h"

namespace reclaim {

namespace {
constexpr double kStep = 1. / 60;
using Gran = State::Gran;
using Hat = State::Hat;
}

void Bench::open(State::Part part) {
    // On Continue she starts this part again, but the broom has already been here.
    const bool keep = part != State::kSix || game.opening == State::kSix;
    auto before = std::move(game.land.ground);
    game.events.clear();
    begin(kSix);
    if (keep && before.size() == game.land.cells()) {
        for (size_t i = 0; i < before.size(); i++)
            if (game.land.ground[i] == Ground::kStraw && before[i] == Ground::kPath) game.land.ground[i] = Ground::kPath;
    }
    if (part != State::kSix) begin(kAgain);
    game.opening = part;
    game.hearth_lit = true;
    game.people.emplace_back();
    auto& her = game.people.front();
    her.x = gran.x, her.y = gran.y, her.dir = kPi, her.seat = true;
    game.hat.at = kSeat;
    returning = false;
    flying = 0;
    held = 0;
    if (part == State::kTable) game.hat.wearer = Hat::kTaper;
    pose();
}

void Bench::pose() {
    auto& face = game.gran;
    auto& her = game.people.front();
    auto& hat = game.hat;
    const auto& h = game.hero;
    const auto next = !her.seat ? Gran::kChases : hat.wearer != Hat::kGran ? Gran::kBare :
        peeking && back < 1.5 ? Gran::kPeeks : caught == kJam || scent > 0 ? Gran::kSmells :
        ear.left > 0 ? Gran::kHears : Gran::kAsleep;
    face.since = next == face.pose ? face.since + kStep : 0;
    face.pose = next;
    face.dir = next == Gran::kHears ? std::atan2(ear.at.y - her.y, ear.at.x - her.x) :
        next == Gran::kPeeks ? std::atan2(h.y - her.y, h.x - her.x) : her.dir;
    if (hat.wearer == Hat::kGran) {
        hat.at = {her.x, her.y};
        hat.height = next == Gran::kPeeks ? 30 : 22;
    } else if (hat.wearer == Hat::kTaper) {
        hat.at = {h.x, h.y};
        hat.height = 15;
    }
}

void Bench::play(Input input) {
    game.events.clear();
    if (game.opening == State::kTable) {
        // End of this first play. Leave the two together until the room is ready.
        if (input.act) open();
        return;
    }
    held = input.skip ? held + 1 : 0;
    if (held == 60) {
        open(game.opening == State::kSix ? State::kAgain : State::kTable);
        held = 60;  // release before skipping another part
        return;
    }
    if (chasing()) chase(input);
    else if (game.talk.on()) {
        const int which = game.talk.which;
        game.step(kStep, {});
        if (game.gran.touch >= 0) game.gran.touch += kStep;
        if (!game.talk.on()) {
            if (which == Talk::kGotYou) {
                returning = true;
                back = 2;
                game.gran.touch = -1;
            } else game.opening = State::kTable;
        }
    } else play_six(input);
    pose();
}

void Bench::play_six(Input input) {
    auto& h = game.hero;
    game.near = {};
    if (back > 0) {
        game.step(kStep, {});
        const bool peeks = peeking;
        step(input);
        if (peeks && !peeking && back > 0) game.gran.looks_back = true;
        if (!back) {
            game.gran.looks_back = false;
            if (returning) {
                returning = false;
                begin(kAgain);
                game.opening = State::kAgain;
            } else game.say(0, "I'm asleep.");
        }
        return;
    }
    const bool first = !elapsed && round == kSix;
    if (way.size() == 1 && !input.x && !input.y) {
        if (round == kSix) {
            game.step(kStep, {});
            game.puffs.clear();
        }
        if (first) game.say(0, "I'm asleep.");
        elapsed += kStep;
        return;
    }
    const bool touch = input.act;
    input.act = false;
    step(input);
    if (first) game.say(0, "I'm asleep.");
    if (back) {
        game.say(0, caught == kJam ? "Jam." : "Ha!");
        return;
    }
    if (round == kAgain && game.wind_at(kSeat.x, kSeat.y).x > 12) {
        game.hat.wearer = Hat::kNobody;
        game.say(0, "My hat!");
        return;
    }
    if (line_left == 2 && !line.empty()) game.say(0, line);
    if (round != kSix || !near()) return;
    game.near = {Act::kReach, 0, gran.x, gran.y, kReach, "Touch"};
    if (!touch) return;
    game.near = {};
    game.gran.touch = 0;
    h.moves = false;
    h.dir = std::atan2(gran.y - h.y, gran.x - h.x);
    game.begin_talk(Talk::kGotYou, 0);
}

void Bench::chase(Input input) {
    input.ember = input.roll = input.sweep = input.stone = input.act = false;
    game.step(kStep, input);
    flying += kStep;
    auto& hat = game.hat;
    auto& her = game.people.front();
    const auto& h = game.hero;
    // The gust lifts it first. It skips twice along the path and comes to rest there.
    const double t = std::min(1., flying / 2.6);
    const double along = 1 - (1 - t) * (1 - t);
    hat.at = {kSeat.x + 306 * along, kSeat.y + 46 * along};
    hat.height = t < 0.5 ? 22 * (1 - 2 * t) + 32 * std::sin(kTau * t) :
        26 * (1 - t) * std::abs(std::sin(2 * kTau * t));
    hat.rolled = std::max(0., along - 0.75) * 306;
    if (her.seat && flying >= 0.5) {
        her.seat = false;
        her.x += 16, her.y += 8;
    }
    if (!her.seat && length(hat.at.x - her.x, hat.at.y - her.y) > 27)
        game.walk_to(her, hat.at.x - 22, hat.at.y, 74, kStep);
    if (hat.height > 8 || length(hat.at.x - h.x, hat.at.y - h.y) > 16) return;
    hat.wearer = Hat::kTaper;
    game.begin_talk(Talk::kTooBig, 0);
}

}  // namespace reclaim
