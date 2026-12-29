#include "game/play/journey.h"

#include <cstdio>

#include "game/play/hand.h"
#include "game/tests/garden.h"

namespace reclaim {

namespace {

// Leave after six seconds, run by the fire, or lose one step to a twitch.
bool evening(Garden& g, EveningRun visit) {
    if (!g.wait(2, [&] { return g.hearth_lit; })) return false;
    if (visit == EveningRun::kRun) {
        for (int i = 0; i < 13 * 60 && !g.cut.on(); i++) {
            Input run;
            run.x = i / 60 % 2 ? 1 : -1;
            g.press(run);
            if (g.wrap || !g.hero.moves) return false;
        }
        const auto& her = g.people.front();
        if (!g.cut.on() || length(her.x - kHouse.hearth.x, her.y - kHouse.hearth.y) > 20 || her.dir != g.wind.a) return false;
    } else {
        if (visit == EveningRun::kTwitch) {
            if (!g.wait(8, [&] { return g.wrap >= 0.5; })) return false;
            const double before = g.wrap;
            g.press(g.to(g.hero.x + 10, g.hero.y));
            if (!g.hero.moves || g.wrap <= 0 || g.wrap >= before) return false;
            if (!g.wait(2, [&] { return !g.wrap; })) return false;
        }
        if (!g.wait(8, [&] { return g.wrap == 1; })) return false;
        g.run(visit == EveningRun::kTwitch ? 1.2 : 6);
        if (g.wrap != 1 || g.cut.on()) return false;
        g.press(g.to(g.hero.x + 10, g.hero.y));
        if (!g.hero.moves || g.wrap >= 1 || g.cut.on()) return false;
        g.run(0.7, g.to(g.hero.x + 10, g.hero.y));
        if (!g.wait(2, [&] { return g.cut.on(); }) || g.wrap) return false;
    }
    if (!g.wait(10, [&] { return g.autumn && !g.cut.on(); })) return false;
    if (visit == EveningRun::kMorning) {  // long enough to hear what is gone
        g.run(8);
        if (!g.walk(420, 279) || !g.walk(600, 296)) return false;  // on the path, through all the leaves that nobody has swept
        g.run(1.5);
    }
    return true;
}

// Wait for her to speak. First stand low enough that the words must go above us.
bool yard(Garden& g, EveningRun visit) {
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
    if (!evening(g, visit)) return false;
    if (visit != EveningRun::kAll) {
        g.run(1);
        return true;
    }
    g.walk(kHouse.bench.x + 8, kHouse.bench.y + 22);
    g.act();
    if (!g.hero.jar) return false;
    g.walk(750, 300);
    return g.wait(6, [&] { return !g.is_home() && !g.cut.on(); });
}

// Over earth, grass, a ford and sand: slowly, then at her usual pace.
bool grounds(Garden& g) {
    g.start_heath(true);
    g.wolves.clear();  // nobody comes in between
    g.put_near(1010, 372);
    const auto goes = [&](double x, double y, double push) {
        Line path = g.way(x, y, false);
        for (int i = 0; i < 30 * 60 && !path.empty(); i++) {
            if (length(g.hero.x - x, g.hero.y - y) < 5) return true;
            while (path.size() > 1 && length(path.back().x - g.hero.x, path.back().y - g.hero.y) < 7) path.pop_back();
            Input in = g.to(path.back().x, path.back().y);
            in.x *= push, in.y *= push;
            g.press(in);
        }
        return false;
    };
    g.run(2);
    if (!goes(1100, 356, 0.45) || !goes(1010, 372, 1) || !goes(1096, 468, 1) || !goes(1196, 468, 1) || !goes(1290, 650, 1) || !goes(1400, 760, 1) || !goes(1440, 860, 0.45) || !goes(1560, 860, 1)) return false;
    g.run(2);
    return true;
}

// A stick can point anywhere. Keys can only point eight ways.
void press(beyond::Input& devices, bool keys, Input in) {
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
        pad.hold_script_button(0, beyond::Controllers::kFirstButton + beyond::kLowerButton, in.hold);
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

bool journey(beyond::Input& devices, bool keys, int seed, const Picture& picture, int hold_skill, EveningRun visit) {
    Garden g(seed);
    Hand hand;
    if (!keys) devices.controllers.add_script({}, beyond::ControllerKind::kXbox);
    int steps = 0;
    bool ok = true;
    const auto step = [&](Input in) {
        press(devices, keys, in);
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
    if (visit == EveningRun::kGrounds) return reached(grounds(g), "grounds");
    if (visit != EveningRun::kAll) return reached(yard(g, visit), "autumn");
    return reached(yard(g, visit), "heath") && reached(g.stone(), "wind") && reached(g.isle(), "root") &&
           reached(g.lake(), "asleep") && reached(g.stay(), "end and back");
}

}  // namespace reclaim
