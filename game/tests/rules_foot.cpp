// Her hand reaches 30 pixels. How many times has a sleeper heard her by then?
#include "play.h"
#include "engine/core/gust.h"

using namespace reclaim;
using beyond::check;

namespace {

constexpr Point kSeat{540, 300};
constexpr double kAdvance = 98. / 60;

void first_sound() {
    Ear ear;
    Body sleeper;
    const Noise step{30, 0, 60}, stone{0, 40, 140, true};
    check(ear.listen({step}, sleeper, true, 0) == Ear::kFirst && !ear.follows, "one step to listen");
    check(ear.listen({step}, sleeper, true, Ear::kSpell) == Ear::kFirst, "a wait breaks the pair");
    check(ear.listen({step}, sleeper, true, 0.3) == Ear::kFound, "the second gives the place away");
    check(ear.listen({stone, step}, sleeper, true, 0.3) == Ear::kKnock, "the stone draws her ear");
    check(ear.listen({step}, sleeper, true, 1) == Ear::kQuiet && ear.at.y == 40, "she still listens to the pile");
    check(ear.listen({}, sleeper, true, 0.6) == Ear::kQuiet && !ear.drawn && ear.follows, "finish the way after the ear is free");
    check(ear.listen({step}, sleeper, true, 0.1) == Ear::kFirst, "after the knock a new first step");
}

void boards() {
    Play g;
    g.start_heath();
    g.wind.strong = 0;
    g.put(318, 240);
    const auto here = static_cast<size_t>(g.land.at(320, 240));
    g.land.ground[here] = Ground::kBoards;
    check(g.underfoot(320, 240) == Footing::kBoards, "a board has a sound of its own");
    for (bool run : {false, true}) {
        g.hero.stride = 30;
        g.hero.run = run ? 1 : 0;
        Input step{1, 0};
        step.run = run;
        g.press(step);
        check(g.heard.size() == 1 && g.heard.front().r == (run ? 120 : 60) && !g.heard.front().knock,
              "a foot on a board carries like straw and counts as a step");
    }
}

float grass(double x, double y, int step) {
    return beyond::GustWave::at(static_cast<float>(x), static_cast<float>(y), static_cast<float>(step), 1, 0);
}

// A footfall on every step of two minutes at the same place. The grass is the player's clock.
void underfoot() {
    Play g;
    g.start_heath();
    g.blow(0);
    const auto here = static_cast<size_t>(g.land.at(320, 240));
    g.land.ground[here] = Ground::kGrass;
    g.land.grass[here] = g.land.full[here] = 0.4f;
    Input run{1, 0};
    run.run = true;
    int still = 0, bent = 0, wrong = 0;
    for (int step = 1; step <= 120 * 60; ++step) {
        g.hero.x = 317.5, g.hero.y = 240, g.hero.dir = 0, g.hero.stride = 30, g.hero.run = 1;
        g.press(run);
        if (g.heard.size() != 1) { wrong++; continue; }
        const Noise& sound = g.heard.front();
        const float wave = grass(sound.x, sound.y, step);
        if (wave > 0.60) bent++, wrong += std::abs(sound.r - 54) > 1e-6;
        if (wave < 0.35) still++, wrong += std::abs(sound.r - 120) > 1e-6;
    }
    std::printf("Two minutes, %d still, %d bent, %d wrong.\n", still, bent, wrong);
    check(still && bent && !wrong, "the grass and the ears agree at every step");
}

// Run from rest each time the bent grass reaches her on the dry heath.
void run_along() {
    Play start;
    start.start_heath();
    start.blow(0);
    start.put(320, 240);
    for (bool along : {false, true}) {
        int count = 0, longest = 0, total = 0;
        double distance = 0;
        for (int step = 1; step <= 120 * 60; ++step) {
            if (grass(320, 240, step) < 0.6 || grass(320, 240, step - 1) >= 0.6) continue;
            auto g = start;
            g.time = step / 60.;
            Input run{along ? 1. : 0., along ? 0. : 1.};
            run.run = true;
            int n = 0;
            while (n < 10 * 60) {
                g.press(run);
                if (grass(g.hero.x, g.hero.y, step + n + 1) < 0.6 || !g.hero.moves) break;
                if (!g.heard.empty() && g.heard.front().r > 0.45 * carries(g.underfoot(g.hero.x, g.hero.y)) * (1 + g.hero.run) + 1e-6) break;
                if (++n > longest) longest = n, distance = length(g.hero.x - 320, g.hero.y - 240);
            }
            count++, total += n;
        }
        check(count && longest, "one can start running under cover");
        std::printf("%s wind, %d starts, mean %.2f s, longest %.2f s (%.0f px).\n", along ? "With" : "Across", count, total / (60. * std::max(count, 1)), longest / 60., distance);
    }
}

// Listen just inside and outside the reach of a real step. No eye or nose can give her away here.
void weather(bool runs, bool gust, bool rain) {
    Play g;
    g.start_heath();
    g.blow(0);
    g.put(320, 240);
    g.land.each(320, 240, 80, [&](int cell, double, double) {
        const size_t i = static_cast<size_t>(cell);
        g.land.solid[i] = g.land.shelter[i] = 0;
        g.land.ground[i] = Ground::kGrass;
        g.land.grass[i] = g.land.full[i] = 0.4f;
    });
    if (rain) g.rain = 1, g.pours = 10;
    if (gust) {
        while (g.time < 20 && grass(322, 240, static_cast<int>(g.steps())) < 0.62) g.time += 1. / 60;
    } else g.wind.strong = 0, g.time = 1;  // A quiet part of the wave as well as still air.
    g.hero.stride = 30;
    g.hero.run = runs ? 1 : 0;
    Input step{1, 0};
    step.run = runs;
    g.press(step);
    check(g.heard.size() == 1 && carries(g.underfoot(g.hero.x, g.hero.y)) == 60, "one step on dry grass");
    if (g.heard.empty()) return;
    const auto& noise = g.heard.front();
    const double strength = grass(noise.x, noise.y, static_cast<int>(g.steps()));
    check(gust ? strength >= 0.60 : strength < 0.35, "the grass at her feet");
    std::printf("%s wind %.3f rain %.1f reaches %.1f awake and %.1f asleep.\n", runs ? "Run" : "Walk", strength, g.rain, noise.r, noise.r * Ear::kSleeping);
    for (bool asleep : {false, true}) {
        const double reach = (runs ? 120 : 60) * (gust || rain ? 0.45 : 1) * (asleep ? 0.6 : 1);
        Body hill;
        hill.y = noise.y;
        hill.x = noise.x + reach + 0.01;
        check(Ear{}.listen(g.heard, hill, asleep, 0) == Ear::kQuiet, "just out of earshot");
        hill.x -= 0.02;
        check(Ear{}.listen(g.heard, hill, asleep, 0) == Ear::kFirst, "just within earshot");
    }
    if (gust && !rain) {
        g.wind.phase = Wind::kLull;
        g.hero.stride = 30;
        g.press(step);
        check(g.heard.size() == 1 && g.heard.front().r == (runs ? 120 : 60), "no cover in the lull before a turn");
    }
}

void after_a_knock() {
    Play g;
    g.start_heath();
    g.blow(-kPi / 2);
    g.wind.strong = 0.6;
    g.land.each(320, 240, 80, [&](int cell, double, double) {
        const size_t i = static_cast<size_t>(cell);
        g.land.solid[i] = 0;
        g.land.ground[i] = Ground::kStraw;
    });
    g.put(320, 240);
    while (g.time < 20 && beyond::GustWave::at(320, 240, static_cast<float>(g.steps()), 0, -1) > 0.3f) g.time += 1. / 60;  // A gust would cover her steps.
    g.wolves.resize(1);
    Beast& wolf = g.wolves.front();
    wolf.x = 320, wolf.y = 284, wolf.post = {320, 284}, wolf.dir = kPi / 2;
    wolf.state = Beast::kAlert, wolf.sign = Beast::kHeard, wolf.suspects = 0.6;
    wolf.aim = {320, 350}, wolf.has_aim = true;
    wolf.t = 1.5;
    wolf.ear.listen({{320, 350, 140, true}}, wolf, false, 0);
    wolf.ear.left = 0.01;
    g.press({});
    check(!wolf.ear.drawn && wolf.y > 284, "when the ear is free it still walks to the stone");
    g.hero.stride = 30;
    g.press({1, 0});
    check(wolf.ear.left > 0 && wolf.aim.y == 350, "one step cannot give her place away after the knock");
    g.hero.stride = 30;
    g.press({1, 0});
    check(wolf.ear.follows && wolf.aim.y == 240, "two steps bring it round");
}

// The same crossing, once in the open, once on dry stubble and once in tall cover.
// The wind takes her scent away. Half the time she passes behind the watcher.
void pass(bool night, double high) {
    int eyes = 0, ears = 0, howls = 0, hurt = 0;
    for (int i = 0; i < 40; i++) {
        Play g(31 * (i + 1));
        g.start_heath();
        g.clock = night ? 0.75 : 0.2;
        g.blow(-kPi / 2);
        g.land.each(320, 240, 230, [&](int cell, double, double) {
            const size_t j = static_cast<size_t>(cell);
            g.land.solid[j] = g.land.shelter[j] = 0;
            g.land.ground[j] = high ? Ground::kGrass : Ground::kPath;
            g.land.grass[j] = g.land.full[j] = static_cast<float>(high);
        });
        g.wolves.resize(1);
        Beast& w = g.wolves.front();
        w.x = 320, w.y = 240, w.post = {320, 240}, w.wind = g.wind.a;
        w.state = night ? Beast::kGuard : Beast::kSleep;
        w.dir = i % 2 ? kPi : kPi / 2;
        w.t = 0;
        g.put(170, 215 - i / 2);
        g.hero.stride = i * 0.75;
        bool first = true, hunted = false;
        for (int t = 0; t < 300; t++) {
            g.press(t < 184 ? Input{1, 0} : Input{});
            if (first && w.state == Beast::kAlert) {
                first = false;
                eyes += w.sign == Beast::kSeen;
                ears += w.sign == Beast::kHeard;
            }
            hunted |= g.hunted();
        }
        howls += hunted;
        hurt += g.hero.hp < kHearts;
    }
    printf("%s %s, 40 walks at the same pace. Eye %d, ear %d, hunt %d, hurt %d.\n",
           night ? "Night" : "Day", !high ? "path" : high > 0.6 ? "cover" : "stubble", eyes, ears, howls, hurt);
    if (!night) check(high ? ears > 0 : ears == 0, "a dry step reaches the sleeper where a quiet one cannot");
}

int approach(Play& g, bool round, int start, int foot, int frame) {
    const int side = start % 2 ? -1 : 1;
    const double offset = start * kAdvance / 40;
    g.put(kSeat.x + (round ? 0 : -100 - offset), kSeat.y + (round ? (-45 - offset) * side : 0));
    g.hero.walked = (foot * 0.5 + frame / 38.) * Hero::kCycle;
    g.hero.stride = frame * kAdvance;
    int sounds = 0;
    bool touched = false;
    const auto leg = [&](double dx, double dy, int steps) {
        for (int step = 0; step < steps && !touched; step++) {
            g.press({dx, dy * side});
            const double far = length(g.hero.x - kSeat.x, g.hero.y - kSeat.y);
            touched = far <= 30;
            if (!touched) for (const Noise& noise : g.heard) sounds += far <= noise.r * Ear::kSleeping;
        }
    };
    if (round) {
        leg(-1, 1, 27);
        leg(0, 1, 18);
        leg(1, 1, 15);
        leg(0, -1, 18);
    } else leg(1, 0, 80);
    check(touched, "close enough to touch her");
    return sounds;
}

void floor(bool straw, bool round) {
    Play g;
    g.start_home();
    g.cut = {};
    g.story.at = 3;
    g.people.clear();
    g.swept.clear();
    g.land.each(kSeat.x, kSeat.y, 150, [&](int cell, double, double) {
        const size_t i = static_cast<size_t>(cell);
        g.land.solid[i] = 0;
        g.land.ground[i] = straw ? Ground::kStraw : Ground::kPath;
    });
    int twice = 0;
    for (int start = 0; start < 40; start++) for (int foot : {0, 1}) for (int frame = 0; frame < 19; frame++)
        twice += approach(g, round, start, foot, frame) >= 2;
    printf("%s on %s, heard twice before a touch %d/1520.\n", round ? "Round" : "Straight", straw ? "straw" : "earth", twice);
    check(twice == (straw && round ? 1520 : 0), "the way round gives her away until she sweeps");
}

}  // namespace

int main() {
    first_sound();
    underfoot();
    run_along();
    boards();
    for (bool runs : {false, true}) for (bool gust : {false, true}) for (bool rain : {false, true}) weather(runs, gust, rain);
    after_a_knock();
    for (bool night : {false, true}) for (double high : {0., 0.2, 0.8}) pass(night, high);
    floor(true, false);
    floor(true, true);
    floor(false, true);
    Play g;
    g.start_home();
    const Point leaf = kLeaves[0];
    check(g.underfoot(leaf.x, leaf.y) == Footing::kFallen, "leaves on the path");
    g.swept.front().gone = 1;
    check(g.underfoot(leaf.x, leaf.y) == Footing::kEarth, "a bare path after the broom");
    return beyond::result();
}
