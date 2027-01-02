// Whoever stands below the bridge of the old channel hears a hill walk over it, and whoever stands on the road beside it does not. Nobody hears anything here.
#include <algorithm>
#include <cmath>
#include <cstdio>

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

struct Heard { double hill = -100, world = -100; int most = 0; };  // dB of the loudest tenth of a second of the hill alone, and of the world without it

// Two who hear the same world, and only for one of them a hill walks over the bridge. What is left between the two is the hill alone.
Heard walk(Point she, bool stops) {
    Rules rules{7};
    Sounds sounds[2];
    Tape tapes[2];
    for (Sounds& one : sounds) one.make();
    for (Sounds& one : sounds) one.wait();
    rules.start_heath();
    rules.people.clear();
    Beast hill = rules.wolves[4];
    rules.wolves.clear();
    hill.state = Beast::kGuard, hill.trip = Beast::kRange, hill.under = false;
    rules.hero.x = she.x, rules.hero.y = she.y;
    rules.wind.a = kPi, rules.wind.strong = 0.6, rules.wind.phase = Wind::kBlows;
    beyond::Wind::across = -1, beyond::Wind::down = 0;
    constexpr Point kFrom{690, 610}, kTo{572, 690};
    const double way = length(kTo.x - kFrom.x, kTo.y - kFrom.y);
    size_t from = 0;
    for (int i = 0; i < 300; i++) {
        if (i == 120) from = tapes[0].samples().size();  // The sounds begin softly.
        const double part = stops ? 0.5 : clamp((i - 120) / 60.0 * 80 / way, 0, 1);
        hill.x = lerp(kFrom.x, kTo.x, part), hill.y = lerp(kFrom.y, kTo.y, part);
        for (const int n : {0, 1}) {
            rules.events.clear(), rules.wolves.clear();
            if (n) rules.wolves.push_back(hill);
            if (n && stops && i >= 120 && i % 15 == 0) rules.events.push_back({Event::kTrickles, 628, 652});
            sounds[n].step(rules, 1.0 / 60, static_cast<float>(i + 1));
            tapes[n].step(sounds[n].mixer);
        }
    }
    const auto &world = tapes[0].samples(), &both = tapes[1].samples();
    constexpr size_t kPart = Tape::kSpeed / 10 * 2;
    Heard to;
    double quiet = 0, loudest = 0;
    for (size_t at = from; at + kPart <= both.size(); at += kPart) {
        double alone = 0;
        for (size_t i = at; i < at + kPart; i++) {
            alone += std::pow((both[i] - world[i]) / 32768.0, 2), quiet += std::pow(world[i] / 32768.0, 2);
            to.most = std::max(to.most, std::abs(int(both[i])));
        }
        loudest = std::max(loudest, alone / kPart);
    }
    to.hill = 10 * std::log10(loudest + 1e-10), to.world = 10 * std::log10(quiet / static_cast<double>(both.size() - from) + 1e-10);
    return to;
}

}  // namespace

int main() {
    const Heard below = walk({650, 684}, false), sand = walk({650, 684}, true), road = walk({720, 620}, false);
    for (const auto& [where, one] : {std::pair{"below", below}, {"it stands over her, and sand falls", sand}, {"on the road", road}}) printf("%s: the hill %.1f dB, the world %.1f dB, peak %d\n", where, one.hill, one.world, one.most);
    check(below.hill > below.world + 8, "below the bridge its steps stand out from the wind");
    check(road.hill < road.world - 20, "on the road nobody hears them");
    check(sand.hill > below.world + 3, "the sand that falls is heard, too");
    check(std::max(below.most, sand.most) < 32000, "nothing is cut off");
    return wrong ? 1 : 0;
}
