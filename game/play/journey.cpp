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
    // Into the house and a while by the fire
    const Point door = Indoors::door(1), within = Indoors::at(50, -20);
    g.walk(door.x, door.y);
    g.walk(within.x, within.y);
    if (!g.wait(4, [&] { return g.story.at == 3; })) return false;
    if (!g.wait(10, [&] { return g.cut.on(); })) return false;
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

// Two strokes into the air, one wolf until it falls apart, and the old one: soft while it is stuck, and like stone when it is not. It is staged: nobody walks far.
// It watches and does not count: she strikes when somebody is near enough, and she goes on when the blade has got there.
bool blows(Garden& g) {
    constexpr double kNear = 38, kNearOld = 60, kBetween = 0.45, kPatience = 30;  // seconds from one blow to the next, and until the script gives up
    g.start_heath(true);
    const Beast one = g.wolves.front();
    g.wolves.clear();
    g.put_near(1010, 372);
    g.run(1.2);
    int hits = 0, dull = 0, last = 0, landed = 0;
    Beast::State stays = Beast::kUnder;
    const auto press = [&](const Input& in) {
        if (!g.old.empty() && last < 2) g.old.front().state = stays, g.old.front().t = 0;  // It waits until she is through with it.
        g.press(in);
        for (const Event& event : g.events) {
            hits += event.kind == Event::kHit, dull += event.kind == Event::kDull, last += event.kind == Event::kYelp || event.kind == Event::kTires;
            landed += event.blade;
        }
    };
    const auto strike = [&](double x, double y) {
        const int before = landed;
        Input in = g.to(x, y);
        in.sweep = true;
        press(in);
        const auto is_on_its_way = [&] { return landed == before && g.hero.sweep > 0; };
        if (g.hero.sweep <= 0) return false;
        for (int i = 0; i < kPatience * 60 && is_on_its_way(); i++) press({});
        const bool has_hit = landed > before;
        for (int i = 0; i < kBetween * 60 || g.hero.cool[kSweep] > 0; i++) press({});
        return has_hit;
    };
    const auto fight = [&](const std::vector<Beast>& foes, const auto& stop) {
        for (int i = 0; i < kPatience * 60 && !stop(); i++) {
            const Beast& foe = foes.front();
            if (length(foe.x - g.hero.x, foe.y - g.hero.y) >= (foe.kind == Beast::kOld ? kNearOld : kNear)) press({});
            else if (!strike(foe.x, foe.y)) return false;
        }
        return stop();
    };
    for (int k = 0; k < 2; k++) if (strike(g.hero.x + 10, g.hero.y)) return false;  // Nobody is there.
    g.wolves.push_back(one);
    Beast& wolf = g.wolves.front();
    wolf.x = g.hero.x + 110, wolf.y = g.hero.y + 4, wolf.state = Beast::kChase, wolf.t = 0, wolf.has_aim = true, wolf.aim = wolf.post = {g.hero.x, g.hero.y}, wolf.suspects = 1, wolf.fresh = 0;
    if (!fight(g.wolves, [&] { return last > 0; })) return false;
    g.run(1.8);
    g.wake_old();
    Beast& old = g.old.front();
    old.x = g.hero.x - 48, old.y = g.hero.y + 20, old.under = false, old.hp = 3, old.has_aim = false;
    const int before = hits;
    stays = Beast::kStuck;
    if (!fight(g.old, [&] { return hits == before + 2; }) || dull) return false;
    stays = Beast::kMouth;
    if (!fight(g.old, [&] { return dull == 2; }) || hits != before + 2) return false;
    stays = Beast::kStuck;
    if (!fight(g.old, [&] { return last > 1; })) return false;
    g.run(2);
    return true;
}

// At dusk beside the fire, until the sixth hill has passed and everybody goes to bed.
bool hills(Garden& g) {
    g.start_heath();
    g.clock = 0.51;
    g.put(300, 848);
    g.run(44);
    return g.passed == 6;
}

