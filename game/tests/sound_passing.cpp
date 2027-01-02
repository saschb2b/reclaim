// Whether one can count with closed eyes who walks past the fire at dusk: five hills three seconds apart, and one that is late. It takes the evening as the rules play it and the
// game sounds, once as it is and once as a small speaker gives it. Without the boards it has to fail, or it would count nothing. Nobody hears anything here.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <tuple>
#include <vector>

#include "game/sound/sounds.h"
#include "game/sound/tape.h"
#include "game/sound/tools.h"
#include "view/wind.h"

using namespace reclaim;

namespace {
int wrong = 0;
void check(bool right, const char* what) {
    printf("%s  %s\n", right ? "right" : "WRONG", what);
    if (!right) wrong++;
}

constexpr double kPart = 0.02;
using Ear = std::vector<float>;
struct Evening { Ear with, without; std::vector<double> passes; double most = 0; };

// The same evening twice. For one of them nobody has laid boards over the ditch.
Evening evening(double from, double strong, double wind) {
    static Sounds sounds[6];
    static int used = 0;
    Sounds* const two = sounds + used;
    used += 2;
    for (Sounds* one : {two, two + 1}) one->make();
    for (Sounds* one : {two, two + 1}) one->wait();
    Rules state(31);
    state.start_heath();
    state.clock = from;
    state.hero.x = 300, state.hero.y = 848, state.hero.safe = {300, 848};
    Evening to;
    Tape tapes[2];
    for (int step = 0; step < 45 * 60; step++) {
        state.events.clear();
        state.wind.a = wind, state.wind.strong = strong, state.wind.phase = Wind::kBlows, state.wind.t = 0;
        state.step(1.0 / 60, {});
        beyond::Wind::across = static_cast<float>(std::cos(wind)), beyond::Wind::down = static_cast<float>(std::sin(wind));
        for (const Event& event : state.events) if (event.kind == Event::kPasses) to.passes.push_back(step / 60.0);
        two[0].step(state, 1.0 / 60, static_cast<float>(step + 1));
        tapes[0].step(two[0].mixer);
        state.events.erase(std::remove_if(state.events.begin(), state.events.end(), [](const Event& event) { return event.kind == Event::kPasses || event.kind == Event::kLeavesBoards; }), state.events.end());
        two[1].step(state, 1.0 / 60, static_cast<float>(step + 1));
        tapes[1].step(two[1].mixer);
    }
    for (const int n : {0, 1}) {
        const auto& both = tapes[n].samples();
        for (size_t i = 0; i + 1 < both.size(); i += 2) {
            (n ? to.without : to.with).push_back(static_cast<float>((both[i] + both[i + 1]) / 65536.0));
            if (!n) to.most = std::max({to.most, std::abs(both[i] / 32768.0), std::abs(both[i + 1] / 32768.0)});
        }
    }
    return to;
}

// Loud in parts of a fiftieth of a second. An ear holds on for about a fifth of one.
std::vector<double> loudness(const Ear& what, double low, double high) {
    const auto drops = [](double hertz) { return 1 - std::exp(-kTurn * hertz / Tape::kSpeed); };
    const double by_low = drops(low), by_high = drops(high);
    const size_t n = static_cast<size_t>(kPart * Tape::kSpeed);
    double a = 0, b = 0, c = 0, d = 0, holds = 0;
    std::vector<double> to;
    for (size_t i = 0; i + n <= what.size(); i += n) {
        double sum = 0;
        for (size_t k = i; k < i + n; k++) {
            a += by_high * (static_cast<double>(what[k]) - a), b += by_high * (a - b);
            c += by_low * (b - c);
            const double once = b - c;
            d += by_low * (once - d);
            sum += (once - d) * (once - d);
        }
        holds += (sum / static_cast<double>(n) - holds) * (1 - std::exp(-kPart / 0.18));
        to.push_back(10 * std::log10(holds + 1e-9));
    }
    return to;
}

// What is 10 dB louder than usual, and the loudest for 1.3 seconds before and after it
int count(const std::vector<double>& loud, const std::vector<double>& passes, bool& in_place) {
    std::vector<double> sorted(loud.begin() + 200, loud.end());
    std::nth_element(sorted.begin(), sorted.begin() + static_cast<std::ptrdiff_t>(sorted.size() / 2), sorted.end());
    const double usual = sorted[sorted.size() / 2];
    constexpr int kAround = 65;
    size_t many = 0;
    in_place = true;
    for (int i = 200; i < static_cast<int>(loud.size()) - kAround; i++) {
        if (loud[static_cast<size_t>(i)] < usual + 10 || *std::max_element(loud.begin() + i - kAround, loud.begin() + i + kAround + 1) > loud[static_cast<size_t>(i)]) continue;
        in_place = in_place && many < passes.size() && std::abs(i * kPart - passes[many]) < 1;
        many++;
    }
    return static_cast<int>(many);
}
}  // namespace

int main() {
    int right = 0, plain = 0;
    double most = 0;
    for (const auto& [name, from, strong, wind] : {std::tuple{"the first evening", 0.510, 0.85, 0.0}, std::tuple{"wind from the hills", 0.511, 0.85, 3.14159}, std::tuple{"a light wind", 0.512, 0.40, 0.0}}) {
        const Evening one = evening(from, strong, wind);
        most = std::max(most, one.most);
        for (const auto& [speaker, low, high] : {std::tuple{"everything", 60.0, 12000.0}, std::tuple{"small speaker", 300.0, 2000.0}}) {
            bool in_place = false, by_chance = false;
            const int with = count(loudness(one.with, low, high), one.passes, in_place), without = count(loudness(one.without, low, high), one.passes, by_chance);
            printf("%-20s %-13s  %d hills pass. With boards one counts %d%s, without them %d\n", name, speaker, static_cast<int>(one.passes.size()), with, in_place ? "" : " in the wrong place", without);
            right += with == 6 && in_place, plain += without == 6 && by_chance;
        }
    }
    check(right == 6, "with boards in the way one counts five, and then the sixth, in each wind and on each speaker");
    check(plain == 0, "steps alone run together, so the boards are needed");
    printf("most %.2f\n", most);
    check(most < 0.95, "and nothing is cut off");
    printf("%d wrong\n", wrong);
    return wrong ? 1 : 0;
}
