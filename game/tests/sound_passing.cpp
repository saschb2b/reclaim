// Whether one can count with closed eyes who walks past the fire at dusk: five hills three seconds apart, and one that is late. It counts what stands out of the evening and
// of a crackling fire, once as it is and once as a small speaker gives it. Steps alone have to fail, or it would count nothing.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "game/sound/makers.h"
#include "game/sound/passing.h"
#include "game/sound/tools.h"

using namespace reclaim;

namespace {
int wrong = 0;
void check(bool right, const char* what) {
    printf("%s  %s\n", right ? "right" : "WRONG", what);
    if (!right) wrong++;
}

constexpr double kLong = 38, kFirst = 9, kApart = 3, kLate = 8, kBeside = 170, kPart = 0.02;
using Ear = std::vector<float>;

double near(double along) { return 1.3 / (1 + std::hypot(along, kBeside) / 85); }  // as in sounds.cpp, and the wind comes from them
double pace_of(int hill) { return hill == 5 ? 80 : 60; }
double passes(int hill) { return kFirst + kApart * std::min(hill, 4) + (hill == 5 ? kLate : 0); }

void put(Ear& to, const Wave& what, double at, double loud, double pitch = 1) {
    double place = 0;
    for (size_t i = static_cast<size_t>(at * kRate); i < to.size() && place < static_cast<double>(what.size()); i++, place += pitch * what.rate / kRate) to[i] += static_cast<float>(loud * static_cast<double>(what[static_cast<size_t>(place)]));
}

Ear evening() {
    Ear to(static_cast<size_t>(kLong * kRate), 0.0f);
    for (const auto& [which, loud] : {std::pair{kAir, 0.05}, std::pair{kBladesSoft, 0.10}, std::pair{kGlow, 0.16}, std::pair{kFlames, 0.10}, std::pair{kFar, 0.044}}) {
        const Wave loop = make_sound(which);
        const double lasts = static_cast<double>(loop.size()) / loop.rate;
        for (int again = 0; again * lasts < kLong; again++) put(to, loop, again * lasts, loud);
    }
    return to;
}

void crackle(Ear& to, const std::vector<Wave>& cracks, uint32_t seed) {
    Rolls rolls(seed);
    for (double at = 0.8; at < kLong - 1; at -= std::log(std::max(rolls.part(), 0.001)) / 4) put(to, cracks[static_cast<size_t>(rolls.part() * static_cast<double>(cracks.size()))], at, 0.54 * std::pow(std::max(rolls.part(), 0.012), -0.62) / 15.5, rolls.between(0.85, 1.2));
}

Ear with_hills(Ear to, bool boards) {
    Rolls rolls(3);
    std::vector<Wave> steps[2];
    for (int k = 0; k < 7; k++) steps[0].push_back(hill_step(k, false)), steps[1].push_back(hill_step(k, true));
    for (int hill = 0; hill < 6; hill++) {
        const bool late = hill == 5;
        for (double from = -9; from < 9; from += late ? 0.42 * rolls.between(0.70, 1.25) : 0.87 + 0.05 * hill) if (const double at = passes(hill) + from; at > 0) put(to, steps[late][static_cast<size_t>(rolls.part() * 7)], at, (boards ? 0.22 : 0.75) * near(from * pace_of(hill)));
        if (boards) for (const bool leaves : {false, true}) put(to, hill_boards(hill, leaves), passes(hill) + (leaves ? 23 : -23) / pace_of(hill), 1.6 * near(0));  // The rules say when. It is 46 pixels long.
    }
    return to;
}

// Loud in parts of a fiftieth of a second. An ear holds on for about a fifth of one.
std::vector<double> loudness(const Ear& what, double low, double high) {
    const auto drops = [](double hertz) { return 1 - std::exp(-kTurn * hertz / kRate); };
    const double by_low = drops(low), by_high = drops(high);
    const size_t n = static_cast<size_t>(kPart * kRate);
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
struct Counted { int many = 0; bool in_place = true; double stands_out = 0; };
Counted count(const std::vector<double>& loud) {
    std::vector<double> sorted = loud;
    std::nth_element(sorted.begin(), sorted.begin() + static_cast<std::ptrdiff_t>(sorted.size() / 2), sorted.end());
    const double usual = sorted[sorted.size() / 2];
    constexpr int kAround = 65;
    Counted to;
    const int from = static_cast<int>(4 / kPart), end = static_cast<int>(loud.size()) - kAround;
    for (int i = from; i < end; i++) {
        if (loud[static_cast<size_t>(i)] < usual + 10 || *std::max_element(loud.begin() + i - kAround, loud.begin() + i + kAround + 1) > loud[static_cast<size_t>(i)]) continue;
        if (to.many < 6) to.in_place = to.in_place && std::abs(i * kPart - passes(to.many)) < 0.8;
        to.many++;
    }
    const auto most = [&](double a, double b) { return *std::max_element(loud.begin() + static_cast<std::ptrdiff_t>(a / kPart), loud.begin() + static_cast<std::ptrdiff_t>(b / kPart)); };
    to.stands_out = 99;
    for (int hill = 0; hill < 4; hill++) to.stands_out = std::min(to.stands_out, most(passes(hill) - 0.6, passes(hill) + 1) - most(passes(hill) + 1.4, passes(hill) + 2.2));
    return to;
}
}  // namespace

int main() {
    int right = 0, plain = 0, tries = 0;
    const Ear calm = evening(), all_boards = with_hills(calm, true), all_steps = with_hills(calm, false);
    std::vector<Wave> cracks;
    for (int which = kCracks; which < kCracksEnd; which++) cracks.push_back(make_sound(which));
    for (uint32_t seed = 1; seed <= 12; seed++) {
        Ear boards = all_boards, steps = all_steps;
        crackle(boards, cracks, seed), crackle(steps, cracks, seed);
        for (const auto& [name, low, high] : {std::tuple{"everything", 60.0, 12000.0}, std::tuple{"small speaker", 300.0, 2000.0}}) {
            const Counted with = count(loudness(boards, low, high)), without = count(loudness(steps, low, high));
            printf("fire %u, %-13s  with boards one counts %d, each %4.1f dB louder than between two of them. Without, %d and %+5.1f dB\n", seed, name, with.many, with.stands_out, without.many, without.stands_out);
            tries++, right += with.many == 6 && with.in_place, plain += without.many == 6 && without.in_place;
        }
    }
    printf("right in %d of %d\n", right, tries);
    check(right >= tries - 2, "with boards in the way one counts five and then one. Two of the 24 may go wrong, because a crack of the fire can be as loud as a hill");
    const double with = std::min(count(loudness(all_boards, 60, 12000)).stands_out, count(loudness(all_boards, 300, 2000)).stands_out), without = std::max(count(loudness(all_steps, 60, 12000)).stands_out, count(loudness(all_steps, 300, 2000)).stands_out);
    printf("without a crack between them: %.1f dB with boards, %.1f without\n", with, without);
    check(with > 9, "between two of them it gets clearly quieter");
    check(plain == 0 && without < 3, "steps alone run together, so the boards are needed");
    printf("%d wrong\n", wrong);
    return wrong ? 1 : 0;
}