// By day against the wind along the road, past the pack in its beds, until one hears the sixth hill. Then it gets calm, the wind turns, and it has her in the nose.
bool snores(Garden& g) {
    g.start_heath();
    g.clock = 0.3;
    g.wind.a = kPi, g.wind.strong = 0.85, g.wind.phase = Wind::kBlows, g.wind.t = 0, g.wind.next = 1e9;
    const Beast& one = g.wolves[kSnorer];
    g.put_near(one.x - 420, one.y + 50);
    g.run(3);
    for (int i = 0; i < 20 * 60 && length(one.x - g.hero.x, one.y - g.hero.y) > 90; i++) {
        Line path = g.way(one.x, one.y, false);
        while (path.size() > 1 && length(path.back().x - g.hero.x, path.back().y - g.hero.y) < 7) path.pop_back();
        if (path.empty()) return false;
        Input in = g.to(path.back().x, path.back().y);
        in.x *= 0.45, in.y *= 0.45;
        g.press(in);
        if (one.state != Beast::kSleep) return false;
    }
    g.run(4);
    if (one.state != Beast::kSleep) return false;
    g.wind.next = g.wind.t, g.wind.to = std::atan2(one.y - g.hero.y, one.x - g.hero.x);
    if (!g.wait(20, [&] { return one.state != Beast::kSleep; })) return false;
    g.run(1.5);
    return true;
}

// At night in the old channel, beside the bridge. The pair of the road walks over it. Then a step on the dry mud: one stops, and sand falls. She stands still and it goes on.
// The next time she walks on, and it jumps down to her.
bool below(Garden& g) {
    g.start_heath();
    g.clock = 0.66;
    g.wind.a = kPi, g.wind.strong = 0.6, g.wind.phase = Wind::kBlows, g.wind.t = 0, g.wind.next = 1e9;
    g.place_pack();
    g.put_near(654, 686);
    const auto is_over = [&] { return std::any_of(g.wolves.begin(), g.wolves.end(), [&](const Beast& w) { return g.land.bridge_at(w.x, w.y) == kPassage; }); };
    const auto does = [&](Beast::State what) { return std::any_of(g.wolves.begin(), g.wolves.end(), [&](const Beast& w) { return w.state == what; }); };
    const auto steps_until = [&](double most, auto stops) {
        for (int i = 0; i < most * 60; i++) {
            if (stops()) return true;
            const bool back = i / 40 % 2;
            g.press(back ? g.to(654, 686) : g.to(672, 704));
        }
        return false;
    };
    double empty = 0;
    const auto is_gone = [&] { return (empty = is_over() ? 0 : empty + 1. / 60) > 1.2; };  // both of them
    for (int twice = 0; twice < 2; twice++) if (!g.wait(25, is_gone) || !g.wait(25, is_over)) return false;
    if (!g.wait(25, is_gone)) return false;
    if (!g.wait(25, is_over) || !steps_until(4, [&] { return does(Beast::kOver); })) return false;
    if (!g.wait(10, [&] { return !does(Beast::kOver); }) || !g.wait(25, [&] { return !is_over(); })) return false;
    if (!g.wait(25, is_over) || !steps_until(6, [&] { return does(Beast::kDrops); })) return false;
    g.run(2.5);
    return true;
}

// At dusk from the fork down into the old channel. Three of the six walk over her. Then up on the other side, and by the road over the bridge towards the others.
bool dusk(Garden& g) {
    g.start_heath();
    g.clock = 0.53;
    g.wind.a = 0, g.wind.strong = 0.6, g.wind.phase = Wind::kBlows, g.wind.t = 0, g.wind.next = 1e9;
    g.place_pack();
    g.put_near(588, 684);
    const auto goes = [&](const Line& way) {
        for (const Point& to : way) {
            int i = 0;
            for (; i < 12 * 60 && length(g.hero.x - to.x, g.hero.y - to.y) > 6; i++) g.press(g.to(to.x, to.y));
            if (i == 12 * 60) return false;
        }
        return true;
    };
    if (!goes({{628, 722}, {682, 756}, {722, 758}, {734, 738}, {698, 726}, {664, 706}, {650, 686}})) return false;
    uint32_t over = 0;
    const auto passed = [&] {
        for (const Beast& w : g.wolves) if (g.land.bridge_at(w.x, w.y) == kPassage) over |= 1u << w.k;
        int many = 0;
        for (uint32_t left = over; left; left &= left - 1) many++;
        return many;
    };
    if (!g.wait(40, [&] { return passed() >= 3; })) return false;
    if (!goes({{664, 706}, {698, 726}, {734, 738}, {740, 690}, {740, 580}, {668, 624}, {628, 652}, {588, 684}})) return false;
    g.run(2);
    return g.hero.hp == kHearts;
}

