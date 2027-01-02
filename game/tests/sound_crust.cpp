// The small one wakes, and each sound of its dry earth comes with what the picture shows. While its one eye looks at her there is none.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "game/look/figures.h"
#include "game/rules/small_one.h"
#include "game/sound/crust.h"
#include "game/sound/makers.h"
#include "game/sound/sounds.h"
#include "game/sound/tape.h"

using namespace reclaim;

namespace {
int wrong = 0;
void check(bool right, const char* what) {
    printf("%s  %s\n", right ? "right" : "WRONG", what);
    if (!right) wrong++;
}

// How loud it is in each fiftieth of a second of its waking, how much of that is left above 700 Hz, and when each piece has left it in the picture
struct Waking {
    std::vector<double> loud, high;
    double left[3] = {-1, -1, -1};
    static double most(const std::vector<double>& of, double from, double to) { return *std::max_element(of.begin() + static_cast<std::ptrdiff_t>(from * 50), of.begin() + static_cast<std::ptrdiff_t>(to * 50)); }
    double most(double from, double to) const { return most(loud, from, to); }
    double most_high(double from, double to) const { return most(high, from, to); }
};
Waking wake(Sounds& sounds, double wind, bool is_there) {
    Rules state{7};
    state.start_heath();
    state.wolves.clear(), state.people.clear();
    SmallOne small;
    small.step(state, 1.0 / 60), small.dry_out(), small.step(state, 1.0 / 60);
    small.x = state.hero.x + 18, small.y = state.hero.y;
    sounds.crust = {is_there ? &small : nullptr, Figures::earth_on};
    Tape tape, before;
    Waking to;
    for (int step = -180; step < 360; step++) {
        state.events.clear(), state.heard.clear(), state.wind.strong = wind;
        if (step == 0) small.drink();
        else if (step > 0) small.t += 1.0 / 60;
        if (small.does == SmallOne::kWakes && small.t > SmallOne::kWaking) small.does = SmallOne::kKeeps;
        for (int i = 0; i < 3; i++) if (step > 0 && to.left[i] < 0 && Figures::earth_on(small, i) < 0.5) to.left[i] = step / 60.0;
        sounds.step(state, 1.0 / 60, static_cast<float>(wind > 0 ? step + 180 : 0));
        (step < 0 ? before : tape).step(sounds.mixer);
    }
    constexpr size_t kPart = Tape::kSpeed / 50 * 2;
    const double lets = std::exp(-kTau * 700 / Tape::kSpeed);
    double was[2] = {}, once[2] = {}, twice[2] = {};
    for (size_t i = 0; i + kPart <= tape.samples().size(); i += kPart) {
        double sum = 0, above = 0;
        for (size_t k = i; k < i + kPart; k++) {
            const size_t ear = k % 2;
            const double now = tape.samples()[k] / 32768.0, first = lets * (once[ear] + now - was[ear]);
            twice[ear] = lets * (twice[ear] + first - once[ear]), once[ear] = first, was[ear] = now;
            sum += now * now, above += twice[ear] * twice[ear];
        }
        to.loud.push_back(std::sqrt(sum / static_cast<double>(kPart))), to.high.push_back(std::sqrt(above / static_cast<double>(kPart)));
    }
    sounds.crust = {};
    return to;
}
double decibels(double much, double than) { return 20 * std::log10(much / than); }
}  // namespace

int main() {
    float most = 0, seam = 0;
    for (const Wave& one : {crust_cracks(), crust_falls(0), crust_falls(1), crust_falls(2), crust_shakes()}) {
        for (const float part : one) most = std::max(most, std::abs(part));
        seam = std::max({seam, std::abs(one.front()), std::abs(one.back())});
    }
    printf("the highest peak is %.2f, and at a beginning or an end there is at most %.4f\n", static_cast<double>(most), static_cast<double>(seam));
    check(most < 0.95f && seam < 0.01f, "nothing is cut off, and nothing begins or ends with a click");

    static Sounds sounds;
    sounds.make(), sounds.wait();
    const Waking calm = wake(sounds, 0, true), nobody = wake(sounds, 0, false), windy = wake(sounds, 0.85, true), only_wind = wake(sounds, 0.85, false);
    const double still = nobody.most(0, 6), wind = only_wind.most(0, 6);
    printf("pieces leave it at %.2f, %.2f and %.2f s\n", calm.left[1], calm.left[0], calm.left[2]);
    bool lands = calm.left[1] > 1.4;
    for (const double left : calm.left) {
        const double blow = calm.most(left + kLargeLands - 0.04, left + kLargeLands + 0.06), before = calm.most(left + 0.12, left + 0.14);
        printf("a piece that leaves at %.2f s lands %.1f dB louder than what is heard before\n", left, decibels(blow, before));
        lands = lands && blow > 1.5 * before;
    }
    const double cracks = calm.most(0.74, 1.46), look = calm.most(2.25, 2.86), shakes = calm.most(2.9, 3.12), breath = calm.most(4.4, 4.9), after = calm.most(5.5, 6);
    printf("nothing %.5f, cracks %.4f, one eye looks %.5f, shakes itself %.4f, breathes %.4f, after it %.5f, wind %.4f\n", still, cracks, look, shakes, breath, after, wind);
    const double high = only_wind.most_high(0, 6);
    double least = 99;
    struct Part { const char* what; double from, until; };
    for (const auto& [what, from, until] : std::vector<Part>{{"cracks", 0.74, 1.46}, {"first piece", 1.5, 2.1}, {"shaking", 2.9, 3.12}, {"last pieces", 3.15, 3.9}}) {
        const double over = decibels(windy.most_high(from, until), high);
        printf("in the usual wind: %-11s %5.1f dB over its loudest moment, above 700 Hz %5.1f\n", what, decibels(windy.most(from, until), wind), over);
        least = std::min(least, over);
    }
    check(calm.most(0, 0.72) < 2 * still + 1e-4 && cracks > 10 * still, "it is quiet until the cracks spread");
    check(lands, "a clod is heard when it comes down in the picture");
    check(look < 1.3 * still, "while one eye looks at her, nothing is heard of it");
    check(breath > 3 * still && breath < 0.5 * cracks, "then it breathes for the first time, and softly");
    check(after < 1.3 * still, "when it is up, the earth is still");
    check(least > 6, "in the usual wind one hears all of it, on a small speaker, too");
    printf("%d wrong\n", wrong);
    return wrong ? 1 : 0;
}
