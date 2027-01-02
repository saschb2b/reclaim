// The last summer they played, and the last evening they spent together.
#include "game/rules/bench.h"

namespace reclaim {

namespace {
constexpr double kStep = 1. / 60;
constexpr Point kByWood{366, 252};
}

void Bench::later(Input input) {
    since += kStep;
    game.near = {};
    input.ember = input.roll = input.sweep = false;
    if (game.opening == State::kTwelve) twelve(input);
    else {
        input.stone = false;
        grown(input);
        if (!game.autumn) game.wet = 0.8;
    }
}

bool Bench::close_gate() {
    game.gate = 1 - smooth(0, 0.6, since);
    Gate::open(game.land, game.gate > 0.5);
    if (since >= 0.6 && since - kStep < 0.6) game.tell(Event::kGate, kGate.x, kGate.y);
    return since >= 1.2;
}

void Bench::swapped(Input input) {
    auto& her = game.people.front();
    auto& h = game.hero;
    listen(input);
    if (game.talk.which == Talk::kMyTurn) return;
    elapsed += kStep;
    const bool look = length(input.x, input.y) > 0.3;
    game.hat.lifted = look;
    h.dir = look ? 0 : kPi;
    const double was = creep.phase;
    if (creep.step(her, {kSeat.x + 16, kSeat.y}, std::max(16., 26 - 2 * static_cast<double>(prints.size())), look, kStep)) {
        const bool left = creep.phase < 0.5;
        prints.push_back({elapsed, {her.x, her.y + (left ? 3 : -3)}, left});
        if (!game.talk.on()) {
            for (int which : {Talk::kTree, Talk::kMoved, Talk::kSways}) if (!game.talked[which]) {
                game.begin_talk(which, 0);
                break;
            }
        }
    }
    game.gran.phase = creep.phase;
    game.gran.frozen = creep.frozen;
    if (was > creep.phase || (was < 0.5 && creep.phase >= 0.5)) game.tell(Event::kGranStep, her.x, her.y);
    // Always let her finish a look. After five turns Gran catches up under the brim.
    if (!look && !game.talk.on() && (prints.size() >= 5 || her.x - kSeat.x <= 16.001)) {
        her.x = kSeat.x + 16;
        game.hat.lifted = true;
        h.dir = 0;
        game.begin_talk(Talk::kShoulder, 0);
        enter(kCaught);
    }
}

void Bench::twelve(Input input) {
    auto& h = game.hero;
    auto& boy = game.people[1];
    auto& her = game.people.front();
    if (stage == kCreeps) return swapped(input);
    if (stage == kPlays) return last_round(input);
    input.stone = false;
    // Gran may still be calling when a runner reaches the gate. Wait clear of the leaf.
    if (stage == kRuns && h.x >= kGate.x && input.x > 0) input.x = 0;
    if (stage == kOffer || stage == kRuns) game.step(kStep, input);
    else listen(input);
    switch (stage) {
    case kCaught:
        if (game.talk.on()) break;
        if (prints.empty() && !game.talked[Talk::kNeverLooked]) return game.begin_talk(Talk::kNeverLooked, 0);
        game.gate = 1;
        boy.inside = false;
        enter(kHorse);
        break;
    case kHorse:
        boy.walks = game.walk_to(boy, kSeat.x + 48, kSeat.y + 16, 150, kStep) > 2;
        if (boy.walks || game.talk.on()) break;
        if (!game.talked[Talk::kHorse]) return game.begin_talk(Talk::kHorse, 1);
        if (!game.talked[Talk::kUncle]) return game.begin_talk(Talk::kUncle, 1);
        her.x = kSeat.x, her.seat = true, her.dir = kPi;
        h.x = kSeat.x + 22, h.y += 14, h.sits = false;
        game.hat = {};
        game.puffs.clear();
        enter(kOffer);
        break;
    case kOffer:
        boy.walks = game.walk_to(boy, kByWood.x, kByWood.y - 10, 74, kStep) > 2;
        if (h.x > kByWood.x + kReach) enter(kRuns);
        else if (!boy.walks && length(h.x - boy.x, h.y - boy.y) <= kReach) {
            game.near = {Act::kTake, 1, boy.x, boy.y, kReach, "Take stone"};
            if (input.act) {
                game.near = {};
                game.begin_talk(Talk::kStoneInHand, 1);
                enter(kHandsOver);
            }
        }
        break;
    case kHandsOver:
        if (!game.talk.on()) {
            game.has_stone = true;
            way = {{h.x, h.y}};
            game.puffs.clear();
            enter(kPlays);
        }
        break;
    case kRuns:
        if (!boy.inside) {
            boy.walks = game.walk_to(boy, kGate.x + 14, kGate.y, 150, kStep) > 3;
            if (!boy.walks) boy.inside = true;
        }
        if (since <= kStep) call(yard_lines::kGate);
        if (boy.inside && length(h.x - kGate.x, h.y - kGate.y) < kReach && !game.saying.there()) enter(kCloses);
        break;
    case kCloses:
        if (close_gate()) next_part();
        break;
    default: break;
    }
}

void Bench::last_round(Input input) {
    auto& h = game.hero;
    if (hand != kFree) return touch_her(input);
    if (game.talk.on()) {
        listen(input);
        game.gran.touch += kStep, game.gran.let_go += kStep;
        if (!game.talk.on()) {
            game.gran.touch = game.gran.let_go = -1;
            h.x = kBeside.x, h.y = kBeside.y;
            enter(kRuns);
        }
        return;
    }
    if (back) {
        listen({});
        step({});
        if (!back) game.has_stone = true, woodpile = false;
        return;
    }
    if (input.stone && game.has_stone) {
        h.dir = std::atan2(kWood.y - h.y, kWood.x - h.x);
        game.throw_it(kThrow);
        game.has_stone = false;
    }
    const bool touch = input.act;
    input.stone = input.act = false;
    step(input);
    if (back) {
        game.has_stone = false;
        call(caught == kJam ? yard_lines::kJam : yard_lines::kFeet);
    } else if (h.x > kByWood.x + kReach) {
        game.has_stone = false;
        enter(kRuns);
    } else if (near()) {
        game.near = {Act::kReach, 0, gran.x, gran.y, kReach, "Touch"};
        if (touch) {
            game.has_stone = false;
            reach_shoulder();
        }
    } else if (ear.drawn && line_left == 2) call(yard_lines::kWood);
}

}  // namespace reclaim
