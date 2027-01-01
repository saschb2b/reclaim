// Both hands go through the game's own buttons. Vary which foot she starts on in each direction.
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
            Input in = i < 2 ? Input{} : walk.press(b, way);
            if (b.chasing()) {
                FirstGame chase;
                in = chase.press(b);
            }
            press(devices, keys, in);
            devices.begin_step(tick++);
            b.play(hand.read(devices, g));
            steps++;
            if (b.back || g.talk.on()) break;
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
            for (int i = 0; i < 1200 && !g.talk.on(); ++i) {
                press(devices, keys, retry.press(b));
                devices.begin_step(tick++);
                b.play(hand.read(devices, g));
            }
            if (!g.talk.on() || b.catches != 1) {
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
    if (way == BenchWalk::kStraw) return won == 6;
    return won == 40;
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
        if (b.game.opening != part) return false;
        for (int i = 0; i < 100; ++i) b.play(skip);
    }
    if (b.game.opening != State::kSwapped) return false;
    b.play({});
    for (int i = 0; i < 60; ++i) b.play(skip);
    return !b.game.at_bench && b.game.opening == State::kJourney;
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
    for (; i < 10800 && g.at_bench; i++) {
        press(devices, keys, walk.press(b));
        devices.begin_step(i);
        b.play(hand.read(devices, g));
        if (g.saying.there() && !g.saying.t) std::printf("%.2f %s\n", i / 60., g.saying.text.c_str());
    }
    devices.stop();
    std::printf("old story after %.2f seconds, caught %d\n", i / 60., b.catches);
    return !g.at_bench && b.catches == 1 && b.prints.size() == 3;
}
}  // namespace

int main() {
    bool ok = waits();
    for (bool keys : {false, true}) {
        ok &= film(keys);
        for (auto part : {State::kSix, State::kAgain})
            for (auto way : {BenchWalk::kStraight, BenchWalk::kStraw, BenchWalk::kWest, BenchWalk::kWait})
                ok &= tries(keys, way, part);
    }
    return ok ? 0 : 1;
}
