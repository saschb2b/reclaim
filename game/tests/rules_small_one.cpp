// The small one walks with her for an hour, and nobody helps it. The rest of the heath must not notice that it is there.
#include <string>

#include "game/rules/small_one.h"
#include "play.h"

using namespace reclaim;
using beyond::check;

namespace {

// All of a moment that a player could notice, and the dice, which remember everything else.
bool is_same(const Rules& a, const Rules& b) {
    const auto body = [](const Body& one, const Body& two) { return one.x == two.x && one.y == two.y && one.dir == two.dir; };
    const auto all = [&](const auto& ones, const auto& twos) { return std::equal(ones.begin(), ones.end(), twos.begin(), twos.end(), body); };
    return body(a.hero, b.hero) && a.hero.hp == b.hero.hp && a.dice.seed() == b.dice.seed() && a.breezes.seed() == b.breezes.seed() && a.wind.a == b.wind.a && a.wind.strong == b.wind.strong &&
           a.puffs.size() == b.puffs.size() && a.burning == b.burning && a.land.grass == b.land.grass && a.events.size() == b.events.size() && all(a.wolves, b.wolves) && all(a.sleepers, b.sleepers) &&
           all(a.people, b.people) && all(a.sheep, b.sheep) && body(a.dog, b.dog) && a.clock == b.clock && a.saying.text == b.saying.text;
}

// Anything is pressed at any time, once with it and once without.
void leaves_all_as_it_is() {
    int steps = 0, there = 0;
    for (int seed = 1; seed <= 6; seed++) {
        Rules with(seed), without(seed);
        with.start_heath(seed % 2 == 0), without.start_heath(seed % 2 == 0);
        SmallOne small;
        uint32_t r = static_cast<uint32_t>(seed) * 7919u;
        const auto dice = [&] { r = r * 1103515245u + 12345u; return r / 4294967296.0; };
        double dir = 0;
        bool same = true;
        for (int k = 0; k < 90 * 60 && same; k++, steps++) {
            if (dice() < 0.02) dir = dice() * kTau;
            Input in;
            in.x = std::cos(dir), in.y = std::sin(dir);
            in.sweep = dice() < 0.04, in.stone = dice() < 0.03, in.ember = dice() < 0.01, in.roll = dice() < 0.02, in.act = dice() < 0.03, in.hold = dice() < 0.5;
            with.events.clear(), without.events.clear();
            with.step(1.0 / 60, in), without.step(1.0 / 60, in);
            small.step(with, 1.0 / 60);
            there += small.is_there;
            same = is_same(with, without);
        }
        check(same, "the heath goes on as if it were not there, seed " + std::to_string(seed));
    }
    check(there == steps, "and it was there all the time");
    printf("The same with it and without it in %d of %d steps\n", there, steps);
}

struct Counted {
    double all = 0, stands = 0, lee = 0, exposed = 0, blocks = 0, in_her = 0, longest_block = 0, far = 0, longest_far = 0, sunk = 0, still = 0, rests = 0;
    int bad = 0, hidden = 0, in_grass = 0, says = 0, calls[SmallOne::kCalls] = {}, too_soon = 0, mute = 0, short_ = 0, broken_off = 0, in_a_run = 0;
};

// She goes from place to place, waits, sweeps, and never looks after it.
struct Walk : Play {
    using Play::Play;
    SmallOne small;
    Counted n;
    double blocks = 0, far = 0, showed = 0, went = 0;
    int called = 0;
    double spoke = -99;
    Point was;
    SmallOne::Does did = SmallOne::kKeeps;

