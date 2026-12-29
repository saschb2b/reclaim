// Whether the ears follow the wind of the rules: how strong it is, from which side, and that it has turned. Nobody hears anything here.
#include <chrono>
#include <cmath>
#include <cstdio>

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
Heard loudness(const std::vector<int16_t>& of, size_t from, size_t to) {
    double sum[2] = {};
    for (size_t i = from; i < to; i++) for (const size_t side : {0u, 1u}) {
        const double one = of[2 * i + side] / 32768.0;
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
    void run(double seconds) {
        for (int i = 0; i < static_cast<int>(seconds * 60); i++) {
            rules.events.clear();
            rules.step(1.0 / 60, {});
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
    double worst = 0;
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
    }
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
    printf("%d wrong\n", wrong);
    return wrong ? 1 : 0;
}
