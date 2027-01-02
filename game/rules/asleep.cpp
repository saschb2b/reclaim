// The title and the first two games in the yard. A journey remembers the part and the ground she swept.
#include "game/rules/bench.h"

namespace reclaim {

namespace {
constexpr double kStep = 1. / 60;
using Gran = State::Gran;
using Hat = State::Hat;
}

void Bench::at_gate() {
    way = {kGate};
    game.hero.x = kGate.x, game.hero.y = kGate.y;
    game.wind.a = std::atan2(kSeat.y - kGate.y, kSeat.x - kGate.x);
    game.hero.dir = game.wind.a;
}

void Bench::open(State::Part part) {
    if (part == State::kAutumn) return leaves();
    if (part == State::kRiver) return river();
    // The tea table has its place here as soon as the room is ready.
    if (part == State::kTable || part == State::kSwapped) part = State::kTwelve;  // older journeys kept the turn under the hat apart
    const bool keep = part == State::kAgain || (part == State::kSix && game.opening == part);
    auto before = std::move(game.land.ground);
    game.events.clear();
    begin(part == State::kTwelve ? kTwelve : part == State::kGrown ? kGrown : kSix);
    Gate::build(game.land);
    if (keep && before.size() == game.land.cells()) {
        for (size_t i = 0; i < before.size(); i++)
            if (game.land.ground[i] == Ground::kStraw && before[i] == Ground::kPath) game.land.ground[i] = Ground::kPath;
    }
    if (part == State::kAgain) begin(kAgain);
    game.opening = part;
    game.hearth_lit = part == State::kSix || part == State::kAgain;
    game.bucket.is_there = game.basket_stands = game.hearth_lit;
    game.bucket.at = {520, 305};
    game.basket_at = {474, 275};
    game.people.emplace_back();
    auto& her = game.people.front();
    her.x = gran.x, her.y = gran.y, her.dir = kPi, her.seat = true;
    game.hat.at = kSeat;
    returning = false;
    hand = kFree;
    flying = 0;
    held = 0;
    enter(kArrives);
    at_gate();
    auto& h = game.hero;
    if (part == State::kTwelve) {
        h.x = kSeat.x, h.y = kSeat.y, h.dir = kPi, h.sits = true;
        her.x += 142, her.seat = false;
        game.hat.wearer = Hat::kTaper;
        game.wind.a = 0, game.wind.lee_is_east = true;
        creep = {};
        woodpile = false;
        prints.clear();
        Person harm;
        harm.kind = Person::kFenna;
        harm.x = kGate.x, harm.y = kGate.y, harm.small = harm.inside = true;
        game.people.push_back(harm);
        game.begin_talk(Talk::kMyTurn, 0);
        enter(kCreeps);
    } else if (part == State::kGrown) {
        game.wet = 0.8;
        game.gate = 1;
        prints.clear();
        call(yard_lines::kHomeAgain);
    }
    pose();
}

void Bench::next_part() {
    const bool down = held > 0;
    switch (game.opening) {
    case State::kSix: open(State::kAgain); break;
    case State::kAgain: case State::kTable: open(State::kTwelve); break;
    case State::kTwelve: open(State::kGrown); break;
    case State::kGrown:
    case State::kSwapped: open(State::kAutumn); break;
    case State::kAutumn: open(State::kRiver); break;
    default: break;
    }
    if (down) held = 60;  // release before leaving another part
}

void Bench::pose() {
    auto& face = game.gran;
    auto& her = game.people.front();
    auto& hat = game.hat;
    const auto& h = game.hero;
    const auto next = stage == kCreeps ? (creep.watched ? Gran::kTree : Gran::kCreeps) :
        stage == kHelping ? Gran::kTogether :
        game.opening == State::kGrown && (stage == kSits || stage == kPromise) ? Gran::kPeeks :
        !her.seat ? Gran::kChases : hat.wearer != Hat::kGran ? Gran::kBare :
        peeking && back < 1.5 ? Gran::kPeeks : caught == kJam || scent > 0 ? Gran::kSmells :
        ear.left > 0 ? Gran::kHears : Gran::kAsleep;
    face.since = next == face.pose ? face.since + kStep : 0;
    face.pose = next;
    face.dir = next == Gran::kHears ? std::atan2(ear.at.y - her.y, ear.at.x - her.x) :
        next == Gran::kPeeks ? std::atan2(h.y - her.y, h.x - her.x) : her.dir;
    if (stage == kPromise && h.sits) {
        const auto* reply = game.talk.now();
        const bool turn = reply == &yard_lines::kTurnsToGran;
        if (!turn && reply != &yard_lines::kAsksForTheStone) face.dir = her.dir;
        // The borrowed pose turns her shoulders with her head.
        game.hero.dir = lerp(h.dir, kPi + (turn ? 20 : -40) * kPi / 180, 0.12);
    }
    if (hat.wearer == Hat::kGran) {
        hat.at = {her.x, her.y};
        hat.height = next == Gran::kPeeks ? 30 : 22;
    } else if (hat.wearer == Hat::kTaper) {
        hat.at = {h.x, h.y};
        hat.height = game.opening == State::kTwelve ? (hat.lifted ? 28 : 17) : 15;
    }
}

void Bench::play(Input input) {
    game.events.clear();
    held = input.skip ? std::min(61, held + 1) : 0;
    game.skip = held < 60 ? held / 60. : 0;
    if (held == 60) return next_part();
    if (game.opening == State::kAutumn) return autumn(input);
    if (game.opening >= State::kTwelve) {
        later(input);
        if (game.at_bench && !game.autumn) pose();
        return;
    }
    game.bucket.step(kStep);
    if (stage == kToBasket || stage == kBesideHouse || stage == kBehindHouse) return round_house();
    if (!back && (chasing() || game.under_brim() || !game.talk.on() || game.talk.across())) pass_bucket(input);
    if (chasing()) chase(input);
    else if (game.hat.wearer == Hat::kTaper) bring_hat(input);
    else if (game.talk.on() && !game.talk.across()) {
        const int which = game.talk.which;
        listen(input);
        if (game.gran.let_go >= 0) game.gran.touch += kStep, game.gran.let_go += kStep;
        if (!game.talk.on()) {
            if (which == Talk::kGotYou) {
                returning = true;
                back = 2;
                game.gran.touch = game.gran.let_go = -1;
            } else if (which == Talk::kBasket) enter(kToBasket);
        }
    } else play_six(input);
    if (game.bucket.is_there && !game.bucket.since) game.tell(Event::kTap, game.bucket.at.x, game.bucket.at.y);
    pose();
}

void Bench::play_six(Input input) {
    auto& h = game.hero;
    game.near = {};
    if (back > 0) {
        game.step(kStep, {});
        const bool peeks = peeking, jam = caught == kJam;
        step(input);
        if (peeks && !peeking && back > 0) game.gran.looks_back = true;
        if (!back) {
            if (returning) {
                returning = false;
                begin(kAgain);
                at_gate();
                game.opening = State::kAgain;
            } else if (game.gran.looks_back && !game.talked[Talk::kLooked]) game.begin_talk(Talk::kLooked, 0);
            else if (jam && jams == 1) game.begin_talk(Talk::kDidYouLook, 0);
            else if (jam && jams == 2) call(yard_lines::kStill);
            game.gran.looks_back = false;
        }
        return;
    }
    if (hand != kFree) return touch_her(input);
    const bool first = !elapsed && round == kSix;
    const bool touch = input.act && !game.talk.on();
    const bool outside = way.size() == 1 && !input.x && !input.y;
    if (outside) {
        if (round == kSix) {
            listen(input);
            game.puffs.clear();
        }
        elapsed += kStep;
    } else {
        if (!game.talk.on()) input.act = false;
        step(input);
    }
    if (first) game.begin_talk(Talk::kAtTheGate, 0);
    if (!outside && line_left == 2 && !line.empty()) {
        game.talk = {};
        game.say(speaker, line);
    }
    if (back) return;
    if (round == kSix) {
        stood = h.moves || game.saying.there() || game.talk.on() || near() ? 0 : stood + kStep;
        if (!game.talk.on() && !woodpile && h.y > kWood.y && length(h.x - kWood.x, h.y - kWood.y) < 40) {
            woodpile = true;
            call(yard_lines::kBehindWood);
        } else if (stood >= 15 && !idle) {
            idle = true;
            call(yard_lines::kIdle);
        }
    }
    if (outside) return;
    if (round == kAgain && game.wind_at(kHouse.hearth.x, kHouse.hearth.y).x > 12 && game.wind.t > 2.45) {
        game.hat.wearer = Hat::kNobody;
        game.begin_talk(Talk::kCatchIt, 0);
        return;
    }
    if (round != kSix || !near()) return;
    game.near = {Act::kReach, 0, gran.x, gran.y, kReach, "Touch"};
    if (!touch) return;
    reach_shoulder();
}

void Bench::reach_shoulder() {
    game.near = {};
    hand = game.hero.x < kBeside.x - 6 ? kAround : kLast;
    reaches = 0;
}

// She has won as soon as the button goes down. The rest of the way she goes by herself, and her hand stays for as long as the button does.
void Bench::touch_her(const Input& input) {
    constexpr double kPace = 98, kLongest = 2, kTap = 0.9;
    constexpr double kTurned = -kPi + 25 * kPi / 180;  // to the back of Gran's head
    auto& h = game.hero;
    auto& face = game.gran;
    const Point from{h.x, h.y};
    game.step(kStep, {});
    if (hand == kLies) {
        face.touch += kStep;
        if (input.hold || face.touch < kTap) return;
        hand = kFree;
        face.let_go = 0;
        if (game.opening == State::kTwelve) game.begin_talk(Talk::kWoodBack, 1);
        else game.begin_talk(Talk::kGotYou, 0);
        return;
    }
    reaches += kStep;
    if (hand == kAround) {
        if (game.walk_to(h, kBeside.x, kBeside.y, kPace, kStep) < 2 || reaches > kLongest) hand = kLast;
    } else {
        // The ground is closed this near to the bench, so nothing but this takes her there.
        const double x = kShoulder.x - h.x, y = kShoulder.y - h.y, far = length(x, y), step = std::min(kPace * kStep, far);
        if (far > step) h.x += x / far * step, h.y += y / far * step;
        else h.x = kShoulder.x, h.y = kShoulder.y, hand = kLies, face.touch = 0;
        h.dir = hand == kLies ? kTurned : h.dir + turn(h.dir, far > 8 ? std::atan2(y, x) : kTurned) * 0.3;
    }
    h.moves = hand != kLies;
    h.walked += length(h.x - from.x, h.y - from.y);
    record({h.x, h.y});
}

void Bench::chase(Input input) {
    input.ember = input.roll = input.sweep = input.stone = false;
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
        game.walk_to(her, std::min(hat.at.x - 22, game.basket_at.x - 18), hat.at.y, 74, kStep);
    if (hat.height > 8 || length(hat.at.x - h.x, hat.at.y - h.y) > 16) return;
    hat.wearer = Hat::kTaper;
    if (!game.talk.on()) game.begin_talk(Talk::kTooBig, 0);
}

void Bench::bring_hat(Input input) {
    // At full tilt she walks 40 pixels a second under the brim, as in hat_walks.
    input.ember = input.roll = input.sweep = input.stone = input.run = false;
    input.x *= 10. / 68, input.y *= 10. / 68;
    game.step(kStep, input);
    if (game.talk.on()) return;
    if (!game.talked[Talk::kTooBig]) return game.begin_talk(Talk::kTooBig, 0);
    const auto& her = game.people.front();
    if (length(her.x - game.hero.x, her.y - game.hero.y) <= kReach) {
        game.hat.wearer = Hat::kGran;
        game.begin_talk(Talk::kBasket, 0);
    }
}

// A boot taps the pail once. A straight push slides round its rim, even on keys.
void Bench::pass_bucket(Input& input) {
    auto& pail = game.bucket;
    const Hero& h = game.hero;
    const double push = length(input.x, input.y);
    if (!pail.is_there || !push) return;
    const double x = pail.at.x - h.x, y = pail.at.y - h.y, d = length(x, y);
    const double into = x * input.x + y * input.y;
    if (d > Bucket::kHalf + 4 || into <= 0) return;
    if (pail.since >= Bucket::kRocks) pail.knock(std::atan2(input.y, input.x));
    const double along = (x * input.y < y * input.x ? -push : push) / d;
    input.x = -y * along, input.y = x * along;
}

// Gran takes the inside of the bend. The basket is wide, so Taper needs the outside.
void Bench::round_house() {
    auto& h = game.hero;
    auto& her = game.people.front();
    game.step(kStep, {});
    const bool behind = stage == kBehindHouse;
    constexpr double kPace = 54;
    const Point to = stage == kToBasket ? Point{game.basket_at.x, game.basket_at.y + 4} :
        behind ? Point{kHouse.x + 38, kHouse.y - 78} : Point{game.basket_at.x, kHouse.y - 78};
    const Point from{h.x, h.y};
    const double left = game.walk_to(h, to.x, to.y, kPace, kStep);
    h.moves = left > 1;
    h.walked += length(h.x - from.x, h.y - from.y);
    if (stage == kToBasket) {
        if (left <= 1) {
            game.basket = true;
            game.basket_stands = false;
            enter(kBesideHouse);
        }
    } else {
        const Point beside = behind ? Point{to.x + 19, to.y + 2} : Point{to.x - 12, to.y + 16};
        const double rest = game.walk_to(her, beside.x, beside.y, kPace, kStep);
        her.walks = rest > 1;
        if (left <= 1 && rest <= 1) {
            if (behind) return next_part();
            enter(kBehindHouse);
        }
    }
    pose();
}

}  // namespace reclaim
