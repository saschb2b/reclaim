#include "game/rules/bench.h"

namespace reclaim {

namespace {
constexpr double kStep = 1. / 60;
}

bool Creep::step(Body& who, Point to, double pace, bool seen, double dt) {
    const bool turn_round = seen && !watched;
    watched = seen;
    frozen = seen ? frozen + dt : 0;
    if (seen) return turn_round;
    const double far = length(to.x - who.x, to.y - who.y);
    if (far <= 0) return false;
    const double advance = std::min(pace * dt, far);
    who.dir = std::atan2(to.y - who.y, to.x - who.x);
    who.x += advance * std::cos(who.dir);
    who.y += advance * std::sin(who.dir);
    phase = std::fmod(phase + advance / Hero::kCycle, 1.);
    return false;
}

void Bench::say(Talk::Step words) {
    if (!words.text) return;
    line = words.text;
    speaker = game.who_does(words);
    line_left = 2;
}

void Bench::begin(Round next) {
    round = next;
    caught = kClear;
    scent = elapsed = back = stood = 0;
    ear = {};
    noticed = peeking = false;
    way = {kClayGate};
    if (round == kDone) return;
    if (round == kSix) {
        prints.clear();
        catches = jams = 0;
        cup = true;
        looked = rustled = feet = idle = broom = woodpile = ran = soap = false;
        say(yard_lines::kAtTheGate[0]);
    }
    if (round == kAgain) {
        // Keep the strip she swept. The same lull as on the heath comes first.
        game.hero = Hero{};
        game.hero.x = kClayGate.x, game.hero.y = kClayGate.y, game.hero.dir = kPi, game.hero.young = true;
        game.puffs.clear();
        game.wind.phase = Wind::kLull, game.wind.t = 0, game.wind.to = 0;
        return;
    }
    game.start_home(true);
    game.at_bench = true;
    game.cut = {};
    game.story.at = 3;
    game.people.clear();
    game.swept.clear();
    Hero& h = game.hero;
    h.x = kClayGate.x, h.y = kClayGate.y, h.dir = kPi, h.young = round < kGrown;
    if (round == kTwelve) {
        h.x = 432, h.y = 174, h.sits = true;
        for (int i = 1; i <= 46; i++) way.push_back({kClayGate.x, lerp(kClayGate.y, h.y, i / 46.)});
        for (int i = 1; i <= 156; i++) way.push_back({lerp(kClayGate.x, h.x, i / 156.), h.y});
    }
    gran.x = kSeat.x, gran.y = kSeat.y, gran.dir = kPi;
    if (round == kSwapped) {
        h.x = kSeat.x, h.y = kSeat.y, h.sits = true;
        gran.x = kSeat.x + 142;
        creep = {};
    }
    Land& land = game.land;
    for (Thing& t : land.things) if (t.kind == Thing::kBench) t.look = 0.25;  // a quarter of a turn: she sits with her back to the gate
    Gate::leave_out(land);
    // Both doors stay shut during the game in the yard.
    for (size_t i = 0; i < land.cells(); i++) {
        const Point p = land.middle(static_cast<int>(i));
        const double x = p.x - kSeat.x, y = p.y - kSeat.y;
        const bool pile = std::abs(p.x - kWood.x) < 20 && std::abs(p.y - kWood.y) < 12;
        if (std::abs(p.x - kHouse.x) < kHouse.wide / 2 && std::abs(p.y - kHouse.y) < kHouse.deep / 2) land.solid[i] = kThere;
        if (pile) land.solid[i] = kThere, land.ground[i] = Ground::kWall;
        if (land.solid[i] || round >= kGrown) continue;
        // The summer wind takes the loose straw west. It settles in a broad drift by the bench.
        const double edge = 0.94 + 0.18 * noise(x / 23, y / 16, 5);
        // The bench breaks the drift on the far side. In late summer the straw is everywhere.
        if (round == kSix && x < -50 && std::abs(y) < 14 * edge) continue;
        if (length((x + 25) / 113, y / (round == kSix ? 68 : 86)) < edge) {
            land.ground[i] = Ground::kStraw;
            land.grass[i] = land.full[i] = 0;
        }
    }
    land.mark_shelter();
}

// Skip loops on the way home. A long wander still takes only two seconds to undo.
void Bench::record(Point at) {
    for (size_t i = 0; i < way.size(); i++) {
        if (length(at.x - way[i].x, at.y - way[i].y) >= 1) continue;
        way.resize(i + 1);
        return;
    }
    way.push_back(at);
}

void Bench::catch_her(Caught how) {
    caught = how;
    peeking = round == kSix;
    released = false;
    back = 2;
    if (how == kJam) {
        line.clear();
        if (hat_away()) say(yard_lines::kJamHat);
        else if (round == kTwelve) {
            if (!soap) soap = true, say(yard_lines::kSoap);
        } else {
            if (!jams) say(yard_lines::kJam);
            if (jams == 1 && game.opening == State::kJourney) say(yard_lines::kStill);
            jams++;
        }
    } else if (!feet && game.underfoot(game.hero.x, game.hero.y) == Footing::kStraw) feet = true, say(yard_lines::kFeet);
    catches++;
}

void Bench::swap(const Input& input) {
    const bool looking = input.x > 0.3;
    game.hero.dir = looking ? 0 : kPi;
    if (creep.step(gran, kSeat, std::max(16., 26 - 2 * static_cast<double>(prints.size())), looking, kStep)) {
        const bool left = creep.phase < 0.5;
        prints.push_back({elapsed, {gran.x, gran.y + (left ? 3 : -3)}, left});
        if (prints.size() == 1) say(yard_lines::kTreeOnce);
        if (prints.size() == 2) say(yard_lines::kWind);
        if (prints.size() == 3) say(yard_lines::kOld);
    }
    if (!looking && gran.x - kSeat.x < 14) {
        say(yard_lines::kCaught);
        begin(kDone);
    }
}

void Bench::step(Input input) {
    elapsed += kStep;
    if ((line_left -= kStep) <= 0) line.clear();
    if (round == kDone) {
        if (input.act) begin(kSix);
        return;
    }
    if (round == kSwapped) return swap(input);
    Hero& h = game.hero;
    if (back > 0) {
        back = std::max(0., back - kStep);
        if (back < 1e-8) back = 0;
        const double part = smooth(0, 2, back) * static_cast<double>(way.size() - 1);
        const size_t i = static_cast<size_t>(part);
        const Point a = way[i], b = way[std::min(i + 1, way.size() - 1)];
        const double x = lerp(a.x, b.x, part - std::floor(part)), y = lerp(a.y, b.y, part - std::floor(part));
        h.moves = back > 0;
        h.dir = std::atan2(y - h.y, x - h.x);
        h.walked += length(x - h.x, y - h.y);
        h.x = x, h.y = y;
        if (input.x >= -0.3) released = true;
        if (released && input.x < -0.3 && peeking) {
            peeking = false;
            if (!looked) looked = true, say(yard_lines::kLooked[0]);
        }
        if (!back) {
            if (hat_away() && game.opening == State::kJourney) return begin(kTwelve);
            peeking = false;
            way.resize(1);
            caught = kClear;
            game.puffs.clear(), game.shots.clear();
            ear = {};
            h.stride = scent = 0;
            h.dir = kPi;
            line.clear();
        }
        return;
    }
    input.roll = input.ember = false;
    if (round < kTwelve) input.stone = false;
    // The try begins as she steps through the gate. Nobody is caught while waiting outside.
    if (way.size() == 1 && round < kGrown && !input.x && !input.y && game.opening != State::kTwelve) return;
    if (game.opening != State::kTwelve) game.events.clear();  // the throw has already happened at twelve
    const bool touch = input.act && !game.talk.on();
    input.act = input.act && game.talk.across();
    game.step(kStep, input);
    if (h.moves && round < kGrown) record({h.x, h.y});
    const bool sweep = std::any_of(game.events.begin(), game.events.end(), [](const Event& e) { return e.kind == Event::kSweeps; });
    if (sweep && round <= kTwelve) {
        game.land.each(h.x + 18 * std::cos(h.dir), h.y + 18 * std::sin(h.dir), 22, [&](int cell, double, double) {
            Ground& ground = game.land.ground[static_cast<size_t>(cell)];
            if (ground == Ground::kStraw) ground = Ground::kPath;
        });
    }
    if (round == kGrown) {
        if (near()) noticed = true;
        stood = near() ? stood + kStep : 0;
        if ((touch && near()) || stood >= 15) {
            cup = stood >= 15;
            say(yard_lines::kAwake);
            begin(kSwapped);
        } else if (noticed && (sweep || std::any_of(game.heard.begin(), game.heard.end(), [](const Noise& n) { return n.knock; }))) {
            say(yard_lines::kRacket);
            begin(kSwapped);
        }
        return;
    }
    if (game.opening == State::kJourney && round == kTwelve && input.x > 0 && h.x >= kClayGate.x && std::abs(h.y - kClayGate.y) < 24) {
        say(yard_lines::kGate);
        return begin(kGrown);
    }
    double smell = 0;
    game.scent_at(gran, smell);
    scent = std::max(0., scent + kStep * (smell ? std::min(1.6, smell) * 0.72 : -0.13));
    if (game.opening == State::kAgain && game.wind.phase != Wind::kLull) return;
    if (scent > 0.18) return catch_her(kJam);
    const auto heard = ear.listen(game.heard, gran, false, kStep);
    if (heard == Ear::kFound) return catch_her(kFeet);
    if (heard == Ear::kFirst) {
        if (sweep && !broom) {
            broom = true;
            if (game.opening == State::kSix) game.begin_talk(Talk::kBroom, 0);
            else say(yard_lines::kBroom[0]);
        } else if (!sweep && h.run && !ran) ran = true, say(yard_lines::kRun);
        else if (!sweep && !h.run && !rustled) rustled = true, say(yard_lines::kNoise);
    }
    if (heard == Ear::kKnock && !woodpile && length(ear.at.x - kWood.x, ear.at.y - kWood.y) < 33) woodpile = true, say(yard_lines::kWood);
    if (game.opening == State::kJourney && near() && touch) {
        say(round == kTwelve ? yard_lines::kBest : yard_lines::kWin);
        begin(round == kSix ? kAgain : round == kAgain ? kTwelve : kGrown);
    }
}

}  // namespace reclaim
