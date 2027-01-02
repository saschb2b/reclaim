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
    if (game.people.size() == 1) {
        // An older journey had only Harm here. Keep the things already in her hands.
        if (again) {
            if (game.hearth_lit || game.knife) game.story.told |= State::Story::kEmberTaken;
            if (game.talk.at_gate()) game.talk = {}, game.saying = {};
            game.talked[Talk::kHalfBarrel] = 0;  // This used to count Harm's two lines.
            if (game.gate > 0) {
                game.story.told |= State::Story::kBottle;
                for (auto which : {Talk::kHalfBarrel, Talk::kHarmsBottle}) game.talked[which] = static_cast<int8_t>(Talk::steps_of(which));
            }
        }
        Person imke;
        imke.kind = Person::kFenna;  // A stand-in on the cart.
        imke.x = Gate::kCart.x, imke.y = Gate::kCart.y, imke.dir = kPi, imke.seat = true;
        game.people.push_back(imke);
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
    } else {
        const bool talking = game.talk.on();
        const bool pull = input.hold && !input.x && !input.y;
        if (!pull) game.hold = 0, game.drew_water = false;
        input.ember = input.roll = input.stone = false;
        input.sweep &= game.broom && !h.jar;
        game.step(kStep, input);
        game.step_indoors(kStep);
        game.is_swept();
        if (talking) input.act = false;
        const auto distance = [&](Point at) { return length(h.x - at.x, h.y - at.y); };
        const bool by_well = distance(Gate::kWell) <= kReach;
        if (Indoors::has(h.x, h.y)) {
            game.hint = kOnNothing;
            // Where two are in reach the nearer one gets the sign and the press.
            if (!h.jar && (game.has_ember() || distance(kJar) <= distance(kCoals)) && distance(kJar) <= kReach) {
                if (offer(kJar, "Take Gran")) {
                    h.dir = std::atan2(kJar.y - h.y, kJar.x - h.x);
                    h.jar = true, game.jar = {};
                }
            } else if (!game.has_ember() && distance(kCoals) <= kReach) {
                if (offer(kCoals, "Blow")) {
                    h.dir = std::atan2(kCoals.y - h.y, kCoals.x - h.x);
                    game.story.told |= State::Story::kEmberTaken;
                    game.hearth_lit = true;
                    game.tell(Event::kKindle, kCoals.x, kCoals.y);
                }
            } else if (!game.knife && offer(kKnife, "Take knife")) game.knife = true;
        } else if (by_well) {
            game.near = {Act::kTake, 0, Gate::kWell.x, Gate::kWell.y, kReach, "Pull up", Gate::kLift};
            if (pull && game.hold < Gate::kLift) {
                h.dir = std::atan2(Gate::kWell.y - h.y, Gate::kWell.x - h.x);
                game.hold += kStep;
                if (game.hold + 1e-9 >= Gate::kLift) {
                    game.hold = Gate::kLift;
                    game.drew_water = !game.hens_watered();
                    game.story.told |= State::Story::kWatered;
                }
            }
        } else if (!game.broom && !h.jar && offer(kBroom, "Take broom")) {
            game.broom = true;
            game.show_hint(kSweep);
        }
        if (!Indoors::has(h.x, h.y)) game.hearth_lit = false;
        if (h.jar) at_cart();
        // The posts leave a wide opening. No way out round the back of the gate.
        const bool through = game.gate == 1 && std::abs(h.y - kGate.y) < 24;
        if (through && h.x > kGate.x + 14) return next_part();
        if (!through) h.x = std::min(h.x, kGate.x - 12);
    }
    Gate::open(game.land, game.gate > 0.5);
    game.hat.at = {h.x, h.y};
    game.hat.height = h.sits ? (game.hat.lifted ? 28 : 17) : 22;
}

void Bench::at_cart() {
    auto& h = game.hero;
    auto& harm = game.people.front();
    auto& imke = game.people[1];
    const auto finished = [&](int which) { return game.talked[which] == Talk::steps_of(which); };
    const bool near = length(h.x - kGate.x, h.y - kGate.y) <= kReach;
    if (finished(Talk::kHalfBarrel)) {
        imke.seat = false;
        imke.walks = game.walk_to(imke, Gate::kCart.x + 12, Gate::kCart.y - 12, 24, kStep) > 2;
    }
    if (!finished(Talk::kHarmsBottle)) {
        if (near && !game.talk.on() && !game.saying.there()) {
            if (finished(Talk::kHalfBarrel)) game.begin_talk(Talk::kHarmsBottle, 0);
            else game.begin_talk(Talk::kHalfBarrel, 1);
        }
        if (near && !h.moves) h.dir = 0;
        const bool tying = game.talk.on() && game.talk.now()->kind == Talk::Step::kTiesBottle;
        const Point to = tying ? Point{h.x + 12, h.y} : kGate;
        harm.walks = game.walk_to(harm, to.x, to.y, 52, kStep) > 2;
        if (!harm.walks) harm.dir = kPi;
        return;
    }
    if (!game.knife || !game.has_ember() || game.saying.there()) return;
    harm.walks = game.walk_to(harm, kGate.x, kGate.y + 22, 48, kStep) > 2;
    if (harm.walks) return;
    if (!game.gate) game.tell(Event::kGate, kGate.x, kGate.y);
    game.gate = std::min(1., game.gate + kStep / 0.6);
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
