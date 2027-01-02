// What lies under her foot is heard: straw, leaves and heather are louder and brighter than what is quiet, on a small speaker, too. It asks the rules what is where and how far it carries.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "game/sound/sounds.h"
#include "game/sound/tape.h"

using namespace reclaim;

namespace {
int wrong = 0;
void check(bool right, const char* what) {
    printf("%s  %s\n", right ? "right" : "WRONG", what);
    if (!right) wrong++;
}

struct Step {
    double whole = 0, small = 0;  // dB, of everything and of what lies above 500 Hz
    int most = 0;
    bool is_there = false;
};

Step steps_on(Sounds& sounds, Footing ground, bool runs) {
    constexpr int kSteps = 8, kBetween = 30;
    Rules rules{7};
    Tape tape;
    if (ground == Footing::kFallen) rules.start_home(), rules.autumn = true, rules.hero.young = false, rules.cut = {};
    else rules.start_heath(ground == Footing::kGrass);  // Where the water has come back nothing is dry.
    rules.wolves.clear(), rules.people.clear(), rules.events.clear();
    rules.wind.strong = 0;
    // Somewhere in the land it is like this, for a few cells around.
    Step to;
    const Land& land = rules.land;
    for (double y = 60; y < land.height - 60 && !to.is_there; y += kCell) {
        for (double x = 60; x < land.width - 60 && !to.is_there; x += kCell) {
            const int cell = land.at(x, y);
            if (cell < 0 || land.solid[static_cast<size_t>(cell)] || rules.underfoot(x, y) != ground) continue;
            if (ground == Footing::kEarth && land.ground[static_cast<size_t>(cell)] != Ground::kPath) continue;
            rules.hero.x = x, rules.hero.y = y, to.is_there = true;
        }
    }
    if (!to.is_there) return to;
    static float count = 0;
    const auto run = [&](int many) {
        for (int i = 0; i < many; i++) sounds.step(rules, 1.0 / 60, ++count), tape.step(sounds.mixer), rules.events.clear(), rules.heard.clear();
    };
    run(150);
    const size_t from = tape.samples().size();
    for (int i = 0; i < kSteps; i++) {
        rules.events.push_back({Event::kFoot, rules.hero.x, rules.hero.y});
        rules.heard.push_back({rules.hero.x, rules.hero.y, carries(ground) * (runs ? 2 : 1)});
        run(kBetween);
    }
    const auto& all = tape.samples();
    double whole = 0, small = 0, low = 0, lower = 0;
    const double drops = 1 - std::exp(-6.2831853 * 500 / Tape::kSpeed);
    for (size_t i = from; i + 1 < all.size(); i += 2) {
        const double one = (all[i] + all[i + 1]) / 65536.0;
        low += drops * (one - low);
        const double high = one - low;
        lower += drops * (high - lower);
        whole += one * one, small += (high - lower) * (high - lower);
        to.most = std::max({to.most, std::abs(int(all[i])), std::abs(int(all[i + 1]))});
    }
    const double frames = kSteps * kBetween / 60.0 * Tape::kSpeed;
    to.whole = 10 * std::log10(whole / frames + 1e-12), to.small = 10 * std::log10(small / frames + 1e-12);
    return to;
}
}  // namespace

int main() {
    Sounds sounds;
    sounds.wait();
    struct Ground { const char* name; Footing footing; bool is_loud; Step walks, runs; };
    Ground grounds[] = {{"earth", Footing::kEarth, false, {}, {}}, {"grass", Footing::kGrass, false, {}, {}}, {"sand", Footing::kSand, false, {}, {}}, {"stone", Footing::kStone, false, {}, {}},
                        {"straw", Footing::kStraw, true, {}, {}}, {"leaves", Footing::kFallen, true, {}, {}}, {"heather", Footing::kHeather, true, {}, {}}, {"boards", Footing::kBoards, true, {}, {}}};
    bool all_there = true, all_run = true;
    double loudest = -99, quietest = 99, loudest_small = -99, quietest_small = 99;
    int most = 0;
    for (Ground& one : grounds) {
        one.walks = steps_on(sounds, one.footing, false), one.runs = steps_on(sounds, one.footing, true);
        if (!one.walks.is_there) {
            printf("%-8s is nowhere in the land\n", one.name);
            all_there = all_there && !one.is_loud;
            continue;
        }
        printf("%-8s walks %6.1f dB, on a small speaker %6.1f, runs %6.1f and %6.1f, most %5d and %5d\n", one.name, one.walks.whole, one.walks.small, one.runs.whole, one.runs.small, one.walks.most, one.runs.most);
        all_run = all_run && one.runs.whole > one.walks.whole + 3;
        most = std::max({most, one.walks.most, one.runs.most});
        double &whole = one.is_loud ? quietest : loudest, &small = one.is_loud ? quietest_small : loudest_small;
        whole = one.is_loud ? std::min(whole, one.walks.whole) : std::max(whole, one.walks.whole);
        small = one.is_loud ? std::min(small, one.walks.small) : std::max(small, one.walks.small);
    }
    const Step &earth = grounds[0].walks;
    check(all_there, "straw, leaves, heather and boards are somewhere in the land");
    check(quietest > earth.whole + 3, "each of them is louder than earth");
    check(quietest_small > earth.small + 5, "and more so on a small speaker");
    check(quietest > loudest, "none of them is as quiet as something quiet");
    check(all_run, "whoever runs is louder on each ground");
    check(most < 32700, "nothing is cut off, not even when she runs");
    printf("%d wrong\n", wrong);
    return wrong ? 1 : 0;
}
