// Feed the engine's controller and keyboard the same taps, without a display.
#include "game/play/hand.h"
#include "game/play/meadow.h"
#include "game/rules/rules.h"
#include "system_checks.h"

namespace {

void play(bool keys) {
    using beyond::check;
    beyond::Input devices;
    devices.start(false);
    devices.controllers.choose(beyond::ControllerFamily::kAutomatic, true);
    if (keys) {
        devices.add_keys({{1, 'A', 9}, {10, 'J', 11}, {32, 'J', 33}, {50, 'K', 51}, {60, 'K', 61}, {90, 'E', 100}, {110, 32, 111}});
    } else {
        devices.controllers.add_script({{1, 14, 9}, {10, 1, 11}, {32, 1, 33}, {50, 2, 51}, {60, 2, 61}, {90, 0, 100}, {110, 5, 111}});
    }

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

void beside_somebody() {
    using namespace reclaim;
    using beyond::check;
    beyond::Input devices;
    devices.start(false);
    devices.controllers.add_script({{0, 14, 2}, {4, 0, 5}, {6, 0, 7}, {8, 0, 9}, {10, 5, 11}, {12, 1, 13}, {14, 0, 15}});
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
        if (step == 4) check(input.roll && !input.act, "roll in the open");
        if (step == 6) check(input.act && !input.roll, "talk in peace");
        if (step == 8) check(input.roll && !input.act && !input.hold, "escape instead of talking");
        if (step == 10) check(input.roll && !input.act, "the shoulder rolls even at a door");
        if (step == 12) check(input.back && !input.sweep, "leave a panel without striking");
        if (step == 14) check(input.act && !input.roll, "choose in a panel");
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
    beside_somebody();
    try_a_piece();
    return beyond::result();
}
