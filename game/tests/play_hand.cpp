// Feed the engine's controller and keyboard the same taps, without a display.
#include "game/play/hand.h"
#include "game/play/meadow.h"
#include "game/rules/rules.h"
#include "system_checks.h"

namespace {

using reclaim::Key;

beyond::ScriptedPress press_at(Key action, int start, int end, bool keys = false) {
    const auto& b = binding(action);
    return {start, keys ? b.script_key() : b.pad, end};
}

void play(bool keys) {
    using beyond::check;
    beyond::Input devices;
    devices.start(false);
    devices.controllers.choose(beyond::ControllerFamily::kAutomatic, true);
    const std::vector<beyond::ScriptedPress> taps{
        press_at(Key::kLeft, 1, 9, keys), press_at(Key::kSweep, 10, 11, keys), press_at(Key::kSweep, 32, 33, keys),
        press_at(Key::kStone, 50, 51, keys), press_at(Key::kStone, 60, 61, keys),
        press_at(Key::kUse, 90, 100, keys), press_at(Key::kRoll, 110, 111, keys)};
    if (keys) devices.add_keys(taps);
    else devices.controllers.add_script(taps);

    reclaim::Rules rules;
    rules.start_heath();
    reclaim::Hand hand;
    int strokes = 0, stones = 0;
    for (int step = 0; step < 115; step++) {
        devices.begin_step(step);
        if (step >= 90 && step < 100) rules.near.act = reclaim::Act::kListen;
        const reclaim::Input input = hand.read(devices, rules);
        if (step == 6) check(input.x == -1 && input.y == 0, "walk to the left");
        check(input.hold == (step >= 90 && step < 100), "hold for ten steps");
        check(input.act == (step == 90), "act only once");
        check(input.roll == (step == 110), "roll on the tap");
        rules.step(1.0 / 60, input);
        for (const reclaim::Event& event : rules.events) {
            if (event.kind == reclaim::Event::kSweeps) {
                check(step == (strokes == 0 ? 10 : 36), "sweep at once or as soon as the last stroke allows");
                strokes++;
            }
            if (event.kind == reclaim::Event::kThrows) {
                check(step == 50, "throw on the tap");
                stones++;
            }
        }
        rules.events.clear();
    }
    check(strokes == 2, "keep a tap four steps early");
    check(stones == 1, "forget a tap more than six steps early");
    devices.stop();
}

void round_the_stick() {
    using namespace reclaim;
    using beyond::check;
    beyond::Input devices;
    devices.start(false);
    auto& pad = devices.controllers;
    pad.add_script({press_at(Key::kLeft, 0, 1)});
    devices.begin_step(0);  // take up the controller
    Hand hand;
    Rules game;
    game.start_home();
    game.cut = {};
    const Point start{game.hero.x, game.hero.y};
    int step = 0;
    const auto push = [&](double x, double y) {
        pad.push_sticks({{0, 0, x, step + 2}, {0, 1, y, step + 2}});
        devices.begin_step(++step);
        const auto input = hand.read(devices, game);
        const auto map = stick(pad, 0);
        check(length(map.x - input.x, map.y - input.y) < 1e-12, "walk and pan the map the same way");
        game.hero.x = start.x, game.hero.y = start.y;
        game.events.clear();
        game.step(1.0 / 60, input);
        return Point{game.hero.x - start.x, game.hero.y - start.y};
    };
    push(0, 0);
    double worst = 0;
    for (double radius : {0.19, 0.25, 0.5, 0.75, 0.95, 1.0}) {
        for (int i = 0; i < 720; i++) {
            const double angle = i * kTau / 720;
            const Point way = push(radius * std::cos(angle), radius * std::sin(angle));
            const double speed = 60 * length(way.x, way.y);
            check(std::abs(speed - lerp(30, 98, std::min(1.0, (radius - 0.18) / 0.78))) < 1e-8, "one speed all round");
            worst = std::max(worst, std::abs(turn(angle, std::atan2(way.y, way.x))) * 360 / kTau);
        }
    }
    printf("4320 directions and strengths, largest error %.9g degrees\n", worst);
    check(worst < 1e-6, "her feet follow the thumb");
    for (int percent = 0; percent <= 100; percent++) {
        const Point way = push(percent / 100.0, 0);
        const double speed = 60 * way.x;
        const double expected = percent <= 18 ? 0 : lerp(30, 98, std::min(1.0, (percent - 18) / 78.0));
        check(std::abs(speed - expected) < 1e-8, "speed rises from a walk to full pace");
        if (percent % 10 == 0 || percent == 18 || percent == 19 || percent == 96)
            printf("%3d%%   %5.2f pixels per second\n", percent, speed);
    }
    devices.stop();
}

void beside_somebody() {
    using namespace reclaim;
    using beyond::check;
    beyond::Input devices;
    devices.start(false);
    devices.controllers.add_script({press_at(Key::kLeft, 0, 2), press_at(Key::kUse, 4, 5), press_at(Key::kUse, 6, 7),
        press_at(Key::kUse, 8, 9), press_at(Key::kRoll, 10, 11), press_at(Key::kBack, 12, 13), press_at(Key::kUse, 14, 15)});
    Hand hand;
    State state;
    state.wolves.emplace_back();
    auto& wolf = state.wolves.back();
    wolf.hp = 4;
    for (int step = 0; step < 16; step++) {
        devices.begin_step(step);
        if (step == 6) state.near.act = Act::kTalk;
        if (step == 8) wolf.state = Beast::kChase;
        if (step == 10) state.near.act = Act::kOpen;
        if (step == 12) state.panel.kind = Panel::kResting;
        const auto input = hand.read(devices, state);
        if (step == 4) check(input.act && !input.roll, "use in the open never dodges");
        if (step == 6) check(input.act && !input.roll, "talk in peace");
        if (step == 8) check(input.act && !input.roll && input.hold, "use still talks during a hunt");
        if (step == 10) check(input.roll && !input.act, "dodge even at a door");
        if (step == 12) check(input.back && !input.sweep, "leave a panel without striking");
        if (step == 14) check(input.act && !input.roll, "choose in a panel");
    }
    devices.stop();
}

void running(bool keys) {
    using namespace reclaim;
    using beyond::check;
    beyond::Input devices;
    devices.start(false);
    if (keys) devices.add_keys({press_at(Key::kRun, 1, 32, keys), press_at(Key::kRight, 1, 28, keys), press_at(Key::kUp, 28, 40, keys),
        press_at(Key::kSweep, 33, 34, keys), press_at(Key::kRoll, 34, 35, keys)});
    else {
        devices.controllers.add_script({press_at(Key::kUse, 0, 1), press_at(Key::kRun, 1, 32),
            press_at(Key::kSweep, 33, 34), press_at(Key::kRoll, 34, 35)});
        devices.controllers.push_sticks({{1, 0, 1, 28}, {28, 1, -1, 40}});
    }
    Rules state;
    state.start_home();
    state.cut = {};
    Hand hand;
    double last = 98;
    for (int step = 0; step <= 34; step++) {
        devices.begin_step(step);
        const auto press = hand.read(devices, state);
        check(press.run == (step > 0 && step < 32), "run only while held");
        const auto start = state.hero;
        state.step(1.0 / 60, press);
        const auto& h = state.hero;
        const double pace = length(h.x - start.x, h.y - start.y) * 60;
        if (step > 0 && step <= 27) {
            check(pace >= last - 1e-8 && pace - last < 4, "run builds without a jump");
            last = pace;
        }
        if (step == 27) check(std::abs(pace - 150) < 1e-8, "run reaches 150");
        if (step == 28) check(h.y < start.y && h.x > start.x, "a run curves into a turn");
        if (step == 32) check(h.x == start.x && std::abs(pace - 98) < 1e-8, "release during turn walks straight away");
        if (step == 34) check(start.sweep > 0 && h.roll > 0 && h.y < start.y, "dodge moves on the press during a sweep");
    }
    state.cut.kind = Cut::kFade, state.cut.then = Cut::kToHeath, state.cut.t = 0.6;
    state.step(1. / 60, {});
    check(!state.is_home() && state.signs.run == 0 && state.signs.dodge == 0, "remember both moves from the yard");
    devices.stop();
}

void first_signs() {
    using namespace reclaim;
    using beyond::check;
    Rules state;
    state.start_heath();
    const auto step = [&](Input in = {}) { state.step(1. / 60, in); };
    step();
    check(state.signs.run < 0 && state.signs.dodge < 0, "no lesson on arrival");
    step({-1, 0});
    check(state.signs.run < 0, "no run towards the edge");
    for (int i = 0; i < 50 && state.signs.run < 0; ++i) step({1, 0});
    check(state.signs.run > 0 && state.signs.dodge < 0, "offer a run on the open way");
    Rules waited = state;
    for (int i = 0; i < 240; ++i) waited.step(1. / 60, {});
    waited.step(1. / 60, {1, 0});
    check(waited.signs.run == 0, "even an unanswered sign comes only once");
    Input run;
    run.run = true;
    step(run);
    check(state.signs.run == 0, "the first press removes the sign");
    state.clock = 0.75;
    auto& hill = state.wolves.front();
    hill.x = state.hero.x + 45, hill.y = state.hero.y;
    hill.state = Beast::kSleep, hill.suspects = 1;
    step();
    check(hill.rising > 0 && state.signs.dodge > 0, "offer a dodge as the hill gets up");
    Input dodge;
    dodge.roll = true;
    step(dodge);
    check(state.signs.dodge == 0, "a dodge dismisses its sign");
    for (int i = 0; i < 60; ++i) step({1, 0});
    check(state.signs.run == 0 && state.signs.dodge == 0, "neither sign returns");
}

void early_dodge() {
    using namespace reclaim;
    beyond::Input devices;
    devices.start(false);
    devices.controllers.add_script({press_at(Key::kLeft, 0, 1), press_at(Key::kRoll, 1, 2)});
    devices.begin_step(0);
    devices.controllers.push_sticks({{1, 0, 1, 2}, {2, 1, -1, 10}});
    Rules state;
    state.start_home();
    state.cut = {};
    state.hero.cool[kRoll] = 6.5 / 60;
    Hand hand;
    for (int step = 1; step <= 8; step++) {
        devices.begin_step(step);
        const Input press = hand.read(devices, state);
        const auto from = state.hero;
        state.step(1.0 / 60, press);
        beyond::check(press.roll == (step == 7), "keep six steps, answer once");
        if (step == 1) beyond::check(state.signs.dodge == 0, "even an early tap counts on its own step");
        if (step == 7) beyond::check(state.hero.x > from.x && state.hero.y == from.y, "keep the thumb direction of the tap");
    }
    devices.stop();
}

void during_contact() {
    using namespace reclaim;
    beyond::Input devices;
    devices.start(false);
    devices.add_keys({press_at(Key::kSweep, 1, 2, true), press_at(Key::kRoll, 13, 14, true), press_at(Key::kStone, 22, 23, true)});
    Hand hand;
    Rules state;
    state.start_heath();
    for (int step = 0; step < 28; step++) {
        devices.begin_step(step);
        if (step == 1) state.hero.hit_stop = 0.13;
        if (step == 13) state.hero.hit_stop = 0.10;
        if (step == 22) state.hero.stumble = 4.0 / 60;
        const Input in = hand.read(devices, state);
        beyond::check(in.sweep == (step == 9), "keep the tap throughout a hit");
        beyond::check(in.roll == (step == 13), "a dodge can end the pause");
        beyond::check(in.stone == (step == 25), "throw as soon as she can stand");
        state.step(1.0 / 60, in);
        if (step == 13) {
            beyond::check(state.hero.roll > 0 && !state.hero.hit_stop, "the dodge starts during the pause");
            state.start_heath();
        }
    }
    devices.stop();
}

void try_a_piece() {
    using namespace reclaim;
    using beyond::check;
    Rules state;
    state.start_heath(true);
    state.panel.kind = Panel::kBind;
    state.panel.rows = {Panel::kWindRow};
    state.have[kWind] = true;
    state.on[kWind] = kSweep;
    Meadow meadow;
    const auto step = [&](Input in) {
        state.events.clear();
        state.step(1. / 60, in);
        meadow.step(state, in);
    };
    const auto start = state.hero;
    Input move;
    move.sweep = true;
    step(move);
    check(meadow.shown(state).gusts.size() == 1 && state.gusts.empty(), "the sweep flies only in the meadow");
    move = {};
    move.roll = true;
    step(move);
    step({});
    check(meadow.shown(state).hero.flies && !state.hero.flies, "glide as soon as the choice changes");
    step(move);
    check(meadow.age() == 1, "press again to repeat");
    move = {};
    move.act = true;
    step(move);
    check(&meadow.shown(state) == &state && state.has(kWind, kRoll) && !state.panel.open(), "keep the skill");
    check(state.hero.x == start.x && state.hero.y == start.y && state.hero.cool[kRoll] == 0, "no step or wait spent on the roll");
}

}  // namespace

int main() {
    play(false);
    play(true);
    round_the_stick();
    beside_somebody();
    running(false);
    running(true);
    first_signs();
    early_dodge();
    during_contact();
    try_a_piece();
    return beyond::result();
}