    void begin() {
        drive = [this](Input in) {
            events.clear();
            step(1.0 / 60, in);
            small.step(*this, 1.0 / 60);
            count();
        };
    }
    void count() {
        constexpr double dt = 1.0 / 60;
        if (panel.open() || cut.on() || dead > 0) return;
        n.all += dt;
        went += (length(hero.x - was.x, hero.y - was.y) / dt - went) * 0.1, was = {hero.x, hero.y};
        if (small.does != did) {
            const bool speaks = small.does == SmallOne::kTurns || small.does == SmallOne::kShows || small.does == SmallOne::kWarns;
            const Point from = small.does == SmallOne::kShows ? small.at : Point{small.x, small.y};  // It goes there first.
            n.says += speaks, n.hidden += speaks && (!SmallOne::is_seen(land, from.x, from.y) || (small.does != SmallOne::kShows && SmallOne::is_behind(hero, from.x, from.y)));
            n.in_grass += speaks && SmallOne::grass_before(land, from.x, from.y) > 0.75;
            n.in_a_run += small.does == SmallOne::kShows && went > 70;
            if (did == SmallOne::kShows) {
                const Point thing = small.showing();
                const Point to{thing.x - hero.x, thing.y - hero.y};
                const double off = length(to.x, to.y);
                const bool is_turned = std::cos(turn(hero.dir, std::atan2(to.y, to.x))) > 0.6, is_danger = small.does == SmallOne::kSunk || small.does == SmallOne::kWarns;
                n.broken_off += is_danger, n.short_ += !is_danger && !is_turned && off < (hero.still > 1 ? 150 : 480) && showed < 15;
            }
            did = small.does, showed = 0;
        }
        if (small.calls != called) {  // what one hears of it
            n.calls[small.call]++, called = small.calls;
            n.too_soon += small.call != SmallOne::kIsAfraid && n.all - spoke < SmallOne::kHoldsBack - 0.1;
            n.mute += small.does == SmallOne::kSunk || small.does == SmallOne::kLies;
            spoke = n.all;
        }
        if (small.does == SmallOne::kShows && !small.walks) showed += dt;
        if (small.does == SmallOne::kSunk) {
            n.sunk += dt, blocks = far = 0;
            return;
        }
        const double across = small.x - hero.x, down = small.y - hero.y, away = length(across, down);
        const double ahead = across * std::cos(hero.dir) + down * std::sin(hero.dir), aside = std::fabs(down * std::cos(hero.dir) - across * std::sin(hero.dir));
        const bool is_before = (hero.moves || hero.sweep > 0) && ahead > 0 && ahead < 26 && aside < 8;
        blocks = is_before ? blocks + dt : 0, n.blocks += is_before ? dt : 0, n.longest_block = std::max(n.longest_block, blocks);
        n.in_her += away < 7 ? dt : 0;
        far = away > 60 && small.does != SmallOne::kShows ? far + dt : 0, n.far += far > 0 ? dt : 0, n.longest_far = std::max(n.longest_far, far);
        if (hero.still > 2) {
            n.rests += dt, n.still += small.walks ? 0 : dt;
            if (small.does == SmallOne::kKeeps && wind.phase == Wind::kBlows && wind.strong > 0.5 && gust(hero.x, hero.y) > 0.3) {
                n.exposed += dt;
                n.lee += std::fabs(turn(std::atan2(down, across), wind.a)) < 0.8 && away < 30 ? dt : 0;
            }
        }
        if (!fits(small.x, small.y, 2, kOnFoot) || !std::isfinite(small.x)) n.bad++;
    }
};

struct Said {
    int all = 0, in_grass = 0;
};

Said an_hour(bool is_quiet) {
    Walk g(5);
    g.start_heath(true);
    g.begin();
    if (is_quiet) g.wolves.clear(), g.sleepers.clear();
    uint32_t r = 78;
    const auto dice = [&] { r = r * 1103515245u + 12345u; return r / 4294967296.0; };
    int ways = 0;
    while (g.n.all < 3600 && ways < 400) {
        const double x = 120 + dice() * 1680, y = 120 + dice() * 900;
        if (!g.fits(x, y, 8, Rules::kAsHero)) continue;
        ways++;
        g.walk(x, y, true, false, 14);
        if (dice() < 0.3) g.press(button(&Input::sweep));
        g.run(2 + 9 * dice());
    }
    const Counted& n = g.n;
    const auto part = [](double a, double b) { return b > 0 ? 100 * a / b : 0; };
    printf("An hour %s, %d ways: in her lee %.0f%% of the time that she stands in the wind, still %.0f%% of the time that she stands\n", is_quiet ? "without the pack" : "through every pack", ways, part(n.lee, n.exposed), part(n.still, n.rests));
    printf("Before her feet %.1f s in all, %.2f s at the longest. Inside her %.1f s. Too far away %.1f s, %.1f s at the longest. In the ground %.0f s, %d times\n", n.blocks, n.longest_block, n.in_her, n.far, n.longest_far, n.sunk, g.small.said[SmallOne::kSunk]);
    printf("It said: the wind will turn %d, there %d, something is wrong %d\n", g.small.said[SmallOne::kTurns], g.small.said[SmallOne::kShows], g.small.said[SmallOne::kWarns]);
    printf("Of %d sayings %d in high grass\n", n.says, n.in_grass);
    printf("Half hidden as it began to say something %d, in a run %d. \"There\" was cut short %d times, and %d times because of danger\n", n.hidden, n.in_a_run, n.short_, n.broken_off);
    printf("One heard: found you %d, sees it %d, afraid %d, well %d\n", n.calls[SmallOne::kFoundYou], n.calls[SmallOne::kSeesIt], n.calls[SmallOne::kIsAfraid], n.calls[SmallOne::kIsWell]);
    check(n.too_soon == 0, "it does not call twice within ten seconds, " + std::to_string(n.too_soon));
    check(n.mute == 0, "and never under the ground or as a lump");
    check(n.calls[SmallOne::kFoundYou] > 0 && n.calls[SmallOne::kSeesIt] > 0 && (is_quiet || n.calls[SmallOne::kIsAfraid] > 0), "one hears when it comes back, when it has found something and when it is afraid");
    check(n.hidden == 0, "whoever says something is seen");
    check(n.in_a_run == 0, "it does not begin to show something to somebody who runs");
    check(n.short_ == 0, "it shows it until she has turned to it or is far away");
    check(n.bad == 0, "it always stands somewhere, bad " + std::to_string(n.bad));
    check(part(n.lee, n.exposed) > 85, "it keeps to her lee");
    check(part(n.still, n.rests) > 60, "it rests when she rests");
    check(n.longest_block < 0.5, "it gets out of her way");
    check(n.longest_far < 3, "it finds back");
    const int told = g.small.said[SmallOne::kShows] + g.small.said[SmallOne::kWarns];
    check(told <= (is_quiet ? 40 : 100), "it does not talk all the time, " + std::to_string(told));
    check(!is_quiet || (g.small.said[SmallOne::kSunk] <= 3 + g.small.said[SmallOne::kShows] && !g.small.said[SmallOne::kWarns]), "nothing is wrong when nobody is there");
    return {n.says, n.in_grass};
}

// The wind has not turned yet, and it stands there already.
void tells_the_turn() {
    Walk g(1);
    g.start_heath();
    g.begin();
    g.wolves.clear(), g.sleepers.clear();
    g.put(1000, 700);
    g.blow(0);
    g.run(6);
    check(g.small.x > g.hero.x + 8, "west wind: it sits to the east of her");
    g.wind.to = kPi, g.wind.next = g.wind.t + 9;
    double early = 0;
    for (int i = 0; i < 30 * 60 && g.wind.a == 0; i++) {
        g.press();
        if (g.small.x < g.hero.x - 8 && !g.small.walks) early += 1.0 / 60;
    }
    printf("It is on the other side %.1f s before the wind\n", early);
    check(early > 8, "it says so before the lull");
    g.run(7);
    check(g.small.x < g.hero.x - 8 && g.small.does == SmallOne::kKeeps && g.small.said[SmallOne::kTurns] == 1, "and is right, and says it once");
}

void keeps_up() {
    Walk g(1);
    g.start_heath();
    g.begin();
    g.wolves.clear(), g.sleepers.clear();
    g.put(900, 680);
    g.run(6);
    double farthest = 0;
    for (int i = 0; i < 9 * 60; i++) {
        Input in{i / 90 % 2 ? -1.0 : 1.0, 0};
        in.run = true;
        g.press(in);
        farthest = std::max(farthest, length(g.small.x - g.hero.x, g.small.y - g.hero.y));
    }
    printf("She runs to and fro, and it is %.0f from her at most\n", farthest);
    check(farthest < 60 && g.small.up >= 1, "it keeps up with her when she runs");
}

void warns_once() {
    Walk g(1);
    g.start_heath();
    g.begin();
    g.sleepers.clear();
    g.wolves.resize(1);
    Beast& wolf = g.wolves[0];
    g.put(1000, 700);
    g.blow(kPi / 2);
    g.run(3);
    wolf.x = wolf.post.x = 1160, wolf.y = wolf.post.y = 700, wolf.wind = g.wind.a, wolf.dir = 0, wolf.state = Beast::kRest;
    g.run(2);
    check(g.small.said[SmallOne::kWarns] == 1 && g.small.x < g.hero.x - 5, "it hides behind her from somebody she may not have seen");
    g.run(20);
    check(g.small.said[SmallOne::kWarns] == 1, "once");
    wolf.state = Beast::kChase, wolf.has_aim = true, wolf.aim = {1000, 700}, wolf.suspects = 1.2;
    g.run(1);
    check(g.small.does == SmallOne::kSunk && g.small.up <= 0, "in a hunt it is gone");
    g.wolves.clear();
    g.run(6);
    check(g.small.does != SmallOne::kSunk && g.small.up == 1 && length(g.small.x - g.hero.x, g.small.y - g.hero.y) < 90, "and then it is there again");
}

// Dry it is a piece of the ground. A sip wakes it, and only if she stays with it.
void wakes_for_her() {
    Walk g(1);
    g.start_heath();
    g.begin();
    g.wolves.clear(), g.sleepers.clear();
    g.put(1000, 700);
    g.small.dry_out();
    g.press();
    const Point lay{g.small.x, g.small.y};
    check(g.small.does == SmallOne::kLies && g.small.water == 0 && length(lay.x - g.hero.x, lay.y - g.hero.y) < 40, "it lies near her as a lump, and is dry");
    g.walk(1100, 700);
    g.run(20);
    check(g.small.does == SmallOne::kLies && g.small.x == lay.x && g.small.y == lay.y, "it lies there as long as nobody is with it");
    g.walk(lay.x + 12, lay.y + 8);
    double waited = 0;
    for (; g.small.does == SmallOne::kLies && waited < 10; waited += 1.0 / 60) g.press();
    g.run(3);  // One eye is open by now.
    check(g.small.does == SmallOne::kWakes && std::sin(g.small.dir) > 0.7, "one sees its face from the south, wherever she stands");
    g.run(SmallOne::kWaking - 2.8);
    printf("She stands beside it for %.1f s, and %.1f s later it is somebody, with %.2f of its water\n", waited, SmallOne::kWaking, g.small.water);
    check(waited < 3 && g.small.does == SmallOne::kKeeps && std::fabs(g.small.water - SmallOne::kSip) < 0.01, "a sip, and it gets up");
    check(std::cos(turn(g.small.dir, std::atan2(g.hero.y - g.small.y, g.hero.x - g.small.x))) > 0.8, "and looks at her");
    g.walk(1150, 720);
    check(length(g.small.x - g.hero.x, g.small.y - g.hero.y) < 60, "from now on it goes with her");
}

// Somebody else still lies there. It gets hold of that one and moves it by a hand's width at a time, until somebody picks that one up.
void pulls_the_other() {
    Walk g(1);
    g.start_heath();
    g.begin();
    g.wolves.clear(), g.sleepers.clear();
    g.put(1000, 700);
    g.run(2);
    SmallOne other;
    other.dry_out(), other.is_there = true, other.x = g.small.x + 16, other.y = g.small.y + 6;
    const Point lay{other.x, other.y}, camp{lay.x - 200, lay.y};
    g.small.help(&other, camp);
    double waited = 0;
    for (; g.small.pulling() <= 0 && waited < 10; waited += 1.0 / 60) g.press();
    const double to_it = length(g.small.x - other.x, g.small.y - other.y);
    g.run(3 * SmallOne::kPulling);
    const double went = lay.x - other.x, now = length(g.small.x - other.x, g.small.y - other.y);
    printf("It has hold of the other one after %.1f s, and has moved it by %.1f when it has pulled three times\n", waited, went);
    check(waited < 3 && std::fabs(went - 3 * SmallOne::kPull) < 0.2 && std::fabs(other.y - lay.y) < 1, "it pulls the other one towards the camp");
    check(std::fabs(now - to_it) < 1 && std::cos(turn(g.small.dir, std::atan2(other.y - g.small.y, other.x - g.small.x))) > 0.9, "and keeps its face to that one");
    other.is_there = false;
    g.run(0.2);
    check(g.small.does != SmallOne::kPulls, "she has picked that one up, and it lets go");
}

// The wind dries out whoever lies in it, and she keeps it off.
void is_calm_behind_her() {
    Walk g(1);
    g.start_heath();
    g.begin();
    g.wolves.clear(), g.sleepers.clear();
    g.put(1000, 655);
    g.small.is_there = true;
    const auto blown = [&](double ahead, double aside) {
        g.blow(0), g.wind.strong = 1;
        g.small.x = g.hero.x + ahead, g.small.y = g.hero.y + aside;
        return g.small.blown(g);
    };
    const double behind = blown(14, 0), before = blown(-14, 0), beside = blown(0, 20), far = blown(50, 0);
    printf("The wind at it: behind her %.2f, before her %.2f, beside her %.2f, far behind her %.2f\n", behind, before, beside, far);
    check(behind < 0.2 && before > 0.5 && beside > 0.5 && far > 0.5, "only close behind her it is calm");
}

// A jar stands on the ground. It gives some of its water, once, and never all of it.
void gives_to_the_jar() {
    Walk g(1);
    g.start_heath();
    g.begin();
    g.wolves.clear(), g.sleepers.clear();
    g.put(1000, 700);
    g.blow(0);
    g.run(6);
    const auto stands_there = [&](double seconds) {
        double nearest = 1e9;
        for (int i = 0; i < seconds * 60; i++) {
            g.hero.jar = false, g.jar = {true, {g.hero.x + 12, g.hero.y + 9}};
            g.press();
            if (g.small.giving() > 0) nearest = std::min(nearest, length(g.small.x - g.jar.at.x, g.small.y - g.jar.at.y));
        }
        return nearest;
    };
    const double near = stands_there(9);
    printf("It gives its water %.1f from the jar, and keeps %.2f\n", near, g.small.water);
    check(near < 9.5 && g.small.said[SmallOne::kGives] == 1 && std::fabs(g.small.water - (1 - SmallOne::kGift)) < 0.01, "it goes there and gives a little");
    stands_there(20);
    check(g.small.said[SmallOne::kGives] == 1, "once in an evening");
    for (int evening = 0; evening < 8; evening++) g.run(401), stands_there(9);
    check(g.small.water > 0.05, "and never its last drop, " + std::to_string(g.small.water));
}

void sleeps_beside_her() {
    Walk g(1);
    g.start_heath();
    g.begin();
    g.wolves.clear(), g.sleepers.clear();
    g.put(1000, 700);
    g.blow(0);
    bool slept = false;
    for (int i = 0; i < 40 * 60 && !slept; i++) g.press(), slept = g.small.does == SmallOne::kSleeps;
    check(slept, "when she rests it falls asleep");
    g.walk(1060, 700);
    check(g.small.does != SmallOne::kSleeps && length(g.small.x - g.hero.x, g.small.y - g.hero.y) < 60, "and she never has to wait for it");
}

}  // namespace

int main() {
    wakes_for_her();
    pulls_the_other();
    is_calm_behind_her();
    gives_to_the_jar();
    sleeps_beside_her();
    leaves_all_as_it_is();
    tells_the_turn();
    keeps_up();
    warns_once();
    // It says about fifty things in a quiet hour. That is too few to judge, so both hours count together.
    const Said hunted = an_hour(false), quiet = an_hour(true);
    check((hunted.in_grass + quiet.in_grass) * 6 < hunted.all + quiet.all, "and seldom stands in high grass");
    return beyond::result();
}
