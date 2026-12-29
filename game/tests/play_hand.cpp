// Feed the engine's controller and keyboard the same taps, without a display.
#include "game/play/hand.h"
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
        devices.controllers.add_script({{1, 14, 9}, {10, 2, 11}, {32, 2, 33}, {50, 5, 51}, {60, 5, 61}, {90, 0, 100}, {110, 1, 111}});
    }

    reclaim::Rules rules;
    rules.start_heath();
    reclaim::Hand hand;
    int strokes = 0, stones = 0;
    for (int step = 0; step < 115; step++) {
        devices.begin_step(step);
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

}  // namespace

int main() {
    play(false);
    play(true);
    return beyond::result();
}
