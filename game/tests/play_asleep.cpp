// Both hands go through the game's own buttons. Vary which foot she starts on in each direction.
#include <algorithm>
#include <cstdio>

#include "game/bench_walk.h"
#include "game/play/hand.h"
#include "game/play/journey.h"

using namespace reclaim;

namespace {

bool tries(bool keys, BenchWalk::Way way, State::Part part) {
    int won = 0, smell = 0, feet = 0, steps = 0;
    beyond::Input devices;
    devices.start(false);
    if (!keys) devices.controllers.add_script({}, beyond::ControllerKind::kXbox);
    int tick = 0;
    for (int seed = 1; seed <= 40; seed++) {
        Bench b(seed);
        b.open(part);
        auto& g = b.game;
        g.hero.stride = 30. * (seed - 1) / 40;
        Hand hand;
        BenchWalk walk;
        for (int i = 0; i < 1800; ++i) {
            Input in;
            if (g.talk.across() || b.chasing() || g.hat.wearer == State::Hat::kTaper) {
                FirstGame chase;
                in = chase.press(b);
            } else if (i >= 2) in = walk.press(b, way);
            press(devices, keys, in);
            devices.begin_step(tick++);
            b.play(hand.read(devices, g));
            steps++;
            if (b.back || (g.talk.on() && !g.talk.across())) break;
        }
        smell += b.caught == Bench::kJam;
        feet += b.caught == Bench::kFeet;
        won += g.talk.which == (part == State::kSix ? Talk::kGotYou : Talk::kTooBig);
        if (won + smell + feet != seed) {
            std::printf("stuck at %.0f %.0f seed %d, way %d, part %d\n", g.hero.x, g.hero.y, seed, way, part);
            devices.stop();
            return false;
        }
        // A straight walk can make two sounds while the wind is still falling.
        // Whoever Gran heard must get a second try, even if the gust came on the way back.
        if (b.back) {
            FirstGame retry;
            for (int i = 0; i < 2400 && (!g.talk.on() || g.talk.across()); ++i) {
                press(devices, keys, retry.press(b));
                devices.begin_step(tick++);
                b.play(hand.read(devices, g));
            }
            if (!g.talk.on() || g.talk.across() || b.catches != 1) {
                std::printf("could not try again after seed %d, way %d, part %d\n", seed, way, part);
                devices.stop();
                return false;
            }
        }
    }
    devices.stop();
    std::printf("%s part %d way %d: %d/40, nose %d ear %d, %.2f seconds\n", keys ? "keys" : "pad", part, way, won, smell, feet, steps / 2400.);
    if (part == State::kAgain) return way == BenchWalk::kStraight ? feet > 0 && won > 0 && !smell : won == 40;
    if (way == BenchWalk::kStraight) return smell == 40;
    // The gate sets where her first foot falls. A few lucky steps are possible.
    if (way == BenchWalk::kStraw) return won > 0 && won < 8 && feet == 40 - won;
    return won == 40;
}

// Taper can move even while a reply waits at the gate. Gran gives the clue twice at most.
bool morning(bool turn) {
    Bench b;
    b.open();
    auto& g = b.game;
    Input use;
    use.act = true;
    const auto finish = [&]() {
        for (int i = 0; i < 1800 && g.talk.on(); ++i) b.play(use);
        return !g.talk.on();
    };
    b.play({});
    if (g.talk.which != Talk::kAtTheGate || !g.talk.across()) return false;
    const double from = g.hero.x;
    b.play({-1, 0});
    if (g.hero.x >= from || g.talk.step || !finish()) return false;
    for (int attempt = 1; attempt <= 3; ++attempt) {
        for (int i = 0; i < 600 && !b.back; ++i) b.play({-1, 0});
        if (!b.back || b.jams != attempt) return false;
        if (attempt == 1 && g.saying.text != yard_lines::kJam.text) return false;
        for (int i = 0; i < 121 && b.back; ++i) b.play({turn && b.back < 1 ? -1. : 0., 0});
        if (b.back) return false;
        if (attempt == 1) {
            if (g.talk.which != (turn ? Talk::kLooked : Talk::kDidYouLook) || !finish()) return false;
        } else if (attempt == 2) {
            if (g.saying.text != yard_lines::kStill.text || g.talk.on()) return false;
            for (int i = 0; i < 900 && g.saying.there(); ++i) b.play({});
        } else if (g.talk.on() || g.saying.there()) return false;
    }
    int calls = 0;
    for (int i = 0; i < 2400; ++i) {
        b.play({});
        if (!g.saying.t && g.saying.text == yard_lines::kIdle.text) ++calls;
    }
    return calls == 1;
}

bool read_at_leisure() {
    Bench b;
    b.open(State::kTwelve);
    b.play({});
    auto& g = b.game;
    if (g.talk.which != Talk::kMyTurn || g.saying.who != 0) return false;
    const auto first = g.saying.text;
    for (int i = 0; i < 1800; ++i) b.play({});
    if (g.saying.text != first || g.talk.step || g.has_stone) return false;
    Input next;
    next.act = true;
    b.play(next);
    return g.talk.step == 1 && g.saying.who == -1 && g.saying.there();
}

bool waits() {
    Bench b;
    b.open();
    Input skip;
    skip.skip = true;
    for (auto part : {State::kSix, State::kAgain, State::kTwelve, State::kGrown}) {
        for (int i = 0; i < 1800; ++i) b.play({});
        if (b.game.opening != part || b.catches || b.chasing()) return false;
        for (int i = 0; i < 59; ++i) b.play(skip);
        if (b.game.opening != part || b.game.skip < 0.98) return false;
        b.play({});
        if (b.game.skip || b.game.opening != part) return false;
        for (int i = 0; i < 120; ++i) b.play(skip);
    }
    if (b.game.opening != State::kAutumn) return false;
    b.play({});
    for (int i = 0; i < 60; ++i) b.play(skip);
    return !b.game.at_bench && b.game.opening == State::kRiver && b.game.hero.jar;
}

bool years(bool keys, State::Part part, int how) {
    beyond::Input devices;
    devices.start(false);
    if (!keys) devices.controllers.add_script({}, beyond::ControllerKind::kXbox);
    static_assert(WalkHome::kSteps == 10 && WalkHome::kStride <= 27);
    int tick = 0, passed = 0;
    for (int seed = 1; seed <= 40; ++seed) {
        Bench b(seed);
        b.open(part);
        auto& g = b.game;
        FirstGame walk;
        walk.looks = how ? 3 : 0;
        walk.stay = walk.sit = how != 0;
        Hand hand;
        bool threw = false, knocked = false, won = false, gate = false, stick = false, step = false;
        bool horse = false, never = false, sways = false, promise = false, home = false, wrong = false;
        int delay = 0, beats = 0, last_beat = -1;
        Point hole;
        for (int i = 0; i < 10800 && g.opening == part; ++i) {
            Input in = walk.press(b);
            if (part == State::kTwelve) {
                if (g.hero.sits) in.stone = i == seed;  // too early
                if (seed % 2 == 0 && g.hero.x >= Bench::kGate.x - 8) {
                    in.x = 1;  // keep running while Gran calls after them
                    in.run = true;
                }
                if (g.has_stone && in.stone) in.x = seed % 2 ? 1 : -1;
                if (g.talk.which == Talk::kTree && delay++ < seed) in.act = false;
                if (g.talk.which == Talk::kHorse && !g.talk.step) horse = g.saying.who == 1;
                if (g.talk.which == Talk::kWoodBack && g.talk.step == 2) won = g.saying.who == 1;
                never |= g.talk.which == Talk::kNeverLooked;
                sways |= g.talk.which == Talk::kSways;
            } else {
                if (g.talk.which == Talk::kAshes) {
                    promise = g.hero.sits == walk.sit;
                    if (walk.sit && (g.hero.x != b.kSeat.x || g.people.front().x != b.kSeat.x || g.hero.y - g.people.front().y < 16)) wrong = true;
                }
                if (g.hero.sits && g.talk.which == Talk::kAshes && g.talk.t > 0.5) {
                    const bool asking = g.talk.step == 4, answering = g.talk.step == 5;
                    if ((g.gran.dir < kPi) != (asking || answering) || (g.hero.dir > kPi) != answering) wrong = true;
                }
                if (g.together > 60 && delay++ < seed) in = {};
                if (g.indoors.much > 0) home = gate;
            }
            press(devices, keys, in);
            devices.begin_step(tick++);
            const auto& her = g.people.front();
            const Point was{her.x, her.y};
            const double before = g.together;
            b.play(hand.read(devices, g));
            if (g.opening != part) break;
            const bool under_hat = part == State::kTwelve && g.hero.sits;
            if (g.hat.wearer != (under_hat ? State::Hat::kTaper : State::Hat::kGran)) wrong = true;
            if (g.talk.which == Talk::kWoodBack && (g.gran.let_go < 0 || g.hero.x != Bench::kShoulder.x || g.hero.y != Bench::kShoulder.y)) wrong = true;
            if (g.gran.frozen && her.x != was.x) wrong = true;
            if ((g.talk.which == Talk::kRain || g.talk.which == Talk::kAshes) && g.gran.pose != State::Gran::kPeeks) wrong = true;
            if (g.gran.pose == State::Gran::kTogether) {
                if (!in.x && !in.y && before && (her.x != was.x || her.y != was.y)) wrong = true;
                if (!g.fits(her.x, her.y, 6, Rules::kOnFoot) || !g.fits(g.hero.x, g.hero.y, 5, Rules::kAsHero)) {
                    if (!wrong) std::printf("blocked at %.1f %.1f and %.1f %.1f\n", her.x, her.y, g.hero.x, g.hero.y);
                    wrong = true;
                }
            }
            for (const Event& e : g.events) {
                if (e.kind == Event::kThrows) threw = true;
                if (e.kind == Event::kKnock && length(e.x - Bench::kWood.x, e.y - Bench::kWood.y) < 33 && b.ear.drawn)
                    knocked = g.saying.text == yard_lines::kWood.text;
                if (e.kind == Event::kGate) {
                    gate = true;
                    if (Gate::is_open(g.land) || !g.fits(g.hero.x, g.hero.y, 5, Rules::kAsHero)) wrong = true;
                }
                if (e.kind == Event::kCup || e.kind == Event::kTap) wrong = true;
                if (g.gran.pose == State::Gran::kTogether && (e.kind == Event::kFoot || e.kind == Event::kStick || e.kind == Event::kGranStep)) {
                    constexpr Event::Kind order[] = {Event::kFoot, Event::kStick, Event::kGranStep};
                    if (last_beat == i || before == g.together || e.kind != order[beats % 3]) wrong = true;
                    if (e.kind == Event::kStick) hole = {e.x, e.y};
                    if (e.kind == Event::kGranStep) {
                        const double across = (hole.x - e.x) * (g.hero.x - e.x) + (hole.y - e.y) * (g.hero.y - e.y);
                        if (across >= 0 || std::abs(length(hole.x - e.x, hole.y - e.y) - 6) > 0.5) wrong = true;
                    }
                    ++beats;
                    last_beat = i;
                }
                if (e.kind == Event::kStick) stick = true;
                if (e.kind == Event::kGranStep && g.underfoot(e.x, e.y) == Footing::kStraw) step = true;
            }
        }
        const bool right = part == State::kTwelve ? step && horse && !stick && never != walk.stay && sways == walk.stay &&
                               won == walk.stay && threw == walk.stay && knocked == walk.stay && g.opening == State::kGrown :
                           promise && home && stick && beats == 3 * WalkHome::kSteps && !knocked && g.opening == State::kAutumn;
        if (right && gate && !wrong) ++passed;
        else {
            std::printf("seed %d part %d at %.0f %.0f, Gran %.0f %.0f, knock %d won %d gate %d stick %d horse %d never %d sways %d promise %d home %d wrong %d\n",
                seed, part, g.hero.x, g.hero.y, g.people.front().x, g.people.front().y, knocked, won, gate, stick, horse, never, sways, promise, home, wrong);
            break;
        }
    }
    devices.stop();
    std::printf("%s part %d way %d: %d/40 in %.2f seconds\n", keys ? "keys" : "pad", part, how, passed, tick / 2400.);
    return passed == 40;
}

bool leave(bool keys) {
    beyond::Input devices;
    devices.start(false);
    if (!keys) devices.controllers.add_script({}, beyond::ControllerKind::kXbox);
    int tick = 0, passed = 0;
    for (int seed = 1; seed <= 40; ++seed) {
        Bench b(seed);
        FirstGame walk;
        walk.looks = seed % 2;
        if (walk.looks) b.prints.push_back({1, {369, 253}, false});
        b.open(State::kAutumn);
        auto& g = b.game;
        Hand hand;
        bool wrong = false, gate = false, heard = false, table = false, coals = false;
        int swept = 0;
        double room = 1000;
        for (int i = 0; i < FirstGame::kLimit && g.opening != State::kJourney; ++i) {
            Input in = walk.press(b);
            // The film reads every line. Here try a different quick reader on each visit.
            if (g.talk.at_gate() && g.talk.now()->kind == Talk::Step::kSays) in.act = g.talk.t >= seed / 60.;
            if (i == seed) in.sweep = in.stone = true;
            if (i == seed + 210) in.sweep = true;  // no broom yet
            press(devices, keys, in);
            devices.begin_step(tick++);
            const auto real = hand.read(devices, g);
            if (g.at_bench) b.play(real);
            else {
                g.events.clear();
                g.step(1. / 60, real);
            }
            for (const Event& e : g.events) {
                if (e.kind == Event::kLeaves) swept++;
                if (e.kind == Event::kGate) gate = true;
                if (e.kind == Event::kBreath) heard = true;
            }
            if (g.at_bench && g.hat.wearer != State::Hat::kTaper) wrong = true;
            if (g.at_bench && g.indoors.much == 1) {
                if (g.hero.jar && !table) {
                    table = true;
                    if (g.hero.x < Bench::kJar.x + 9) wrong = true;  // come to the free end
                }
                if (g.hearth_lit) coals = true;
            }
            if (g.talk.which == Talk::kHat) {
                for (const Person& one : g.people) {
                    room = std::min(room, length(one.x - g.hero.x, one.y - g.hero.y));
                    for (const Person& other : g.people)
                        if (&one != &other) room = std::min(room, length(one.x - other.x, one.y - other.y));
                }
            }
            if (g.at_bench && ((!g.broom && swept) || (g.hero.jar && !swept) || (gate && (!g.knife || !g.has_ember() || !g.has_bottle())))) wrong = true;
        }
        if (seed == 1 || room < 24) std::printf("closest at the fire %.1f pixels\n", room);
        if (!wrong && room >= 24 && room < 30 && table && coals && gate && swept >= 4 && heard && g.stool == 1 && g.opening == State::kJourney) passed++;
        else {
            std::printf("seed %d at %.1f %.1f part %d, leg %d, bank %d, swept %d, gate %d, heard %d, wrong %d\n",
                        seed, g.hero.x, g.hero.y, g.opening, walk.along, walk.bank, swept, gate, heard, wrong);
            break;
        }
    }
    devices.stop();
    std::printf("%s from the empty bench through Okka: %d/40 in %.2f seconds\n", keys ? "keys" : "pad", passed, tick / 2400.);
    return passed == 40;
}

// There is no order to her errands. Stop the conversation after each line and leave in the middle of the knot.
bool last_morning() {
    Input take, hold;
    take.act = hold.hold = true;
    int order[] = {0, 1, 2};
    constexpr Point at[] = {{290, 172}, {320, 176}, {402, 191}};
    int orders = 0, lines = 0, tied = 0;
    do {
        Bench b;
        b.open(State::kAutumn);
        auto& g = b.game;
        auto& h = g.hero;
        h.sits = false;
        h.x = 716, h.y = Bench::kGate.y;
        b.play({});
        if (g.talk.on() || g.gate || g.has_bottle()) return false;
        if (!orders) {
            h.x = Gate::kWell.x - 16, h.y = Gate::kWell.y;
            for (int i = 1; i < 60 * Gate::kLift; i++) b.play(hold);
            b.play({});
            if (g.hens_watered() || g.hold) return false;
            for (int lift = 0; lift < 2; lift++) {
                for (int i = 0; i < 60 * Gate::kLift; i++) b.play(hold);
                if (g.drew_water != (lift == 0) || !g.hens_watered()) return false;
                b.play({});
            }
        }
        for (int item : order) {
            h.x = at[item].x, h.y = at[item].y;
            b.play(take);
            if (!(item == 0 ? h.jar : item == 1 ? g.has_ember() : g.knife)) return false;
            if (h.jar && !(g.has_ember() && g.knife)) {
                h.x = 716, h.y = Bench::kGate.y;
                b.play({});
                if (!g.talk.at_gate() && !g.has_bottle()) return false;
                for (int i = 0; i < 600 && !g.has_bottle(); i++) b.play(take);
                for (int i = 0; i < 120; i++) b.play(take);
                if (g.gate || !g.has_bottle()) return false;
            }
        }
        if (g.broom || g.hens_watered() != !orders) return false;
        h.x = 716, h.y = Bench::kGate.y;
        b.play({});
        for (int step = 0; step < 60 && g.talk.on(); step++) {
            const auto one = *g.talk.now();
            const auto which = g.talk.which;
            const int index = g.talk.step;
            if (one.kind == Talk::Step::kSilent) {
                for (int i = 0; i < 180 && g.talk.step == index; i++) b.play({});
                continue;
            }
            const bool knot = one.kind == Talk::Step::kTiesBottle;
            if (knot && g.has_bottle()) return false;
            for (int i = 0; i < 18; i++) b.play({-1, 0});
            if (g.talk.on() || g.talked[which] != index + !knot) return false;
            if (!knot && (g.saying.text != one.text || !g.saying.there())) return false;
            for (int i = 0; i < 900 && g.saying.there(); i++) b.play({});
            if (g.talk.on() || g.saying.there()) return false;
            for (int i = 0; i < 18; i++) b.play({1, 0});
            if (knot) {
                if (!g.talk.on() || g.talk.step != index || g.has_bottle()) return false;
                for (int i = 0; i < 200 && !g.has_bottle(); ++i) b.play({});
                if (!g.has_bottle()) return false;
                ++tied;
            } else ++lines;
        }
        for (int i = 0; i < 120; ++i) b.play({});
        if (g.gate != 1 || !g.has_bottle() || !Gate::is_open(g.land) || g.talk.on()) return false;
        ++orders;
    } while (std::next_permutation(order, order + 3));
    std::printf("Gate open in %d orders. Left on %d lines and during %d knots.\n", orders, lines, tied);
    return orders == 6 && lines == 2 * (Talk::steps_of(Talk::kHalfBarrel) + Talk::steps_of(Talk::kHarmsBottle) - 3) && tied == 2;
}

bool film(bool keys) {
    beyond::Input devices;
    devices.start(false);
    if (!keys) devices.controllers.add_script({}, beyond::ControllerKind::kXbox);
    FirstGame walk;
    Bench b;
    b.open();
    Hand hand;
    auto& g = b.game;
    int i = 0;
    int breaths = 0, under = 0, tapped = 0, carried = 0;
    bool round = false;
    for (; i < FirstGame::kLimit && g.opening != State::kJourney; i++) {
        press(devices, keys, walk.press(b));
        devices.begin_step(i);
        const Input in = hand.read(devices, g);
        if (g.at_bench) b.play(in);
        else {
            g.events.clear();
            g.step(1. / 60, in);
            for (const Event& e : g.events) if (e.kind == Event::kBreath) ++breaths;
        }
        if (g.opening == State::kAgain) {
            if (g.under_brim() && g.hero.moves) ++under;
            for (const Event& e : g.events) if (g.under_brim() && e.kind == Event::kTap) ++tapped;
            if (g.basket && g.hero.moves && !g.basket_stands) ++carried;
            if (g.basket && g.hero.y < kHouse.y - kHouse.deep / 2 && g.people.front().y < kHouse.y - kHouse.deep / 2) round = true;
        }
        if (g.saying.there() && !g.saying.t) std::printf("%.2f %s\n", i / 60., g.saying.text.c_str());
    }
    devices.stop();
    std::printf("at the fire after %.2f seconds, caught %d, breaths %d\n", i / 60., b.catches, breaths);
    std::printf("%d steps under the brim, %d taps, %d steps with the basket, behind the house %d\n", under, tapped, carried, round);
    return under && tapped == 1 && carried && round && g.talked[Talk::kHat] == Talk::steps_of(Talk::kHat) && g.stool == 1 && breaths == 1 &&
           !g.at_bench && b.catches == 1 && walk.peeks == 3;
}
}  // namespace

