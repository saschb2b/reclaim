// What could a player see before the howl? Approach from either side on the same forty mornings and nights.
#include "play.h"

using namespace reclaim;
using beyond::check;

namespace {

Play camp(int run, bool night) {
    Play g(31 * (run / 2 + 1));
    g.start_heath();
    if (night) g.sleep_until(0.65);
    else g.clock = 0.2;
    g.blow(run % 2 ? kPi : 0);
    g.run(10 + run / 2);
    return g;
}

double first_sign(bool night, bool against) {
    int nose = 0, eye = 0, ear = 0;
    double sum = 0, shortest = 100;
    for (int i = 0; i < 40; i++) {
        Play g = camp(i, night);
        const int side = (i % 2 ? -1 : 1) * (against ? 1 : -1);
        g.put_near(kSpring.x + side * 320, 345);
        Line path = g.way(kSpring.x, 345, false);
        double first = -1;
        for (int step = 0; step < 10 * 60 && !g.hunted(); step++) {
            while (!path.empty() && length(path.back().x - g.hero.x, path.back().y - g.hero.y) < 6) path.pop_back();
            g.press(path.empty() ? Input{} : g.to(path.back().x, path.back().y));
            if (first >= 0) continue;
            for (const Beast& w : g.wolves) {
                if (w.state != Beast::kAlert) continue;
                first = g.time;
                nose += w.sign == Beast::kSmelled;
                eye += w.sign == Beast::kSeen;
                ear += w.sign == Beast::kHeard;
                sum += length(w.x - g.hero.x, w.y - g.hero.y);
                break;
            }
        }
        if (g.hunted()) {
            check(first >= 0, "no howl without a sign");
            shortest = std::min(shortest, g.time - first);
        }
    }
    const int signs = nose + eye + ear;
    const double mean = sum / std::max(1, signs);
    printf("%s %s. First sign at %.1f px. Nose %d, eye %d, ear %d, quiet %d. Shortest warning %.2f s\n",
           night ? "Night" : "Day", against ? "against" : "with", mean, nose, eye, ear, 40 - signs, shortest);
    // The west approach starts by the last bend of the road. A passing pair may hear a step there.
    if (night) check(!nose && !eye && shortest == 100, "no sentry at the stone or howl on the way in");
    else {
        check(shortest >= 1.5 && shortest < 10, "a visible warning and time to act");
        if (!against) check(nose >= 36, "the wind tells them first");
        else check(!eye && ear >= 18 && signs < 40, "only her steps wake the sleepers against the wind");
    }
    return mean;
}

int stone(bool thrown, bool north) {
    int laid = 0, east = 0;
    for (int i = 0; i < 40; i++) {
        Play g = camp(i, false);
        const int side = i % 2 ? -1 : 1;
        g.put_near(kSpring.x + side * 260, 345);
        const double angle = north ? 0.46 : -0.52;
        Input aim{-side * std::cos(angle), std::sin(angle)};
        aim.stone = thrown;
        g.press(aim);
        g.run(1.3);
        if (!g.hunted()) g.walk(kSpring.x + side * 115, north ? 270 : 408, false, true);
        if (!g.hunted() && g.walk(kSpring.x, 345, false, true)) {
            g.wait(4.5, [&] { return g.awake || g.hunted(); }, button(&Input::hold));
        }
        laid += g.awake;
        east += g.awake && side == 1;
    }
    printf("Round the %s %s a throw. Laid %d/40, %d from the east and %d from the west\n", north ? "north" : "south", thrown ? "with" : "without", laid, east, laid - east);
    return laid;
}

// Start on the same step twice. Stand still once, then step across the wind instead.
void warning(bool asleep) {
    Play g = camp(0, false);
    g.wolves.resize(1);
    Beast& w = g.wolves.front();
    w.state = asleep ? Beast::kSleep : Beast::kGuard;
    w.x = w.post.x = 1300, w.dir = 0;
    w.y = w.post.y = 356;  // Clear of the stone. Its lee now hides her scent.
    g.put_near(w.x - 180, w.y);
    check(g.wait(3, [&] { return w.state == Beast::kAlert; }) && w.sign == Beast::kSmelled, "the nose comes up");
    Play away = g;
    const double first = g.time;
    check(g.wait(4, [&] { return g.hunted(); }) && g.notes.smelled == 1, "wait in the wind and it calls");
    printf("%s. Nose to howl %.2f s\n", asleep ? "Asleep" : "Awake", g.time - first);
    check(g.time - first >= 1.5, "a second and a half to step away");
    away.run(0.25);
    away.run(1, {0, 1});
    away.run(6);
    check(!away.hunted() && !away.notes.smelled && !away.notes.seen && !away.notes.heard, "a step across the wind saves her");
}

void sentry() {
    Play g = camp(0, false);
    g.wolves.resize(4);
    for (Beast& w : g.wolves) {
        w.state = Beast::kSleep;
        w.x = 1300 + w.k * 80, w.y = 344, w.post = {w.x, w.y};
    }
    // A howl carries further than the sound of a blow, but only to those whose posts are near.
    Play call = g;
    for (size_t i = 1; i < call.wolves.size(); i++) {
        Beast& mate = call.wolves[i];
        mate.y += 60;
        mate.post = {mate.x, mate.y};
    }
    call.put(1120, 344);
    check(call.wait(4, [&] { return call.hunted(); }), "the sentry calls");
    check(call.wolves[1].hunts() && call.wolves[2].state == Beast::kSleep, "the howl only wakes its camp");

    // A hit on the first calls the second. The third is beside the second but hears no second call.
    g.put(1276, 344);
    g.hero.dir = 0;
    g.press(button(&Input::sweep));
    g.wait(0.25, [&] { return g.wolves.front().hurt > 0; });
    check(g.wolves[0].hunts() && g.wolves[1].hunts(), "a blow wakes the nearby sleeper");
    check(g.wolves[2].state == Beast::kSleep && g.wolves[3].state == Beast::kSleep, "no chain of calls");

    for (bool far : {false, true}) {
        Play back = camp(0, false);
        back.wolves.resize(1);
        Beast& w = back.wolves[0];
        w.x = 1300, w.y = 344, w.post = {far ? 960.0 : 1100.0, 344};
        w.state = Beast::kReturn;
        back.put(1324, 344);
        back.hero.dir = kPi;
        back.press(button(&Input::sweep));
        back.wait(0.25, [&] { return w.hurt > 0; });
        check(w.hurt > 0 && w.hunts() != far, "a hit only draws it back inside the limit");
    }
}

}  // namespace

int main() {
    const double with = first_sign(false, false), against = first_sign(false, true);
    check(with > 4 * against, "the wind gives her away much further than her feet");
    first_sign(true, false);
    first_sign(true, true);
    warning(false);
    warning(true);
    sentry();
    for (bool north : {false, true}) {
        const int plain = stone(false, north), thrown = stone(true, north);
        check(thrown <= plain && thrown < 5, "a loud throw wakes the sleepers on this approach");
    }
    return beyond::result();
}
