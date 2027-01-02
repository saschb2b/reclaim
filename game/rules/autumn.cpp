// The last morning. The prints lead to the house.
#include "game/rules/bench.h"

namespace reclaim {

namespace {
constexpr double kStep = 1. / 60;
}

void Bench::leaves() {
    const bool again = game.opening == State::kAutumn;
    // Keep what she has uncovered. Rebuild the yard with the wood pile and open the door in the lee.
    State saved;
    if (again) saved = std::move(static_cast<State&>(game));
    begin(kGrown);
    Gate::build(game.land);
    if (again) {
        saved.land = std::move(game.land);
        static_cast<State&>(game) = std::move(saved);
        game.at_bench = true;
        prints = game.prints;
    } else {
        game.opening = State::kAutumn;
        game.gate = 0;
        game.autumn = true;
        game.story.at = 9;
        game.hero.x = kSeat.x, game.hero.y = kSeat.y, game.hero.sits = true;
        game.hero.dir = kPi;
        game.prints = prints;
        for (double x = 274; x <= 394; x += 24) game.swept.push_back({x, kSeat.y});
        game.jar = {true, kJar};
        Person harm;
        harm.kind = Person::kTjark;
        harm.x = kGate.x, harm.y = kGate.y, harm.dir = kPi;
        game.people.push_back(harm);
    }
    Indoors::build(game.land);
    Gate::open(game.land, game.gate > 0.5);  // The ground agrees with the gate before her first step.
    game.wind.a = 0, game.wind.lee_is_east = true;
    game.step_indoors(kStep);
    if (Indoors::has(game.hero.x, game.hero.y)) game.indoors.much = 1;
    game.hat.wearer = State::Hat::kTaper;
    game.hat.at = {game.hero.x, game.hero.y};
    game.hat.height = game.hero.sits ? 17 : 22;
    held = 0;
    since = 0;
}

void Bench::autumn(Input input) {
    auto& h = game.hero;
    auto& harm = game.people.front();
    game.near = {};
    auto offer = [&](Point at, const char* word) {
        if (length(h.x - at.x, h.y - at.y) > kReach) return false;
        game.near = {Act::kTake, 0, at.x, at.y, kReach, word};
        if (!input.act) return false;
        game.near = {};
        return true;
    };
    if (h.sits) {
        listen({});
        since += kStep;
        game.hat.lifted = length(input.x, input.y) > 0.3;
        h.dir = game.hat.lifted ? 0 : kPi;
        if ((since > 2 || game.hat.lifted) && offer(kSeat, "Get up")) {
            h.sits = false;
            h.x += 16, h.y += 14;
            h.dir = 0;
            game.hat.lifted = true;
        }
    } else if (game.talk.on()) {
        listen(input);
    } else {
        input.ember = input.roll = input.stone = false;
        input.sweep &= game.broom;
        game.step(kStep, input);
        game.step_indoors(kStep);
        game.is_swept();
        const bool inside = Indoors::has(h.x, h.y);
        const bool swept = std::any_of(game.swept.begin(), game.swept.end(), [](const Swept& heap) { return heap.gone > 0; });
        if (!game.broom) {
            if (offer(kBroom, "Take broom")) game.broom = true;
        } else if (!swept) {
            game.show_hint(kSweep);
        } else if (!h.jar) {
            game.hint = kOnNothing;
            if (inside && offer(kJar, "Take Gran")) {
                h.dir = std::atan2(kJar.y - h.y, kJar.x - h.x);
                h.jar = true, game.jar = {};
            }
        } else if (!game.knife && !game.hearth_lit) {
            if (inside && offer(kCoals, "Blow")) {
                h.dir = std::atan2(kCoals.y - h.y, kCoals.x - h.x);
                game.hearth_lit = true;
                game.tell(Event::kKindle, kCoals.x, kCoals.y);
            }
        } else if (!game.knife) {
            if (inside && offer(kKnife, "Take knife")) {
                game.knife = true;
                game.hearth_lit = false;  // the ember goes with her
            }
        } else if (!game.talked[Talk::kAtGate]) {
            if (length(h.x - harm.x, h.y - harm.y) < kReach) game.begin_talk(Talk::kAtGate, 0);
        } else {
            harm.walks = game.walk_to(harm, kGate.x, kGate.y + 22, 48, kStep) > 2;
            if (!harm.walks) {
                if (!game.gate) game.tell(Event::kGate, kGate.x, kGate.y);
                game.gate = std::min(1., game.gate + kStep / 0.6);
                if (game.gate == 1 && h.x > kGate.x + 14 && std::abs(h.y - kGate.y) < 24) return next_part();
            }
        }
        // The posts leave a wide opening. No way out round the back of the gate.
        h.x = std::min(h.x, game.gate == 1 && std::abs(h.y - kGate.y) < 24 ? 755. : kGate.x - 12);
    }
    Gate::open(game.land, game.gate > 0.5);
    game.hat.at = {h.x, h.y};
    game.hat.height = h.sits ? (game.hat.lifted ? 28 : 17) : 22;
}

void Bench::river() {
    // The lower brook is the way up from the gap until the large heath takes its place.
    game.do_then(Cut::kToHeath, 0);
    game.opening = State::kRiver;
    auto& h = game.hero;
    h.x = kGap.x, h.y = kGap.y, h.dir = -kPi / 2;
    h.safe = game.rest = kGap;
    game.seen.clear();
    game.remember();
    game.wind.a = std::atan2(h.y - kSpring.y, h.x - kSpring.x);
    game.wind.to = 0, game.wind.next = 1.5;
}
}  // namespace reclaim
