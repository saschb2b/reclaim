// A sheltered path, the still air beside the house and two whole days of wind.
#include "play.h"

using namespace reclaim;
using beyond::check;

namespace {

void hill() {
    Play g(1);
    g.start_heath();
    g.blow(0);
    Land& l = g.land;
    const auto bank = [&](int run) {
        l.high.clear();
        for (int row = 0; row <= l.rows; row++) for (int col = 0; col <= l.columns; col++) {
            l.high.push_back(static_cast<float>(24 * clamp((640.0 - col * kCell) / run, 0, 1)));
        }
    };
    bank(16);
    check(g.gust(736, 780) < 0.1 && g.gust(816, 780) > 0.5, "a steep back shelters about seven heights");
    check(g.gust(592, 780) > 0.5, "exposed on top");
    g.blow(kPi);
    check(g.gust(736, 780) > 0.5, "a turn opens the sheltered side");
    g.blow(0);
    bank(144);
    check(g.gust(672, 780) > 0.5, "no long calm on an easy slope");
}

// A saved journey starts with a bare map. Nobody calls start_heath or start_home.
void loaded() {
    Play g(1);
    g.blow(0);
    g.land = make_home();
    check(g.gust(396, 176) < 0.1, "the house shelters the yard after loading");
    g.land = make_heath();
    check(g.gust(856, 330) < 0.1, "rocks still shelter the heath after loading");
}

void walls() {
    Play g(1);
    g.start_heath();
    g.blow(0);
    check(g.gust(856, 330) < 0.1 && g.gust(900, 330) > 0.5, "short calm behind a rock");
    check(g.gust(256, 742) < 0.1 && g.gust(312, 742) > 0.5, "short calm behind the house");
    check(g.wind_at(256, 742).x < 8, "one wind for leaves, sparks and scent");
    g.put(256, 742);
    g.press();
    g.hero.sits = true;
    g.run(3);
    check(g.puffs.size() == 1 && length(g.puffs[0].x - 256, g.puffs[0].y - 742) < 12, "one scent hangs in still air");
    g.run(1.3);
    check(g.puffs.empty(), "even in the calm it fades");
    for (Point place : {Point{820, 330}, Point{208, 742}, Point{1560, 760}}) {
        g.start_heath();
        g.blow(0);
        g.put_near(place.x - 84, place.y);
        g.run(2);
        check(!g.puffs.empty() && std::all_of(g.puffs.begin(), g.puffs.end(), [&](const Puff& p) { return p.x < place.x; }),
              "no scent through a rock or wall");
    }
}

void turns() {
    Play g(11);
    g.start_heath();
    int day = 0, west = 0, night = 0, east = 0, dawns = 0, dusks = 0, surprises = 0;
    double warned = -10;
    for (int i = 0; i < 4 * kDay * 60; i++) {
        const double before = g.wind.a;
        g.press();
        if (g.is_night()) night++, east += std::cos(g.wind.a) < -0.5;
        else day++, west += std::cos(g.wind.a) > 0.5;
        for (const Event& e : g.events) if (e.kind == Event::kLull) warned = g.time;
        if (before == g.wind.a) continue;
        check(g.time - warned >= 4.99 && g.time - warned < 5.05, "five quiet seconds before every turn");
        if (std::abs(g.clock - 0.56) < 0.001 && g.wind.a == kPi) dusks++;
        else if (std::abs(g.clock - 0.94) < 0.001 && g.wind.a == 0) dawns++;
        else surprises++;
    }
    printf("From the west %.1f%% by day, from the east %.1f%% by night. %d other turns\n", 100.0 * west / day, 100.0 * east / night, surprises);
    check(dawns == 4 && dusks == 4 && surprises, "dawn and dusk turn the wind, sometimes it turns between");
    check(west * 3 > day * 2 && east * 3 > night * 2, "a wind one can learn");

    g.sleep_until(0.62);
    g.run(3);
    check(g.wind.a == kPi && g.wolves[2].wind == 0, "wake after dusk with the pack still in the old lee");
    g.sleep_until(0.04);
    g.run(3);
    check(g.wind.a == 0, "wake after dawn in the west wind");

    g.start_home();
    g.run(kDay);
    check(g.wind.a == kPi && g.wind.phase == Wind::kBlows, "her lesson waits for her");
}

}  // namespace

int main() {
    hill();
    loaded();
    walls();
    turns();
    return beyond::result();
}