// From the straw over bare earth, where nobody hears her, into the heather. There at her usual pace and back running.
bool dry(Garden& g) {
    constexpr double kLine = 640, kStraw = 640, kHeather = 1400;
    g.start_heath();
    g.wolves.clear();  // nobody comes in between
    g.wind.strong = 0.35, g.wind.next = 1e9;
    g.put_near(kStraw, kLine);
    const auto goes = [&](double x, bool runs) {
        for (int i = 0; i < 20 * 60 && length(x - g.hero.x, kLine - g.hero.y) > 5; i++) {
            Input in = g.to(x, kLine);
            in.run = runs;
            g.press(in);
        }
        return length(x - g.hero.x, kLine - g.hero.y) <= 5;
    };
    g.run(1.5);
    if (!goes(kHeather, false)) return false;
    g.run(1.5);
    if (!goes(kStraw, true)) return false;
    g.run(1.5);
    return true;
}

// Over earth, grass, a ford and sand: slowly, at her usual pace, and running.
bool grounds(Garden& g) {
    g.start_heath(true);
    g.wolves.clear();  // nobody comes in between
    g.put_near(1010, 372);
    const auto goes = [&](double x, double y, double push, bool runs = false) {
        Line path = g.way(x, y, false);
        for (int i = 0; i < 30 * 60 && !path.empty(); i++) {
            if (length(g.hero.x - x, g.hero.y - y) < 5) return true;
            while (path.size() > 1 && length(path.back().x - g.hero.x, path.back().y - g.hero.y) < 7) path.pop_back();
            Input in = g.to(path.back().x, path.back().y);
            in.x *= push, in.y *= push, in.run = runs;
            g.press(in);
        }
        return false;
    };
    g.run(2);
    if (!goes(1100, 356, 0.45) || !goes(1010, 372, 1) || !goes(1100, 356, 1, true) || !goes(1096, 468, 1) || !goes(1196, 468, 1, true) || !goes(1290, 650, 1) || !goes(1400, 760, 1) || !goes(1440, 860, 0.45) || !goes(1560, 860, 1) || !goes(1440, 860, 1, true)) return false;
    g.run(2);
    return true;
}

}  // namespace

// A stick can point anywhere. Keys can only point eight ways.
void press(beyond::Input& devices, bool keys, Input in) {
    auto& pad = devices.controllers;
    auto& board = devices.keyboard;
    const auto set = [&](Key key, bool held) {
        if (keys) board.set(binding(key).script_key(), held);
        else pad.hold_script_button(0, beyond::Controllers::kFirstButton + binding(key).pad, held);
    };
    if (keys) {
        const double threshold = 0.4142 * std::max(std::abs(in.x), std::abs(in.y));
        set(Key::kLeft, in.x < -threshold);
        set(Key::kRight, in.x > threshold);
        set(Key::kUp, in.y < -threshold);
        set(Key::kDown, in.y > threshold);
    } else pad.push_sticks({{0, 0, in.x, 1000000}, {0, 1, in.y, 1000000}});
    set(Key::kUse, in.hold);
    set(Key::kRun, in.run);
    set(Key::kRoll, in.skip);
    const auto tap = [&](Key key) {
        if (keys) board.tap(binding(key).key);
        else pad.tap(0, beyond::Controllers::kFirstButton + binding(key).pad);
    };
    if (in.act) tap(Key::kUse);
    if (in.sweep) tap(Key::kSweep);
    if (in.stone) tap(Key::kStone);
    if (in.ember) tap(Key::kEmber);
    if (in.roll) tap(Key::kRoll);
    if (in.up) tap(Key::kUp);
    if (in.down) tap(Key::kDown);
    if (in.right) tap(Key::kRight);
}

static void take_pad(beyond::Input& devices) {
    devices.controllers.add_script({}, beyond::ControllerKind::kXbox);
    // Take up the pad as on the title. Measure in play, after the device change.
    devices.controllers.tap(0, beyond::Controllers::kFirstButton + binding(Key::kUse).pad);
    devices.begin_step(0);
    devices.begin_step(1);
}

