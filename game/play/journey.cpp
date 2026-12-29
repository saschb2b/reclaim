#include "game/play/journey.h"

#include <cstdio>

#include "game/play/hand.h"
#include "game/tests/garden.h"

namespace reclaim {

namespace {

// Wait for her to speak. First stand low enough that the words must go above us.
bool yard(Garden& g) {
    g.start_home();
    g.settle();
    g.walk(366, 409);
    g.run(3.2);
    for (const Point& leaf : kLeaves) {
        g.walk(leaf.x + 22, leaf.y);
        g.aim(leaf, &Input::sweep);
        g.run(0.5);
    }
    if (g.story.at < 1 || !g.wait(20, [&] { return g.people.front().inside; })) return false;
    g.walk(399, 218);
    g.act();
    g.settle();
    if (g.story.at != 4) return false;
    g.walk(kHouse.step.x + 6, kHouse.step.y + 14);
    g.run(0.5);
    g.wait(6, [&] { return !g.saying.there(); });
    g.run(1);
    g.run(1.2, button(&Input::hold));
    if (!g.wait(6, [&] { return g.story.at == 6; })) return false;
    g.walk(kHouse.hearth.x - 82, kHouse.hearth.y + 24);
    g.wait(6, [&] { return !g.saying.there(); });
    g.run(2.2);
    g.aim(kHouse.hearth, &Input::ember);
    if (!g.wait(14, [&] { return g.autumn && !g.cut.on(); })) return false;
    g.walk(kHouse.bench.x + 8, kHouse.bench.y + 22);
    g.act();
    if (!g.hero.jar) return false;
    g.walk(750, 300);
    return g.wait(6, [&] { return !g.is_home() && !g.cut.on(); });
}

// A stick can point anywhere. Keys can only point eight ways.
void press(beyond::Input& devices, bool keys, Input in, bool held) {
    auto& pad = devices.controllers;
    auto& board = devices.keyboard;
    if (keys) {
        const double threshold = 0.4142 * std::max(std::abs(in.x), std::abs(in.y));
        board.set('A', in.x < -threshold);
        board.set('D', in.x > threshold);
        board.set('W', in.y < -threshold);
        board.set('S', in.y > threshold);
        board.set('E', in.hold);
    } else {
        if (held != in.hold) {
            if (in.hold) pad.add_script({{0, 0, 1000000}}, beyond::ControllerKind::kXbox);
            else pad.add_script({}, beyond::ControllerKind::kXbox);
        }
        pad.set_dead_zone(0, 0);
        pad.push_sticks({{0, 0, in.x, 1000000}, {0, 1, in.y, 1000000}});
    }
    const auto tap = [&](int place, int key) {
        if (keys) board.tap(key);
        else pad.tap(0, beyond::Controllers::kFirstButton + place);
    };
    if (in.act) tap(0, 'E');
    if (in.sweep) tap(1, 'J');
    if (in.stone) tap(2, 'K');
    if (in.ember) tap(3, 'I');
    if (in.roll) tap(5, 32);
    if (in.down) tap(13, 40);
    if (in.right) tap(15, 39);
}

}  // namespace

bool journey(beyond::Input& devices, bool keys, int seed, const Picture& picture, int hold_skill) {
    Garden g(seed);
    Hand hand;
    if (!keys) devices.controllers.add_script({}, beyond::ControllerKind::kXbox);
    int steps = 0;
    bool held = false, ok = true;
    const auto step = [&](Input in) {
        press(devices, keys, in, held);
        held = in.hold;
        devices.begin_step(steps);
        const Input buttons = hand.read(devices, g);
        g.events.clear();
        g.step(1.0 / 60, buttons);
        if (picture && ok) ok = picture(g, buttons, steps);
        steps++;
    };
    g.drive = [&](Input in) {
        if (g.panel.open()) step({});  // let the cross or stick come back to the middle
        if (g.panel.kind == Panel::kBind && in.right) {
            const Piece piece = choosing(g.panel);
            constexpr bool Input::*moves[] = {&Input::sweep, &Input::stone, &Input::ember, &Input::roll};
            for (int i = 0; i < kSkills; i++) {
                step(button(moves[i]));
                if (choosing(g.panel) != piece || g.on[piece] != i) ok = false;
                for (int frame = 1; frame < hold_skill; frame++) step({});
            }
            return;
        }
        step(in);
    };
    const auto reached = [&](bool passed, const char* place) {
        printf("%s %d %s %s at step %d, %.0f %.0f, story %d, garden %d, falls %d\n", keys ? "keys" : "pad", seed,
               place, passed ? "yes" : "no", steps, g.hero.x, g.hero.y, g.story.at, g.garden, g.notes.fell);
        return ok && passed;
    };
    return reached(yard(g), "heath") && reached(g.stone(), "wind") && reached(g.isle(), "root") &&
           reached(g.lake(), "asleep") && reached(g.stay(), "end and back");
}

}  // namespace reclaim