// From wherever she reaches Gran, her hand comes to lie on the same spot, and it stays there as long as the button is down.
bool holds_on() {
    int tried = 0, longest = 0;
    for (int i = 0; i < 24; i++) {
        Bench b(7);
        b.open(State::kSix);
        auto& g = b.game;
        for (int k = 0; k < 3; k++) b.play({-1, 0});
        Input next;
        next.act = true;
        for (int k = 0; k < 1800 && g.talk.on(); k++) b.play(next);
        const double a = i * kPi / 12;
        const Point from{Bench::kSeat.x + 28 * std::cos(a), Bench::kSeat.y + 28 * std::sin(a)};
        if (!g.fits(from.x, from.y, 5, Rules::kOnFoot)) continue;
        g.hero.x = from.x, g.hero.y = from.y;
        b.ear = {};
        Input press;
        press.act = press.hold = true;
        b.play(press);
        if (b.back) continue;  // Gran was faster.
        tried++;
        press.act = false;
        int steps = 0;
        while (g.gran.touch < 0 && steps < 200) b.play(press), steps++;
        longest = std::max(longest, steps);
        for (int k = 0; k < 300; k++) b.play(press);
        const bool lies = g.hero.x == Bench::kShoulder.x && g.hero.y == Bench::kShoulder.y && !g.hero.moves && !g.talk.on() && g.gran.let_go < 0;
        b.play({});
        if (!lies || !g.talk.on() || g.gran.let_go < 0) {
            std::printf("her hand does not stay, from %.0f %.0f: she is at %.1f %.1f after %d steps\n", from.x, from.y, g.hero.x, g.hero.y, steps);
            return false;
        }
        for (int k = 0; k < 2000 && g.opening == State::kSix; k++) {
            Input read;
            read.act = k % 20 == 0;
            b.play(read);
        }
        if (g.opening != State::kAgain || g.gran.touch >= 0) return std::printf("she does not run back\n"), false;
    }
    std::printf("Her hand lay on the shoulder from %d sides, after %.1f seconds at most.\n", tried, longest / 60.);
    return tried >= 10;
}

int main() {
    const bool turns = morning(true), straight = morning(false);
    std::printf("three catches and a wait, with a look %d, without %d\n", turns, straight);
    if (!last_morning()) return std::puts("last morning failed"), 1;
    bool ok = waits() && read_at_leisure() && turns && straight && holds_on();
    for (bool keys : {false, true}) {
        ok &= film(keys);
        ok &= leave(keys);
        for (auto part : {State::kTwelve, State::kGrown})
            for (int how : {0, 1}) ok &= years(keys, part, how);
        for (auto part : {State::kSix, State::kAgain})
            for (auto way : {BenchWalk::kStraight, BenchWalk::kStraw, BenchWalk::kWest, BenchWalk::kWait})
                ok &= tries(keys, way, part);
    }
    return ok ? 0 : 1;
}
