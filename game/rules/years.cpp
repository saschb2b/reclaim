// The same bench, years apart. The room between the summers comes later.
#include "game/rules/bench.h"

namespace reclaim {

namespace {
constexpr double kStep = 1. / 60;
}

void Bench::later(Input input) {
    since += kStep;
    game.near = {};
    input.ember = input.roll = false;
    if (game.opening == State::kTwelve) twelve(input);
    else {
        if (game.opening == State::kGrown) grown(input);
        else swapped(input);
        if (game.at_bench && !game.autumn) game.wet = 0.8;
    }
}

void Bench::twelve(Input input) {
    auto& h = game.hero;
    auto& boy = game.people[1];
    // She is sitting beside him. He puts the stone in her hand and points.
    if (stage == kHandsOver && game.has_stone) {
        game.hint = kThrow;
        game.hint_t = 0;
        if (input.stone) {
            h.dir = std::atan2(kWood.y - h.y, kWood.x - h.x);
            game.throw_it(kThrow);
            game.has_stone = false;
            game.hint = kOnNothing;
        }
    }
    input.stone = input.sweep = false;
    if (stage == kRuns || stage == kWaits) game.step(kStep, input);
    else listen(input);
    const auto heard = ear.listen(game.heard, gran, false, kStep);
    switch (stage) {
    case kArrives:
        if (!game.talked[Talk::kButter] && !game.talk.on()) game.begin_talk(Talk::kButter, 1);
        boy.walks = true;
        if (game.walk_to(boy, h.x + 23, h.y, 74, kStep) < 2) {
            boy.walks = false, boy.seat = true, boy.dir = kPi;
            enter(kSits);
        }
        break;
    case kSits:
        if (game.talk.on()) break;
        if (!game.talked[Talk::kUncle]) game.begin_talk(Talk::kUncle, 1);
        else {
            enter(kHandsOver);
            game.has_stone = true;
        }
        break;
    case kHandsOver:
        if (heard == Ear::kKnock) {
            call(yard_lines::kWood);
            boy.seat = h.sits = false;
            enter(kRuns);
        } else if (game.shots.empty()) game.has_stone = true;
        break;
    case kRuns:
        boy.walks = true;
        if (game.walk_to(boy, kGate.x + 14, kGate.y, 150, kStep) < 3) {
            boy.inside = true;
            call(yard_lines::kGate);
            enter(kWaits);
        }
        break;
    case kWaits:
        if (length(h.x - kGate.x, h.y - kGate.y) < kReach && !game.saying.there()) enter(kCloses);
        break;
    case kCloses:
        game.gate = 1 - smooth(0, 0.6, since);
        Gate::open(game.land, game.gate > 0.5);
        if (since >= 0.6 && since - kStep < 0.6) game.tell(Event::kGate, kGate.x, kGate.y);
        if (since >= 1.2) next_part();
        break;
    default: break;
    }
}

void Bench::grown(Input input) {
    auto& h = game.hero;
    input.stone = input.sweep = false;
    if (stage == kArrives) {
        game.step(kStep, input);
        if (!near()) return;
        game.near = {Act::kReach, 0, gran.x, gran.y, kReach, "Touch"};
        if (!input.act) return;
        game.near = {};
        h.dir = std::atan2(gran.y - h.y, gran.x - h.x);
        h.moves = false;
        game.gran.touch = game.gran.let_go = 0;
        game.cup_broken = true;
        game.tell(Event::kCup, gran.x, gran.y);
        game.begin_talk(Talk::kCup, 0);
        enter(kBreaks);
        return;
    }
    listen(input);
    game.gran.touch += kStep, game.gran.let_go += kStep;
    if (game.talk.on()) return;
    auto& her = game.people.front();
    if (stage == kBreaks) {
        game.hat.wearer = State::Hat::kTaper;
        her.seat = false;
        her.x += 16, her.y += 8;
        enter(kTakesHat);
    }
    if (game.walk_to(her, kSeat.x + 142, kSeat.y, 74, kStep) < 3) next_part();
}

void Bench::swapped(Input input) {
    auto& her = game.people.front();
    auto& h = game.hero;
    listen(input);
    elapsed += kStep;
    if (stage == kWrap) {
        if (game.talk.on()) return;
        her.x = kSeat.x + 16, her.seat = true;
        game.together += kStep;
        if (game.together >= 2) next_part();
        return;
    }
    if (game.talk.which == Talk::kMyTurn) return;
    const bool look = length(input.x, input.y) > 0.3;
    game.hat.lifted = look;
    h.dir = look ? 0 : kPi;
    const double was = creep.phase;
    if (creep.step(her, {kSeat.x + 14, kSeat.y}, std::max(16., 26 - 2 * static_cast<double>(prints.size())), look, kStep)) {
        const bool left = creep.phase < 0.5;
        prints.push_back({elapsed, {her.x, her.y + (left ? 3 : -3)}, left});
        if (!game.talk.on()) {
            for (int which : {Talk::kTree, Talk::kMoved, Talk::kPant}) if (!game.talked[which]) {
                game.begin_talk(which, 0);
                break;
            }
        }
    }
    game.gran.phase = creep.phase;
    game.gran.frozen = creep.frozen;
    if (was > creep.phase || (was < 0.5 && creep.phase >= 0.5)) game.tell(Event::kGranStep, her.x, her.y);
    if (was < 0.25 && creep.phase >= 0.25) game.tell(Event::kStick, her.x, her.y);
    if (her.x - kSeat.x <= 14.001 && !look && !game.talk.on()) {
        game.hat.lifted = true;
        game.begin_talk(Talk::kShoulder, 0);
        enter(kWrap);
    }
}

}  // namespace reclaim
