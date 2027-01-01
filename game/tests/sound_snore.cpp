// From where one hears that a hill is asleep, against the wind and with it, and that it stops as soon as something disturbs it. Nobody hears anything here.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "game/sound/sounds.h"
#include "game/sound/tape.h"
#include "view/wind.h"

using namespace reclaim;

namespace {

int wrong = 0;
void check(bool right, const char* what) {
    printf("%s  %s\n", right ? "right" : "WRONG", what);
    if (!right) wrong++;
}

const Point kSleeps{1230, 420};

struct Heard { double snore = -100, world = -100, small = -100, small_world = -100; int most = 0; };  // dB of the loudest quarter of a second, and of the world without it

// A band of what one ear hears, from so many hertz up to 1200, where a snore is
struct Band {
    double keeps, drops = 1 - std::exp(-6.2831853 * 1200 / Tape::kSpeed), low = 0, last = 0, high = 0, was = 0, twice = 0;
    explicit Band(double from) : keeps(std::exp(-6.2831853 * from / Tape::kSpeed)) {}
    double operator()(double one) {
        low += drops * (one - low);
        high = keeps * (high + low - last), last = low;
        twice = keeps * (twice + high - was), was = high;
        return twice * twice;
    }
};

// Two who hear the same world, and only for one of them somebody sleeps in it. So what is left between the two is the snore alone.
struct Two {
    Rules rules{7};
    Sounds sounds[2];
    Tape tapes[2];
    Beast sleeper;
    int steps = 0;

    Two() {
        for (Sounds& one : sounds) one.make();
        for (Sounds& one : sounds) one.wait();
        rules.start_heath();
        rules.people.clear();
        sleeper = rules.wolves[kSnorer];
        rules.wolves.clear();
        sleeper.x = kSleeps.x, sleeper.y = kSleeps.y, sleeper.state = Beast::kSleep, sleeper.under = false, sleeper.suspects = 0, sleeper.rising = 0;
        beyond::Wind::across = 1, beyond::Wind::down = 0;
    }
    // Whoever stands `dx` to the east of it in a wind to the east has come against the wind.
    size_t run(double dx, double strong, double seconds) {
        rules.hero.x = kSleeps.x + dx, rules.hero.y = kSleeps.y;
        rules.wind.a = 0, rules.wind.strong = strong, rules.wind.phase = Wind::kBlows;
        const size_t from = tapes[0].samples().size() / 2;
        for (int i = 0; i < static_cast<int>(seconds * 60); i++) {
            rules.events.clear(), steps++;
            for (const int n : {0, 1}) {
                rules.wolves.clear();
                if (n) rules.wolves.push_back(sleeper);
                sounds[n].step(rules, 1.0 / 60, static_cast<float>(steps));
                tapes[n].step(sounds[n].mixer);
            }
        }
        return from;
    }
    Heard hear(double dx, double strong) {
        run(dx, strong, 1.5);
        const size_t from = run(dx, strong, 11);
        constexpr size_t kPart = Tape::kSpeed / 4;
        const auto &world = tapes[0].samples(), &both = tapes[1].samples();
        const size_t frames = both.size() / 2 - from;
        std::vector<double> parts[2] = {std::vector<double>(frames / kPart + 1), std::vector<double>(frames / kPart + 1)};
        double sums[2] = {};
        Heard to;
        for (const size_t side : {0u, 1u}) {
            Band bands[4] = {Band(60), Band(60), Band(300), Band(300)};
            for (size_t f = 0; f < frames; f++) {
                const size_t i = 2 * (from + f) + side;
                const double without = world[i] / 32768.0, alone = (both[i] - world[i]) / 32768.0;
                parts[0][f / kPart] += bands[0](alone), sums[0] += bands[1](without);
                parts[1][f / kPart] += bands[2](alone), sums[1] += bands[3](without);
                to.most = std::max(to.most, std::abs(int(both[i])));
            }
        }
        const auto db = [](double all, size_t over) { return 10 * std::log10(all / static_cast<double>(over) + 1e-10); };
        to.snore = db(*std::max_element(parts[0].begin(), parts[0].end()), 2 * kPart), to.world = db(sums[0], 2 * frames);
        to.small = db(*std::max_element(parts[1].begin(), parts[1].end()), 2 * kPart), to.small_world = db(sums[1], 2 * frames);
        return to;
    }
    double alone(size_t from) const {
        double sum = 0;
        const auto &world = tapes[0].samples(), &both = tapes[1].samples();
        for (size_t i = 2 * from; i < both.size(); i++) sum += std::pow((both[i] - world[i]) / 32768.0, 2);
        return 10 * std::log10(sum / static_cast<double>(both.size() - 2 * from) + 1e-10);
    }
};

}  // namespace

int main() {
    Two two;
    Heard weak[2], strong[2], near;
    for (const double wind : {0.35, 0.8}) {
        printf("In a wind of %.2f, how far the snore stands out of the world, in dB\n", wind);
        for (const double far : {40.0, 150.0, 300.0, 500.0}) {
            const Heard against = two.hear(far, wind), with = two.hear(-far, wind);
            printf("%4.0f px  who comes against it %6.1f dB, %+5.1f, on a small speaker %+5.1f     who comes with it %6.1f dB, %+5.1f     most %d\n", far, against.snore, against.snore - against.world, against.small - against.small_world, with.snore, with.snore - with.world, against.most);
            if (far == 40) near = against;
            if (far == 500) (wind < 0.5 ? weak : strong)[0] = against, (wind < 0.5 ? weak : strong)[1] = with;
        }
    }
    check(weak[0].snore > weak[0].world, "against a light wind one hears it from 500 pixels, more than a picture is wide");
    check(weak[1].snore < weak[1].world - 6 && strong[1].snore < strong[1].world - 6, "with the wind one does not");
    check(weak[0].small > weak[0].small_world, "a small speaker lets one hear it, too");
    check(near.snore > strong[0].snore + 6 && near.most < 26000, "beside it is loud, and 2 dB are left before anything is cut off");

    // Until it is in the middle of a breath, and then something wakes it.
    for (int i = 0; i < 200 && two.alone(two.run(40, 0.1, 0.1)) < -40; i++) {}
    two.run(40, 0.1, 0.8);
    const double asleep = two.alone(two.run(40, 0.1, 0.3));
    two.sleeper.state = Beast::kAlert;
    two.run(40, 0.1, 0.15);
    const double awake = two.alone(two.run(40, 0.1, 0.3));
    printf("in the middle of a breath %.1f dB, and awake %.1f dB\n", asleep, awake);
    check(awake < asleep - 20, "when it wakes the snore breaks off");
    printf("%d wrong\n", wrong);
    return wrong ? 1 : 0;
}
