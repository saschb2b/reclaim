// Her steps are heard for hours and a blow for a moment. So no step is ever as loud as a blow that lands, whatever lies under it. It plays the sounds and measures how loud they are to an ear.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <functional>
#include <vector>

#include "game/sound/sounds.h"
#include "game/sound/tape.h"

using namespace reclaim;

namespace {
constexpr double kRunBelow = 3, kWalkBelow = 8;  // dB under a blow, at least
constexpr int kBetween = 18;                     // steps of the rules from one foot to the next, at her pace and when she runs
int wrong = 0;
void check(bool right, const char* what) {
    printf("%s  %s\n", right ? "right" : "WRONG", what);
    if (!right) wrong++;
}

// As loud as it is to an ear, in LUFS, every hundredth of a second and over the 0.4 s before it (ITU-R BS.1770, the numbers for 48 kHz).
std::vector<double> loudness(const Tape& tape, size_t from) {
    struct Pass { double b0, b1, b2, a1, a2, x1 = 0, x2 = 0, y1 = 0, y2 = 0;
        double step(double x) { const double y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2; x2 = x1, x1 = x, y2 = y1, y1 = y; return y; } };
    std::array<std::array<Pass, 2>, 2> ears;
    for (auto& ear : ears) ear = {Pass{1.53512485958697, -2.69169619938640, 1.19839281085285, -1.69065929318241, 0.73248077421585}, Pass{1, -2, 1, -1.99004745483398, 0.99007225036621}};
    constexpr size_t kPart = Tape::kSpeed / 100, kParts = 40;
    std::vector<double> parts, to;
    const auto& all = tape.samples();
    for (size_t i = 0; i + 1 < all.size(); i += 2) {
        if (i / 2 % kPart == 0) parts.push_back(0);
        for (const size_t side : {size_t{0}, size_t{1}}) parts.back() += std::pow(ears[side][1].step(ears[side][0].step(all[i + side] / 32768.0)), 2) / kPart;
    }
    for (size_t p = std::max(from / kPart, kParts); p <= parts.size(); p++) {
        double sum = 0;
        for (size_t k = p - kParts; k < p; k++) sum += parts[k] / kParts;
        to.push_back(-0.691 + 10 * std::log10(sum + 1e-12));
    }
    return to;
}
double most(const std::vector<double>& of) { return *std::max_element(of.begin(), of.end()); }

using Change = std::function<void(int step)>;
std::vector<double> play(Sounds& sounds, Rules& rules, int steps, const Change& change, double wind = 0) {
    static float gusts = 0;
    float count = wind > 0 ? 0 : gusts;  // the same gusts each time, so that one can compare
    gusts += static_cast<float>(steps + 150);
    Tape tape;
    size_t from = 0;
    for (int i = -150; i < steps; i++) {
        if (i == 0) from = tape.samples().size() / 2;
        rules.events.clear(), rules.heard.clear(), rules.wind.strong = wind;
        if (i >= 0) change(i);
        sounds.step(rules, 1.0 / 60, ++count), tape.step(sounds.mixer);
    }
    return loudness(tape, from);
}

bool find(Rules& rules, Footing ground) {
    const Land& land = rules.land;
    for (double y = 60; y < land.height - 60; y += kCell) for (double x = 60; x < land.width - 60; x += kCell) {
        const int cell = land.at(x, y);
        if (cell < 0 || land.solid[static_cast<size_t>(cell)] || rules.underfoot(x, y) != ground) continue;
        return rules.hero.x = x, rules.hero.y = y, true;
    }
    return false;
}

struct Floor { const char* name; Footing footing; bool is_dry, is_home; };
bool place(Rules& rules, const Floor& ground) {
    if (ground.footing == Footing::kFallen) rules.start_home(), rules.autumn = true;
    else if (ground.is_home) rules.start_home(), rules.wet = 1;
    else rules.start_heath(!ground.is_dry);
    if (ground.footing == Footing::kStone) rules.hero.x = 940, rules.hero.y = 420, rules.land.ground[static_cast<size_t>(rules.land.at(940, 420))] = Ground::kRock;  // no rock lies where one can walk
    rules.hero.young = false, rules.cut = {};
    rules.wolves.clear(), rules.people.clear();
    return rules.underfoot(rules.hero.x, rules.hero.y) == ground.footing || find(rules, ground.footing);
}
std::vector<double> steps_on(Sounds& sounds, Rules& rules, Footing ground, bool runs, double wind = 0, double carried = 1) {
    rules.hero.run = runs ? 1 : 0;
    return play(sounds, rules, 24 * kBetween, [&](int step) {
        if (step % kBetween) return;
        const bool wades = ground == Footing::kWater;
        rules.events.push_back({wades ? Event::kWade : Event::kFoot, rules.hero.x, rules.hero.y});
        rules.heard.push_back({rules.hero.x, rules.hero.y, carried * carries(ground) * (runs && !wades ? 2 : 1)});
    }, wind);
}
}  // namespace

