// Whether the ears follow the wind of the rules: how strong it is, from which side, and that it has turned. Nobody hears anything here.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <numeric>
#include <tuple>

#include "game/rules/fallen.h"
#include "game/sound/sounds.h"
#include "game/sound/speaker.h"
#include "game/sound/tape.h"
#include "view/wind.h"

using namespace reclaim;

namespace {

int wrong = 0;
void check(bool right, const char* what) {
    printf("%s  %s\n", right ? "right" : "WRONG", what);
    if (!right) wrong++;
}

struct Heard {
    double left = 0, right = 0;  // in dB below the most
    double both() const { return 10 * std::log10((std::pow(10, left / 10) + std::pow(10, right / 10)) / 2); }
};
Heard loudness(const std::vector<int16_t>& of, size_t from, size_t to, bool only_high = false) {
    double sum[2] = {};
    for (size_t i = std::max<size_t>(from, 1); i < to; i++) for (const size_t side : {0u, 1u}) {
        const double one = (of[2 * i + side] - (only_high ? of[2 * i + side - 2] : 0)) / 32768.0;  // From one sample to the next there is mostly what is high.
        sum[side] += one * one;
    }
    const auto db = [&](double all) { return 10 * std::log10(all / static_cast<double>(to - from) + 1e-10); };
    return {db(sum[0]), db(sum[1])};
}

struct Yard {
    Rules rules{7};
    Sounds sounds;
    Tape tape;
    int steps = 0;
    double took = 0;

    Yard() {
        sounds.wait();
        rules.start_home();
        rules.people.clear();
        for (int i = 0; i < 400; i++) rules.step(1.0 / 60, {});
        rules.story.at = 6;  // nothing of the tale comes in between
        rules.hero.x = 420, rules.hero.y = 330;
    }
    void run(double seconds, double east = 0) {
        Input walks;
        walks.x = east;
        for (int i = 0; i < static_cast<int>(seconds * 60); i++) {
            rules.events.clear();
            rules.step(1.0 / 60, walks);
            beyond::Wind::across = static_cast<float>(std::cos(rules.wind.a)), beyond::Wind::down = static_cast<float>(std::sin(rules.wind.a));
            const auto start = std::chrono::steady_clock::now();
            sounds.step(rules, 1.0 / 60, static_cast<float>(++steps));
            tape.step(sounds.mixer);
            took += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
        }
    }
    // The mean of a while in a wind that stays
    Heard in(double angle, double strong, double seconds = 14) {
        rules.wind.phase = Wind::kBlows, rules.wind.a = angle;
        const auto hold = [&](double long_time) {
            for (int i = 0; i < static_cast<int>(long_time * 4); i++) rules.wind.strong = strong, run(0.25);
        };
        hold(3);
        const size_t from = tape.samples().size() / 2;
        hold(seconds);
        return loudness(tape.samples(), from, tape.samples().size() / 2);
    }
};

// A ring has no seam: from its last frame to its first one it goes no further than elsewhere.
void check_loops() {
    double worst = 0, sharpest = 0;
    bool again = false;
    int most = 0;
    for (int which = 0; which < kSoundings; which++) {
        const Wave wave = make_sound(which);
        double sum = 0, peak = 0;
        for (size_t i = 0; i < wave.size(); i++) {
            const double step = static_cast<double>(wave[i] - wave[i ? i - 1 : wave.size() - 1]);
            sum += step * step, peak = std::max(peak, std::fabs(static_cast<double>(wave[i])));
        }
        if (peak > 0.999) printf("%s goes up to %.2f\n", name_of_sound(which), peak), most++;
        if (!is_loop(which)) {
            if (std::fabs(static_cast<double>(wave.front())) > 0.02 || std::fabs(static_cast<double>(wave.back())) > 0.002) printf("%s begins or ends with a click\n", name_of_sound(which)), most++;
            continue;
        }
        const double usual = std::sqrt(sum / static_cast<double>(wave.size())), seam = std::fabs(static_cast<double>(wave.front() - wave.back())) / usual;
        printf("%-12s peak %5.1f dB, the seam is %.2f of a usual step\n", name_of_sound(which), 20 * std::log10(peak), seam);
        worst = std::max(worst, seam);
        for (int other = 0; other < which; other++) again = again || std::gcd(kLoopSeconds[which], kLoopSeconds[other]) > 1;
        // In recordings of trees one step in a thousand is more than 2.3 times as large as the whole is loud. Ticks that stand out further crackle.
        if (which > kBladesHard) continue;
        std::vector<double> steps;
        double loud = 0;
        for (size_t i = 1; i < wave.size(); i++) {
            steps.push_back(std::fabs(static_cast<double>(wave[i] - wave[i - 1])) * wave.rate / kRate);
            loud += static_cast<double>(wave[i]) * static_cast<double>(wave[i]);
        }
        const size_t at = steps.size() - steps.size() / 1000;
        std::nth_element(steps.begin(), steps.begin() + static_cast<std::ptrdiff_t>(at), steps.end());
        const double sharp = steps[at] / std::sqrt(loud / static_cast<double>(wave.size()));
        printf("%-12s one step in a thousand is %.1f times as large as it is loud\n", name_of_sound(which), sharp);
        sharpest = std::max(sharpest, sharp);
    }
    check(!again, "no two loops come together again");
    check(sharpest < 2.8, "nothing crackles in the leaves");
    check(worst < 4, "no loop has a seam");
    check(most == 0, "nothing is cut off, begins with a click or ends with one");
}

}  // namespace

