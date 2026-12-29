// Her hand reaches 30 pixels. How many times has a sleeper heard her by then?
#include "play.h"

using namespace reclaim;
using beyond::check;

namespace {

constexpr Point kSeat{540, 300};
constexpr double kAdvance = 98. / 60;

int approach(Play& g, bool round, int start, int foot, int frame) {
    const int side = start % 2 ? -1 : 1;
    const double offset = start * kAdvance / 40;
    g.put(kSeat.x + (round ? 0 : -100 - offset), kSeat.y + (round ? (-45 - offset) * side : 0));
    g.hero.walked = (foot * 0.5 + frame / 38.) * Hero::kCycle;
    g.hero.stride = frame * kAdvance;
    int sounds = 0;
    bool touched = false;
    const auto leg = [&](double dx, double dy, int steps) {
        for (int step = 0; step < steps && !touched; step++) {
            g.press({dx, dy * side});
            const double far = length(g.hero.x - kSeat.x, g.hero.y - kSeat.y);
            touched = far <= 30;
            if (!touched) for (const Noise& noise : g.heard) sounds += far <= noise.r * 0.6;
        }
    };
    if (round) {
        leg(-1, 1, 27);
        leg(0, 1, 18);
        leg(1, 1, 15);
        leg(0, -1, 18);
    } else leg(1, 0, 80);
    check(touched, "close enough to touch her");
    return sounds;
}

void floor(bool straw, bool round) {
    Play g;
    g.start_home();
    g.cut = {};
    g.story.at = 3;
    g.people.clear();
    g.swept.clear();
    g.land.each(kSeat.x, kSeat.y, 150, [&](int cell, double, double) {
        const size_t i = static_cast<size_t>(cell);
        g.land.solid[i] = 0;
        g.land.ground[i] = straw ? Ground::kStraw : Ground::kPath;
    });
    int twice = 0;
    for (int start = 0; start < 40; start++) for (int foot : {0, 1}) for (int frame = 0; frame < 19; frame++)
        twice += approach(g, round, start, foot, frame) >= 2;
    printf("%s on %s, heard twice before a touch %d/1520.\n", round ? "Round" : "Straight", straw ? "straw" : "earth", twice);
    check(twice == (straw && round ? 1520 : 0), "the way round gives her away until she sweeps");
}

}  // namespace

int main() {
    floor(true, false);
    floor(true, true);
    floor(false, true);
    Play g;
    g.start_home();
    const Point leaf = kLeaves[0];
    check(g.underfoot(leaf.x, leaf.y) == Footing::kLeaves, "leaves on the path");
    g.swept.front().gone = 1;
    check(g.underfoot(leaf.x, leaf.y) == Footing::kEarth, "a bare path after the broom");
    return beyond::result();
}