int main() {
    Sounds sounds;
    sounds.wait();
    // The quietest blow that lands counts, and the loudest step.
    double blow = 0;
    {
        Rules rules{7};
        rules.start_heath(true);
        rules.wolves.clear(), rules.people.clear(), rules.hero.x = 940, rules.hero.y = 420;
        for (int i = 0; i < 12; i++) blow = std::min(blow, most(play(sounds, rules, 60, [&](int step) {
            if (step == 0) rules.events.push_back({Event::kSweeps, rules.hero.x, rules.hero.y});
            if (step == 5) rules.events.push_back({Event::kHit, rules.hero.x + 24, rules.hero.y}), rules.events.back().blade = true;
        })));
        printf("a blow that lands: at least %.1f LUFS\n", blow);
    }
    const Floor grounds[] = {{"earth", Footing::kEarth, true, false}, {"soaked earth", Footing::kEarth, false, true}, {"grass", Footing::kGrass, false, false}, {"sand", Footing::kSand, true, false}, {"stone", Footing::kStone, true, false}, {"water", Footing::kWater, false, false},
                              {"straw", Footing::kStraw, true, false}, {"leaves", Footing::kFallen, true, true}, {"heather", Footing::kHeather, true, false}, {"boards", Footing::kBoards, true, false}};
    double walks = -99, runs = -99;
    for (const Floor& ground : grounds) {
        Rules rules{7};
        if (!place(rules, ground)) {
            printf("%-13s is nowhere in the land\n", ground.name);
            continue;
        }
        const double walk = most(steps_on(sounds, rules, ground.footing, false)), run = most(steps_on(sounds, rules, ground.footing, true));
        printf("%-13s walking %6.1f, running %6.1f LUFS: %5.1f and %5.1f below a blow\n", ground.name, walk, run, blow - walk, blow - run);
        walks = std::max(walks, walk), runs = std::max(runs, run);
    }
    check(walks < blow - kWalkBelow, "walking stays 8 dB below a blow on every ground");
    check(runs < blow - kRunBelow, "running stays 3 dB below a blow on every ground");
    // The wind alone, while she walks: steps that carry no way at all are silent.
    {
        Rules rules{7}, quiet{7};
        place(rules, grounds[6]), place(quiet, grounds[0]);
        const auto calm = [](std::vector<double> of) { std::sort(of.begin(), of.end()); return of[of.size() / 2]; };
        for (const double wind : {0.5, 0.85}) {
            const double stands = calm(play(sounds, rules, 24 * kBetween, [](int) {}, wind)), on_straw = calm(steps_on(sounds, rules, Footing::kStraw, false, wind, 0)), walk = calm(steps_on(sounds, rules, Footing::kStraw, false, wind));
            const double there = calm(play(sounds, quiet, 24 * kBetween, [](int) {}, wind)), on_earth = calm(steps_on(sounds, quiet, Footing::kEarth, false, wind, 0));
            printf("wind of %.2f: %.1f LUFS, while she walks on straw %.1f and with her steps %.1f. On earth it changes by %.1f dB\n", wind, stands, on_straw, walk, on_earth - there);
            check(on_straw < stands - 7 && std::fabs(on_earth - there) < 1.5, "the wind steps back on dry ground, and not on earth");
            check(walk > on_straw + 8, "so one hears each step on straw, without a loud one");
        }
    }
    printf("%d wrong\n", wrong);
    return wrong ? 1 : 0;
}
