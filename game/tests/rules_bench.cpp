#include "game/bench_walk.h"
#include "system_checks.h"

using namespace reclaim;
using beyond::check;

namespace {

// Start on either foot at each possible stride. On the open ground she can cut in as
// soon as she can touch the bench, or come round to Gran's front before reaching out.
void passage() {
    Bench b;
    auto& h = b.game.hero;
    constexpr double stride = 98. / 60;
    for (int way = 0; way < 3; way++) {
        int twice = 0;
        for (int start = 0; start < 40; start++) for (int foot : {0, 1}) for (int frame = 0; frame < 19; frame++) {
            b.game.puffs.clear();
            const double offset = start * stride / 40;
            h.x = Bench::kSeat.x + (way == 0 ? 110 : way == 1 ? -41 : -110) - offset;
            h.y = Bench::kSeat.y + (way == 0 ? -26 : way == 1 ? 74 : 0);
            h.walked = (foot * 0.5 + frame / 38.) * Hero::kCycle;
            h.stride = frame * stride;
            Ear ear;
            bool found = false;
            for (int i = 0; i < 100 && !b.near(); i++) {
                b.game.events.clear();
                b.game.step(1. / 60, way == 0 ? Input{-1, 0} : h.y > Bench::kSeat.y + 1 ? Input{0, -1} : Input{1, 0});
                if (!b.near() && ear.listen(b.game.heard, b.gran, false, 1. / 60) == Ear::kFound) found = true;
            }
            check(b.near(), "the open way reaches the bench");
            twice += found;
        }
        printf("%s, two sounds before a touch %d/1520.\n", way == 0 ? "North" : way == 1 ? "South" : "West", twice);
    }
}

void one_foot() {
    Bench b;
    b.begin(Bench::kSwapped);
    for (int i = 0; i < 53; i++) b.step({});
    const double x = b.gran.x, phase = b.creep.phase;
    for (int i = 0; i < 120; i++) b.step({1, 0});
    check(b.gran.x == x && b.creep.phase == phase && b.creep.frozen > 1.99, "a look holds her in mid step");
    check(b.prints.size() == 1 && b.prints.front().foot.x == x && b.prints.front().when < 1, "one print at the first turn");
    b.step({});
    check(b.gran.x < x && !b.creep.frozen, "she goes on as soon as the hat comes down");
}

void again() {
    Bench b;
    // Leave the broom mark, get caught on purpose and run back.
    auto& h = b.game.hero;
    h.x = Bench::kSeat.x - 50, h.y = Bench::kSeat.y;
    h.dir = 0;
    const auto at = [&] { return b.game.underfoot(Bench::kSeat.x - 32, Bench::kSeat.y); };
    check(at() == Footing::kStraw, "the way starts in straw");
    Input swing{1, 0};
    swing.sweep = true;
    b.step(swing);
    check(b.broom && at() == Footing::kEarth, "the broom makes a sound and leaves a bare strip");
    for (int i = 0; i < 30 && !b.back; i++) b.step({});
    for (int i = 0; i < 9; i++) b.step({1, 0});
    b.step(swing);
    check(b.back > 0, "Gran heard the second sweep");
    for (int i = 0; i < 180; i++) b.step({});
    check(!b.back && at() == Footing::kEarth, "the strip stays bare on the next try");
    b.begin(Bench::kAgain);
    check(at() == Footing::kEarth, "the wind can turn without undoing her work");
}

// A wider belt can only matter if a quiet footfall was within earshot.
void south() {
    int won[2]{};
    for (int seed = 1; seed <= 40; seed++) {
        for (int wide = 0; wide <= 1; wide++) {
            Bench b(seed);
            if (wide) b.game.land.each(Bench::kSeat.x, Bench::kSeat.y, 160, [&](int cell, double, double y) {
                if (y > Bench::kSeat.y) b.game.land.ground[static_cast<size_t>(cell)] = Ground::kStraw;
            });
            b.game.hero.stride = 30. * (seed - 1) / 40;
            BenchWalk hand;
            for (int i = 0; i < 900 && b.round == Bench::kSix && !b.back; i++) b.step(hand.press(b, BenchWalk::kStraw));
            won[wide] += b.round == Bench::kAgain;
        }
    }
    printf("South %d/40, with straw all the way south %d/40.\n", won[0], won[1]);
    check(won[0] < 8, "most hurry straight into her ear on the south bend");
}

void west() {
    int first = 0, after = 0, smells = 0;
    int ticks[2]{};
    for (int seed = 1; seed <= 40; seed++) {
        Bench b(seed);
        for (int n = 0; n < 2; n++) {
            const auto round = n ? Bench::kAgain : Bench::kSix;
            check(b.round == round, "the second try begins at six");
            b.game.hero.stride = 30. * (seed - 1) / 40;
            BenchWalk hand;
            for (int i = 0; i < 900 && b.round == round && !b.back; i++) {
                b.step(hand.press(b, BenchWalk::kWest));
                ticks[n]++;
            }
            if (!n) first += b.round == Bench::kAgain;
            else {
                after += b.round == Bench::kTwelve;
                smells += b.hat_away() && b.game.wind_at(b.gran.x, b.gran.y).x > 0;
            }
        }
        for (int i = 0; i < 120; i++) b.step({});
        check(b.round == Bench::kTwelve, "the hat goes to the gate and the story goes on");
    }
    printf("West %d/40 in %.2f seconds, after the turn %d/40 in %.2f seconds, Jam %d/40.\n", first, ticks[0] / 2400., after, ticks[1] / 2400., smells);
    check(first == 40 && !after && smells == 40, "the wind closes the long way");
}

void play(Bench::Round round, BenchWalk::Way way, const char* name) {
    int won = 0, total = 0;
    for (int seed = 1; seed <= 40; seed++) {
        Bench b(seed);
        if (round != Bench::kSix) b.begin(round);
        b.game.hero.stride = 30. * (seed - 1) / 40;
        BenchWalk hand;
        int steps = 0;
        while (steps < 1500 && b.round == round && !b.back) b.step(hand.press(b, way)), steps++;
        if (b.round != round) won++;
        else if (way != BenchWalk::kStraight && way != BenchWalk::kStraw && seed <= 2)
            printf("%s seed %d: at %.1f %.1f, %s, leg %d\n", name, seed, b.game.hero.x, b.game.hero.y, b.line.c_str(), hand.leg);
        if (way == BenchWalk::kStraight || (way == BenchWalk::kStraw && b.back)) {
            check(b.caught == (way == BenchWalk::kStraight ? Bench::kJam : Bench::kFeet), "she gives the right reason");
            int waits = 0;
            while (b.back && waits < 180) {
                b.step({});
                waits++;
                check(b.game.fits(b.game.hero.x, b.game.hero.y, 5, Rules::kAsHero), "runs clear of the wood and the fire");
            }
            check(!b.back && waits < 180 && b.game.hero.x == Bench::kClayGate.x, "back before three seconds");
        }
        if (way == BenchWalk::kThrowAtWood) check(b.woodpile, "she turns to the wood pile");
        if (way == BenchWalk::kTurn) check(b.prints.size() == 3, "one print for each look");
        if (way == BenchWalk::kStill) check(b.prints.empty(), "no looks, no single prints");
        if (round == Bench::kGrown) check(b.cup == (way != BenchWalk::kTouch), "only a touch breaks the cup");
        total += steps;
    }
    printf("%s %d/40, mean %.2f seconds\n", name, won, total / 2400.);
    if (way != BenchWalk::kStraw) check(won == (way == BenchWalk::kStraight ? 0 : 40), name);
}

void bucket() {
    Bucket one;
    one.at = {300, 250};
    one.knock(0);
    double most = 0, least = 0;
    for (int i = 0; i < 90; i++) one.step(1.0 / 60), most = std::max(most, one.leans()), least = std::min(least, one.leans());
    check(most > 0.1 && least < -0.04, "the bucket rocks to both sides");
    check(one.leans() == 0 && std::abs(one.at.x - 302) < 0.01 && one.at.y == 250, "and stands still two pixels further on");
}

void last_morning() {
    Bench b;
    b.open(State::kAutumn);
    check(b.game.gate == 0 && !Gate::is_open(b.game.land), "the gate is shut when the last morning begins");
    b.game.gate = 1;
    b.open(State::kAutumn);
    check(b.game.gate == 1 && Gate::is_open(b.game.land), "and stays open when one comes back to it");
    const Land& land = b.game.land;
    check(land.solid[static_cast<size_t>(land.at(kWoodPile.x, kWoodPile.y - 11))] && !land.solid[static_cast<size_t>(land.at(kWoodPile.x, kWoodPile.y - 19))], "nothing unseen behind the wood pile");
}

}  // namespace

int main() {
    bucket();
    last_morning();
    passage();
    west();
    south();
    again();
    one_foot();
    play(Bench::kSix, BenchWalk::kStraight, "Six, with the wind");
    play(Bench::kSix, BenchWalk::kStraw, "Six, across straw");
    play(Bench::kSix, BenchWalk::kSweepOnce, "Six, sweep");
    play(Bench::kSix, BenchWalk::kNorth, "Six, round by the house");
    play(Bench::kSix, BenchWalk::kWait, "Six, listen and wait");
    play(Bench::kTwelve, BenchWalk::kThrowAtWood, "Twelve, stone");
    play(Bench::kTwelve, BenchWalk::kLeave, "Twelve, gate");
    play(Bench::kGrown, BenchWalk::kTouch, "Grown, touch");
    play(Bench::kGrown, BenchWalk::kRacket, "Grown, noise");
    play(Bench::kGrown, BenchWalk::kStand, "Grown, wait");
    play(Bench::kSwapped, BenchWalk::kTurn, "Three trees");
    play(Bench::kSwapped, BenchWalk::kStill, "Still");
    return beyond::result();
}
