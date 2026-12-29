// One bare hill and one hollow. The same guard and the same spark with and without the rise.
#include "play.h"

using namespace reclaim;
using beyond::check;

namespace {
void hill(Land& land) {
    land.high.clear();
    for (int row = 0; row <= land.rows; row++) {
        const double ends = 1 - smooth(88, 200, std::abs(row * kCell - 508));
        for (int column = 0; column <= land.columns; column++) {
            const double x = column * kCell;
            const double crest = std::max(0.0, 1 - std::abs(x - 800) / 32);
            const double hollow = std::max(0.0, 1 - std::abs(x - 960) / 128);
            land.high.push_back(static_cast<float>((20 * crest - 24 * hollow) * ends));
        }
    }
    land.things.clear();
    land.mark_shelter();
    std::fill(land.solid.begin(), land.solid.end(), 0);
    std::fill(land.ground.begin(), land.ground.end(), Ground::kGrass);
    std::fill(land.grass.begin(), land.grass.end(), 0.45f);
    land.full = land.grass;
}

void watch(Play& g, double x) {
    Beast& wolf = g.wolves.front();
    wolf.state = Beast::kGuard, wolf.t = 0, wolf.keeps = false, wolf.wind = g.wind.a;
    wolf.x = x, wolf.y = 508, wolf.post = {x, 508}, wolf.dir = kPi;
}

// Cross the slope, one way and then the other on alternate walks.
bool seen(Play g, double x, int way) {
    watch(g, 840);
    g.put(x, 508 - way * 24);
    return g.wait(0.5, [&] {
        const Beast& wolf = g.wolves.front();
        check(g.is_in_view(wolf, g.hero) == g.is_in_view(g.hero, wolf), "both see the same edge");
        return wolf.sign == Beast::kSeen;
    }, {0, static_cast<double>(way)});
}

bool nose(Play g, double x, double wind) {
    g.blow(wind);
    watch(g, 824);
    g.put(x, 508);
    check(!g.is_in_view(g.hero, g.wolves.front()), "the nose is behind the crest");
    g.wait(1.9, [&] { return g.wolves.front().sign != Beast::kNothing; });
    return g.wolves.front().sign == Beast::kSmelled;
}

bool ear(Play g, double x) {
    watch(g, 840);
    g.put(x - 170, 508);
    g.hero.dir = 0;
    g.press(button(&Input::stone));
    g.wait(1, [&] { return g.wolves.front().sign != Beast::kNothing; });
    check(!g.heard.empty() && g.heard.front().x < 800, "the stone lands on her side of the crest");
    return g.wolves.front().sign == Beast::kHeard;
}

struct LineReached {
    int count = 0;
    double seconds = 0;

    void add(int step) {
        count += step < 300;
        seconds += step / 60.0;
    }
};

// Three cells to each line. If it never gets there, count the whole five seconds.
void spark(Play g, LineReached& up, LineReached& down) {
    g.wolves.clear();
    g.put(600, 508);
    check(g.kindle(1020, 508, 3, 0) == 1, "one spark in the middle of the slope");
    int first_up = 300, first_down = 300;
    for (int step = 1; step < 300 && (!g.burning.empty() || !g.smoke.empty() || !g.embers.empty()) && (first_up == 300 || first_down == 300); step++) {
        g.press();
        for (const int cell : g.burning) {
            const double x = g.land.middle(cell).x;
            if (x >= 1044 && first_up == 300) first_up = step;
            if (x <= 996 && first_down == 300) first_down = step;
        }
    }
    up.add(first_up);
    down.add(first_down);
}

void tries(const char* hour, double clock) {
    int flat = 0, before = 0, on = 0, behind = 0, against = 0, smelled = 0, heard = 0;
    LineReached east, west, up, down;
    for (int seed = 1; seed <= 40; seed++) {
        Play g(31 * seed);
        g.start_heath();
        hill(g.land);
        g.clock = clock;
        g.blow(kPi / 2);
        g.wind.phase = Wind::kLull, g.wind.strong = 0.03;
        g.wolves.resize(1);
        g.people.clear(), g.sheep.clear(), g.dog.there = false;
        const double offset = 8 * g.dice.roll() - 4;
        const int way = seed % 2 ? 1 : -1;
        before += seen(g, 816 + offset, way);
        on += seen(g, 800, way);
        behind += seen(g, 768 + offset, way);
        smelled += nose(g, 768 + offset, 0);
        against += nose(g, 768 + offset, kPi);
        heard += ear(g, 768 + offset);
        spark(g, up, down);
        g.land.high.clear();
        flat += seen(g, 768 + offset, way);
        spark(g, east, west);
    }
    printf("%s. Seen on level ground %d, before %d, on %d, behind %d. Smelled %d with, %d against, heard %d.\n", hour, flat, before, on, behind, smelled, against, heard);
    printf("%s. Level east %d (%.2f s), west %d (%.2f s). Uphill %d (%.2f s), downhill %d (%.2f s).\n", hour,
           east.count, east.seconds / 40, west.count, west.seconds / 40, up.count, up.seconds / 40, down.count, down.seconds / 40);
    check(flat == 40 && before == 40 && on == 40 && behind <= 10, "the way behind the crest hides her");
    check(smelled > against, "the wind can still give her away");
    check(heard == 40, "a crest lets the sound of the stone through");
    check(up.count > down.count && up.seconds < down.seconds && up.seconds < east.seconds, "the fire reaches uphill more often and sooner");
}
}  // namespace

int main() {
    tries("Morning", 0.14);
    tries("Noon", 0.30);
    tries("Dusk", 0.56);
    tries("Night", 0.75);
    return beyond::result();
}
