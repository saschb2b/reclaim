// The same crossing by four players. Only one waits to see a leap.
#include "play.h"
#include "game/rules/blade.h"

using namespace reclaim;
using beyond::check;

namespace {

Play grass(int seed = 7) {
    Play g(seed);
    g.start_heath();
    g.wolves.clear(), g.sheep.clear(), g.people.clear(), g.dog.there = false;
    g.land.each(760, 700, 420, [&](int cell, double, double) {
        const size_t i = static_cast<size_t>(cell);
        g.land.solid[i] = 0;
        g.land.grass[i] = g.land.full[i] = 0.4f;
    });
    g.put(480, 700);
    g.hero.dir = 0;
    return g;
}

void hunter(Play& g, double x, double y, Beast::State state) {
    Beast w;
    w.x = x, w.y = y, w.dir = kPi;
    w.post = {x, y}, w.state = state, w.hp = 4;
    w.k = w.number = static_cast<int>(g.wolves.size());
    w.aim = {g.hero.x, g.hero.y}, w.has_aim = true;
    g.wolves.push_back(w);
}

enum How { kWalk, kRun, kWatch, kRepeat };

struct Score {
    int passed = 0, hurt = 0, clean = 0, rolls = 0;
};

void cross(Play g, How how, Score& score) {
    for (int step = 0; step < 420 && g.hero.x < 960 && !g.dead; step++) {
        Input in{1, 0};
        in.run = how != kWalk;
        const bool leap = std::any_of(g.wolves.begin(), g.wolves.end(), [](const Beast& w) { return w.state == Beast::kLeap; });
        in.roll = how == kRepeat || (how == kWatch && leap);
        g.press(in);
        for (const Event& e : g.events) score.rolls += e.kind == Event::kRolls;
    }
    const bool across = g.hero.x >= 960, hurt = g.hero.hp < kHearts;
    score.passed += across;
    score.hurt += hurt;
    score.clean += across && !hurt;
}

void hunts(bool night) {
    Score scores[4]{};
    for (int seed = 1; seed <= 40; seed++) {
        Play g = grass(seed);
        g.clock = night ? 0.75 : 0.3;
        g.blow(night ? kPi : 0);
        // The hunt has begun. Three come from ahead, spread across the path.
        for (int i = -1; i <= 1; i++) {
            const double x = 610 + 170 * g.dice.roll(), y = 700 + 54 * i + 36 * (g.dice.roll() - 0.5);
            hunter(g, x, y, Beast::kChase);
        }
        for (How how : {kWalk, kRun, kWatch, kRepeat}) cross(g, how, scores[how]);
    }
    const char* names[] = {"Walk", "Run", "At the leap", "Always"};
    for (How how : {kWalk, kRun, kWatch, kRepeat}) {
        const Score& s = scores[how];
        printf("%s %s. Across %d/40, bitten %d, clean %d, rolls %d.\n", night ? "Night" : "Day", names[how], s.passed, s.hurt, s.clean, s.rolls);
    }
    check(scores[kWatch].clean >= scores[kRepeat].clean + 8, "watching the leap beats rolling all the way");
    check(scores[kRun].hurt > 0, "running still risks a bite");
}

void timing() {
    Play g = grass();
    Input roll = button(&Input::roll);
    g.run(0.25, roll);
    check(std::abs(g.hero.x - 534) < 1e-6 && g.hero.roll_phase == 0.5, "feet take weight at 54 pixels");
    g.run(0.35, roll);
    check(std::abs(g.hero.x - 552) < 1e-6 && g.hero.roll_phase == 1, "free after 72 pixels");
    g.press(roll);
    check(g.hero.x > 552, "next press works immediately");
    for (int step : {14, 15}) {
        g = grass();
        g.run(step / 60.0, roll);
        check(g.hurt_hero(1, g.hero.x, g.hero.y) == (step == 15), "the bite finds her as her feet land");
    }
    for (int step = 0; step <= 12; step++) {
        g = grass();
        g.press(button(&Input::sweep));
        g.run(step / 60.0);
        Input turn{-1, 0};
        turn.roll = true, turn.dodge_dir = {0, 1};
        g.press(turn);
        check(g.hero.sweep == 0 && g.hero.y > 700 && g.hero.x == 480, "take the direction kept on the press during a sweep");
    }
    double road[4]{};
    for (How how : {kWalk, kRun, kRepeat}) {
        g = grass();
        Input in{1, 0};
        in.run = how == kRun, in.roll = how == kRepeat;
        g.run(3.6, in);
        road[how] = (g.hero.x - 480) / 3.6;
    }
    printf("Road from rest. Walk %.1f, run %.1f, chain %.1f pixels per second.\n", road[kWalk], road[kRun], road[kRepeat]);
    check(std::abs(road[kRepeat] - 120) < 0.01 && road[kRun] > road[kRepeat] + 20, "use the run to travel");
}

void obstacles() {
    for (int gap : {0, 12, 15, 18}) {
        Play g = grass();
        g.clock = 0.75;
        hunter(g, 518, 700 - gap / 2.0, Beast::kSleep);
        if (gap) hunter(g, 518, 700 + gap / 2.0, Beast::kSleep);
        for (Beast& w : g.wolves) w.rising = 1;
        g.run(0.6, button(&Input::roll));
        check(gap > 16 ? g.hero.x > 550 : g.hero.x < 518, "only an open gap lets her through");
    }
    // Six touching bodies leave no escape even when she aims between two.
    Play ring = grass();
    for (int i = 0; i < 6; i++) {
        const double a = (i + 0.5) * kTau / 6;
        hunter(ring, 480 + 15 * std::cos(a), 700 + 15 * std::sin(a), Beast::kSleep);
        ring.wolves.back().rising = 1;
    }
    ring.run(0.6, button(&Input::roll));
    check(ring.hero.x < 492, "a closed ring holds");

    for (bool water : {false, true}) {
        Play g = grass();
        g.awake = water, g.wake = 1.5;
        g.land.each(524, 700, 48, [&](int cell, double x, double) {
            const size_t i = static_cast<size_t>(cell);
            g.land.solid[i] = !water && x == 524;
            g.land.when[i] = 0, g.land.depth[i] = water && x == 524 ? 1.f : 0.f;
        });
        g.run(0.6, button(&Input::roll));
        check(g.hero.x < 515 && g.hero.x > 508, "stone and deep water always see the full footprint");
    }
}

// The same two leaps in the controller film. Walking to the gap first makes the difference.
void between_two() {
    Play g = grass();
    g.clock = 0.3;
    g.blow(0);
    for (double y : {691, 709}) hunter(g, 655, y, Beast::kChase);
    Score repeated;
    cross(g, kRepeat, repeated);
    check(repeated.hurt == 1, "spending the dodge early leaves her open");
    check(g.wait(2, [&] { return g.wolves.front().state == Beast::kLeap; }, {1, 0}), "see the leap");
    Input east{1, 0};
    east.roll = true;
    g.press(east);
    g.run(0.25);
    check(g.hero.hp == kHearts && g.hero.x > g.wolves.front().x && g.hero.x > g.wolves.back().x, "dodge between two hunters");
}

// Let all six see her in the open. She stands still even after the first bite.
// Adding their angles counts overlaps twice, so it puts a lower bound on the way out.
void surrounded(bool night) {
    double open = kTau;
    int first = 600, bitten = 0;
    for (int seed = 1; seed <= 40; seed++) {
        Play g = grass(seed);
        g.clock = night ? 0.75 : 0.3;
        g.blow(night ? kPi : 0);
        const double turn_by = kTau * g.dice.roll();
        for (int i = 0; i < 6; i++) {
            const double a = turn_by + kTau * i / 6, far = 62 + 16 * g.dice.roll();
            hunter(g, 480 + far * std::cos(a), 700 + far * std::sin(a), Beast::kRest);
            g.wolves.back().dir = a + kPi;
        }
        int sign_at = -1;
        for (int step = 0; step < 600 && !g.dead; step++) {
            g.press();
            double left = kTau;
            for (const Beast& w : g.wolves) {
                if (w.state == Beast::kAlert && sign_at < 0) sign_at = step;
                const double far = length(w.x - g.hero.x, w.y - g.hero.y);
                left -= 2 * std::asin(std::min(1.0, (6 + Hero::kTucked) / far));
            }
            open = std::min(open, left);
            if (g.hero.hp < kHearts && sign_at >= 0) first = std::min(first, step - sign_at);
        }
        bitten += g.hero.hp < kHearts;
    }
    printf("%s surrounded. Bitten %d/40, first after %.2f seconds. At least %.1f degrees open.\n", night ? "Night" : "Day", bitten, first / 60.0, open * 360 / kTau);
    check(bitten == 40 && first >= 60 && open > 0, "time to leave and a gap in the hunt");
}

void contact() {
    Play g = grass();
    hunter(g, 506, 700, Beast::kChase);
    hunter(g, 508, 720, Beast::kChase);
    hunter(g, 620, 700, Beast::kChase);
    g.press(button(&Input::sweep));
    check(!g.hero.hit_stop && g.wolves[0].hp == 4 && g.wolves[1].hp == 4, "nothing is struck at the press");
    check(g.wait(0.25, [&] { return g.hero.hit_stop > 0; }), "the edge meets the first");
    check(g.hero.hit_stop == 0.07 && g.wolves[0].hit_stop == 0.10 && !g.wolves[1].hit_stop, "the second still waits");
    const double by = g.wolves[2].x, held = g.wolves[0].t;
    Play through = g;
    g.press({0, 1});
    check(g.hero.y == 700 && g.wolves[0].x == 506 && g.wolves[0].t == held && g.wolves[2].x < by, "only those in contact stop");
    g.press(button(&Input::roll));
    check(g.hero.roll > 0 && !g.hero.hit_stop && g.wolves[0].hp == 3 && g.wolves[0].t == held, "dodge leaves the blow and the other pause alone");
    g.run(0.3);
    check(g.wolves[1].hp == 4, "the dodge cancels the rest of the swing");
    check(through.wait(0.3, [&] { return through.wolves[1].hit_stop > 0; }) && !through.hero.hit_stop, "two hits take one pause");

    g = grass();
    hunter(g, 490, 700, Beast::kLeap);
    Input run{1, 0};
    run.run = true;
    g.hero.run = 1;
    g.press(run);
    const double x = g.hero.x;
    check(g.hero.hp == kHearts - 1 && g.hero.stumble > 0 && g.hero.hit_stop == g.wolves[0].hit_stop, "a bite at speed trips her");
    g.press(run);
    check(g.hero.x == x && g.hero.hit_stop > 0, "the push waits for the bite");
    g.run(0.15, run);
    check(std::abs(x - g.hero.x - 24) < 1e-6 && g.hero.stumble > 0, "she stumbles after the push");
    g.run(0.3, run);
    check(g.hero.x > x - 24 && g.hero.immune > 0 && g.hero.hp == kHearts - 1, "she can get out before the next bite");

    for (bool fast : {false, true}) {
        g = grass();
        g.wind.strong = 0;  // Compare the two strides in calm air.
        Input in{1, 0};
        in.run = fast;
        g.land.each(480, 700, 130, [&](int cell, double, double) { g.land.ground[static_cast<size_t>(cell)] = Ground::kPath; });
        g.run(0.4, in);
        check(g.wait(0.4, [&] { return !g.heard.empty(); }, in) && g.heard.front().r == (fast ? 76 : 38), "a run carries twice as far");
    }
}

void blade() {
    int blows = 0;
    for (int i = 0; i < 40; i++) {
        Play g = grass();
        const double aside = (i % 20 - 9.5) / 10;
        g.hero.dir = i < 20 ? 0 : kPi;
        const double a = g.hero.dir + aside;
        hunter(g, 480 + 26 * std::cos(a), 700 + 26 * std::sin(a), Beast::kPant);
        Beast& w = g.wolves.front();
        const double x = w.x, y = w.y;
        const bool last = i % 2;
        if (last) w.hp = 1;
        g.press(button(&Input::sweep));
        for (int step = 1; step <= 15; step++) {
            const bool before = (Blade::angle(g.hero.dir, step / 60.0) - aside) * Blade::side(g.hero.dir) < 0;
            g.press();
            const auto hit = std::find_if(g.events.begin(), g.events.end(), [](const Event& e) { return e.kind == Event::kHit; });
            if (before) {
                check(hit == g.events.end() && !w.hurt && !w.hit_stop && w.x == x && w.y == y, "the blade is still on its way");
                continue;
            }
            if (hit != g.events.end() && hit->blade && hit->last_hit == last && std::abs(hit->to_x - std::cos(a)) < 1e-6 &&
                std::abs(hit->to_y - std::sin(a)) < 1e-6 && w.hurt > 0 && w.hp == (last ? 0 : 3) &&
                g.hero.hit_stop == (last ? 0.10 : 0.07) && w.hit_stop == (last ? 0.13 : 0.10) && w.x == x && w.y == y) blows++;
            g.run(0.08);
            check(w.x == x && w.y == y, "the shove waits");
            g.run(0.17);
            const double moved = length(w.x - x, w.y - y);
            check(last ? moved == 0 : moved > 14 && moved < 17, "a short push, none for the last blow");
            break;
        }
    }
    printf("Blade, blow and pause together %d/40.\n", blows);
    check(blows == 40, "everything in the step of contact");

    Play g = grass();
    g.wake_old();
    Beast& one = g.old.front();
    one.under = false, one.state = Beast::kMouth;
    one.x = 508, one.y = 700;
    const int hp = one.hp;
    g.press(button(&Input::sweep));
    check(g.wait(0.25, [&] {
        return std::any_of(g.events.begin(), g.events.end(), [](const Event& e) { return e.kind == Event::kDull && e.blade; });
    }), "the edge meets stone");
    check(g.hero.hit_stop == 0.1 && !one.hit_stop && one.hp == hp, "only the blade stops against stone");

    // From wherever she strikes, the edge stops outside: at the skin, and not at the middle of so wide a body.
    for (const double dir : {0.0, kPi, kPi / 2, -kPi / 2}) {
        for (const double far : {38.0, 44.0, 52.0, 60.0}) {
            for (const double aside : {-0.5, 0.0, 0.5}) {
                Play p = grass();
                p.wake_old();
                Beast& hard = p.old.front();
                hard.under = false, hard.state = Beast::kMouth, p.hero.dir = dir;
                hard.x = p.hero.x + far * std::cos(dir + aside), hard.y = p.hero.y + far * std::sin(dir + aside);
                p.press(button(&Input::sweep));
                double after = 0, deepest = 99;
                const bool met = p.wait(0.25, [&] {
                    after += 1.0 / 60;
                    return p.hero.hit_stop > 0;
                });
                const double way = dir + Blade::angle(dir, after - 1.0 / 60);  // a step before, for it has met it since then
                for (double out = 0; out <= Blade::kReach; out += 2) deepest = std::min(deepest, length(p.hero.x + out * std::cos(way) - hard.x, p.hero.y + out * std::sin(way) - hard.y));
                // On the side from where she swings, and as close as this, the blade begins in it. Then it goes no further.
                const bool begins_in = aside * Blade::side(dir) - Blade::touches(far, 34).before < -Blade::kHalf;
                check(met && (begins_in ? after < 0.06 : deepest > 33), "the edge stops at the skin, " + std::to_string(deepest) + " from the middle, " + std::to_string(far) + " away");
            }
        }
    }
}

void flame() {
    for (bool live : {true, false}) {
        Play g = grass();
        const int cell = g.land.at(516, 700);
        if (live) g.kindle(516, 700, 1, 0);
        else {
            g.smoke.push_back({cell});
            g.tag[static_cast<size_t>(cell)] = kSmoking;
        }
        g.blow(kPi);
        g.run(0.6, button(&Input::roll));
        check(g.hero.hp == kHearts - int(live) && g.hero.x >= 551, "cross smoke in time, lose a heart in flame");
    }
}

}  // namespace

int main() {
    timing();
    obstacles();
    flame();
    contact();
    blade();
    between_two();
    surrounded(false);
    surrounded(true);
    hunts(false);
    hunts(true);
    return beyond::result();
}