int main() {
    // Whoever changes this wakes the person at whose PC the team works.
    check(Speaker(1).may_open(), "somebody who plays hears the game");
    bool quiet = true;
    for (int arguments = 0; arguments < 9; arguments++) quiet = quiet && (arguments == 1 || !Speaker(arguments).may_open());
    check(quiet, "no run with anything on its command line may open the sound device");

    check_loops();

    {
        Yard yard;
        printf("wind from the west, how strong: left and right in dB\n");
        double last = -200;
        bool rises = true;
        double first = 0, most = 0;
        for (const double strong : {0.03, 0.2, 0.4, 0.6, 0.85}) {
            const Heard heard = yard.in(0, strong);
            printf("  %.2f: %6.1f %6.1f\n", strong, heard.left, heard.right);
            rises = rises && heard.both() > last + 2;
            last = heard.both();
            if (strong < 0.1) first = last;
            most = last;
        }
        check(rises, "more wind is louder, at each step");
        check(most - first > 15, "from calm to full wind it is at least 15 dB");
        const Heard falls = yard.in(0, 0.2);
        check(falls.both() < most - 6, "and it falls again with the wind");
        printf("a step of the game costs %.4f ms with the mixer\n", yard.took / yard.steps);
    }
    {
        Yard yard;
        const Heard west = yard.in(0, 0.85), east = yard.in(kPi, 0.85), north = yard.in(kPi / 2, 0.85);
        printf("from the west %.1f %.1f, from the east %.1f %.1f, from the north %.1f %.1f\n", west.left, west.right, east.left, east.right, north.left, north.right);
        check(west.left - west.right > 4, "wind from the west is in the left ear");
        check(east.right - east.left > 4, "wind from the east is in the right ear");
        check(std::fabs(north.left - north.right) < 3, "wind from the north is in both");
    }
    {
        // As the rules turn it: it falls asleep for five seconds, then a front comes from the new side.
        Yard yard;
        yard.in(kPi, 0.85);
        const size_t start = yard.tape.samples().size() / 2;
        yard.rules.wind.phase = Wind::kLull, yard.rules.wind.t = 0, yard.rules.wind.to = 0;
        yard.run(14);
        const auto& all = yard.tape.samples();
        const auto at = [&](double from, double to) { return loudness(all, start + static_cast<size_t>(from * Tape::kSpeed), start + static_cast<size_t>(to * Tape::kSpeed)); };
        const Heard before = loudness(all, start - 4 * Tape::kSpeed, start), calm = at(3.5, 4.9), after = at(7.5, 13);
        printf("before %.1f %.1f, asleep %.1f %.1f, after %.1f %.1f\n", before.left, before.right, calm.left, calm.right, after.left, after.right);
        check(before.both() - calm.both() > 15, "before it turns it is nearly silent");
        check(calm.left > -58 && calm.right > -58, "but never nothing: far away the wind goes on");
        check(before.right > before.left + 3 && after.left > after.right + 3, "after it the wind is in the other ear");
        double comes[2] = {99, 99};
        for (double t = 4.6; t < 9; t += 0.1) {
            const Heard now = at(t, t + 0.1);
            if (now.left > after.left - 8 && comes[0] > 90) comes[0] = t;
            if (now.right > after.right - 8 && comes[1] > 90) comes[1] = t;
        }
        printf("the front reaches the left ear after %.1f s and the right one after %.1f s\n", comes[0], comes[1]);
        check(comes[0] < comes[1], "and one hears its front cross from one ear to the other");
    }
    {
        // No wind that roars all the time: some of each half minute is at least 8 dB below its loudest second.
        Yard yard;
        yard.in(0, 0.85, 60);
        const auto& all = yard.tape.samples();
        const size_t second = Tape::kSpeed, from = all.size() / 2 - 60 * second;
        for (int half = 0; half < 2; half++) {
            double most = -200;
            int calm = 0;
            for (int i = 0; i < 30; i++) most = std::max(most, loudness(all, from + (half * 30 + i) * second, from + (half * 30 + i + 1) * second).both());
            for (int i = 0; i < 30; i++) if (loudness(all, from + (half * 30 + i) * second, from + (half * 30 + i + 1) * second).both() < most - 8) calm++;
            printf("half a minute: at most %.1f dB, %d seconds of it calm\n", most, calm);
            check(calm >= 5, "there is calm in the wind");
        }
    }
    {
        // In the autumn the path is full of leaves, and she walks through them.
        double loud[2];
        for (const bool autumn : {false, true}) {
            Yard yard;
            yard.rules.autumn = autumn, yard.rules.wind.strong = 0.03;
            yard.rules.swept.clear();
            yard.rules.hero.x = 330, yard.rules.hero.y = 262;
            check((fallen_at(yard.rules, 380, 262) > 0.3) == autumn, autumn ? "leaves lie on the path" : "and none in the summer");
            const size_t from = yard.tape.samples().size() / 2;
            for (int i = 0; i < 4; i++) yard.rules.wind.strong = 0.03, yard.run(0.25, 1);  // nothing but her steps, and after a second the path ends
            const Heard heard = loudness(yard.tape.samples(), from, yard.tape.samples().size() / 2, true);
            loud[autumn] = heard.both();
        }
        printf("the high part of her steps in the summer %.1f dB, through the leaves %.1f dB\n", loud[0], loud[1]);
        check(loud[1] > loud[0] + 6, "one hears that she walks through leaves");
    }
    {
        // What the pack hears the player hears, too: a run carries twice as far, and it is 2.5 to 7 dB louder, on each ground. That no step is as loud as a blow is in sound_balance.cpp.
        Yard yard;
        yard.rules.start_heath(true);
        yard.rules.wolves.clear(), yard.rules.people.clear();
        yard.rules.wind.strong = 0;
        const Point at{940, 420};
        yard.rules.hero.x = at.x, yard.rules.hero.y = at.y;
        const auto cell = static_cast<size_t>(yard.rules.land.at(at.x, at.y));
        double colours[5] = {};
        int n = 0;
        for (const auto& [ground, blades, name] : {std::tuple{Ground::kPath, 0.0f, "earth"}, std::tuple{Ground::kGrass, 0.7f, "grass"}, std::tuple{Ground::kSand, 0.0f, "sand"}, std::tuple{Ground::kRock, 0.0f, "stone"}}) {
            yard.rules.land.ground[cell] = ground, yard.rules.land.grass[cell] = blades;
            double loud[2], high[2];
            for (const bool runs : {false, true}) {
                const size_t from = yard.tape.samples().size() / 2;
                for (int i = 0; i < 8 * 24; i++) {
                    yard.rules.events.clear(), yard.rules.heard.clear();
                    if (i % 24 == 0) {
                        yard.rules.events.push_back({Event::kFoot, at.x, at.y});
                        yard.rules.heard.push_back({at.x, at.y, runs ? 76.0 : 38.0});
                    }
                    yard.sounds.step(yard.rules, 1.0 / 60, static_cast<float>(++yard.steps));
                    yard.tape.step(yard.sounds.mixer);
                }
                loud[runs] = loudness(yard.tape.samples(), from, yard.tape.samples().size() / 2).both();
                high[runs] = loudness(yard.tape.samples(), from, yard.tape.samples().size() / 2, true).both();
            }
            printf("on %-6s a step %.1f dB, a run %.1f dB louder. What is high in it: %.1f dB\n", name, loud[0], loud[1] - loud[0], high[0] - loud[0]);
            check(loud[0] > -46 && loud[1] > loud[0] + 2.5 && loud[1] < loud[0] + 7, "one hears each step, and a run louder");
            colours[n++] = high[0] - loud[0];
        }
        check(colours[2] > colours[0] + 6 && colours[0] > colours[3] + 2, "sand hisses, earth is dull and stone is duller");
    }
    {
        // Other things grow on the heath, and more of them. Nowhere may the wind be louder than on the last evening, or one hears nothing else.
        Yard yard;
        yard.rules.start_heath(true);
        yard.rules.wolves.clear(), yard.rules.people.clear();
        double most = -200, least = 0;
        constexpr Point places[] = {{64, 634}, {940, 420}, {1290, 650}, {1560, 860}, {1840, 520}, {400, 1140}};
        for (const Point& at : places) {
            yard.rules.hero.x = at.x, yard.rules.hero.y = at.y;
            const double loud = yard.in(0, 0.85, 6).both();
            printf("on the heath at %4.0f %4.0f the wind has %.1f dB\n", at.x, at.y, loud);
            most = std::max(most, loud), least = std::min(least, loud);
        }
        check(most < -22 && least > -36, "the wind roars nowhere on the heath, and one hears it everywhere");
    }
    {
        // The row in the options: at 0 there is nothing at all, and the loudest wind still fits at 10.
        Yard yard;
        double at_eight = 0, at_ten = 0;
        int most = 0;
        for (const int tenths : {0, 8, 10}) {
            yard.sounds.set_volume(tenths);
            const Heard heard = yard.in(0, 0.85, 4);
            (tenths == 8 ? at_eight : at_ten) = heard.both();
            if (!tenths) for (size_t i = yard.tape.samples().size() / 2; i < yard.tape.samples().size(); i++) most = std::max(most, std::abs(int(yard.tape.samples()[i])));
        }
        check(most == 0, "the options turn it down to nothing");
        const auto& all = yard.tape.samples();
        for (const int16_t one : all) most = std::max(most, std::abs(int(one)));
        printf("at 8 %.1f dB, at 10 %.1f dB, the most of all %d\n", at_eight, at_ten, most);
        check(most < 32000, "and nothing is cut off when they turn it up");
    }
    printf("%d wrong\n", wrong);
    return wrong ? 1 : 0;
}