// Two dodges, a hard reversal, a flick in mid-run, four taps at rest and a right angle.
bool turns(beyond::Input& devices, Rules& state, const Picture& picture) {
    take_pad(devices);
    Hand hand;
    for (int step = 0; step < 600; ++step) {
        Input aim;
        if (step >= 24 && step < 200) aim.x = 1;
        else if (step >= 200 && step < 378) aim.x = step == 260 || step == 261 ? 1 : -1;
        else if (step >= 432 && step < 480 && step % 12 < 2) aim.x = step / 12 % 2 ? -1 : 1;
        else if (step >= 480 && step < 528) aim.x = 1;
        else if (step >= 528 && step < 564) aim.y = -1;
        aim.run = aim.x || aim.y;
        aim.roll = step == 132 || step == 314;
        press(devices, false, aim);
        devices.begin_step(step + 2);
        const Input input = hand.read(devices, state);
        state.events.clear();
        state.step(1. / 60, input);
        if (!picture(state, input, step)) return false;
    }
    return true;
}

// A real press and release for each move, including a press in the open that must do nothing.
bool run_to_fenna(beyond::Input& devices, Rules& state, const Picture& picture) {
    constexpr int start = 40, dodge = 148;
    take_pad(devices);
    Hand hand;
    int strike = -1, stop = -1;
    bool struck = false, spoke = false;
    for (int step = 0; step < 500; ++step) {
        const Hero& h = state.hero;
        const Person& fenna = state.people[1];
        const double dx = fenna.x - h.x, dy = fenna.y - h.y, far = length(dx, dy);
        Input press_now;
        if (step >= start && stop < 0) {
            if (far < 24 && struck) stop = step;
            else if (step < dodge) press_now.x = 1;
            else press_now.x = dx / far, press_now.y = dy / far;
        }
        press_now.run = step >= start && step <= dodge;
        press_now.roll = step == dodge;
        press_now.act = step == 12 || (stop >= 0 && step == stop + 38);
        if (step > dodge && strike < 0 && h.roll > 0 && h.roll <= 4.0 / 60) strike = step, press_now.sweep = true;
        press(devices, false, press_now);
        devices.begin_step(step + 2);
        const Input buttons = hand.read(devices, state);
        const Point before{h.x, h.y};
        const bool free = h.roll <= 0;
        state.events.clear();
        state.step(1.0 / 60, buttons);
        const double gone = length(h.x - before.x, h.y - before.y);
        if (buttons.roll != press_now.roll || buttons.act != press_now.act) return false;
        if (step == start && (!h.moves || h.run <= 0 || !gone)) return false;
        if (step == dodge && (!h.roll || !gone)) return false;
        if (buttons.sweep) {
            if (struck || strike < 0 || step - strike > 6 || !free || h.sweep <= 0) return false;
            struck = true;
            printf("sweep pressed %d, first free step %d, wait %d steps\n", strike, step, step - strike);
        }
        if (step == 12 && (h.roll > 0 || gone > 0)) return false;
        if (stop >= 0 && press_now.act) {
            spoke = state.saying.there() && state.saying.who == 1 && h.roll <= 0;
            if (!spoke) return false;
        }
        if (step % 60 == 0 || press_now.roll || press_now.act || step == start || step == stop)
            printf("step %d at %.1f %.1f moved %.3f run %.2f dodge %.2f talk %d\n", step, h.x, h.y, gone, h.run, h.roll, spoke);
        if (picture && !picture(state, press_now, step)) return false;
        if (spoke && step >= stop + 182) return struck;
    }
    return false;
}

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
    if (visit == EveningRun::kDry) return reached(dry(g), "dry");
    if (visit == EveningRun::kHills) return reached(hills(g), "hills");
    if (visit == EveningRun::kBlows) return reached(blows(g), "blows");
    if (visit == EveningRun::kSnores) return reached(snores(g), "snores");
    if (visit == EveningRun::kBelow) return reached(below(g), "below");
    if (visit == EveningRun::kDusk) return reached(dusk(g), "dusk");
    if (visit != EveningRun::kAll) return reached(yard(g, visit), "autumn");
    return reached(yard(g, visit), "heath") && reached(g.stone(), "wind") && reached(g.isle(), "root") &&
           reached(g.lake(), "asleep") && reached(g.stay(), "end and back");
}

}  // namespace reclaim
