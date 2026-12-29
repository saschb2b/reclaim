#include "game/bench_walk.h"
#include "system_checks.h"

using namespace reclaim;
using beyond::check;

namespace {

// Count only sounds strictly before the first touch, on the actual bend in the yard.
void passage() {
    Bench b;
    auto& h = b.game.hero;
    constexpr double stride = 98. / 60;
    int caught = 0;
    for (int start = 0; start < 40; start++) for (int foot : {0, 1}) for (int frame = 0; frame < 19; frame++) {
        b.game.puffs.clear();
        h.x = Bench::kBench.x - 23 - start * stride / 40;
        h.y = Bench::kSeat.y - 80 - (39 - start) * stride / 40;
        h.walked = (foot * 0.5 + frame / 38.) * Hero::kCycle;
        h.stride = frame * stride;
        Ear ear;
        bool twice = false;
        for (int i = 0; i < 100 && !b.near(); i++) {
            b.game.events.clear();
            b.game.step(1. / 60, h.y < Bench::kSeat.y + 27 ? Input{0, 1} : Input{1, 0});
            if (!b.near() && ear.listen(b.game.heard, b.gran, true, 1. / 60) == Ear::kFound) twice = true;
        }
        check(b.near(), "the bend leads to the bench");
        caught += twice;
    }
    printf("At the trough, two sounds before the touch %d/1520.\n", caught);
    check(caught == 1520, "either foot gives her away");
}

void listen() {
    Ear ear;
    Body gran;
    const Noise step{30, 0, 60}, stone{0, 40, 140, true};
    check(ear.listen({step}, gran, true, 0) == Ear::kFirst && !ear.follows, "one step to listen");
    check(ear.listen({step}, gran, true, Ear::kSpell) == Ear::kFirst, "a wait breaks the pair");
    check(ear.listen({step}, gran, true, 0.3) == Ear::kFound, "the second gives the place away");
    check(ear.listen({stone, step}, gran, true, 0.3) == Ear::kKnock, "the stone draws her ear");
    check(ear.listen({step}, gran, true, 1) == Ear::kQuiet && ear.at.y == 40, "she still listens to the pile");
    check(ear.listen({step}, gran, true, 0.6) == Ear::kFirst, "after the knock a new first step");
}

void play(Bench::Round round, BenchWalk::Way way, const char* name) {
    int won = 0, total = 0;
    for (int seed = 1; seed <= 40; seed++) {
        Bench b(seed);
        if (round != Bench::kSix) b.begin(round);
        b.game.hero.stride = 30. * (seed - 1) / 40;
        BenchWalk hand;
        int steps = 0;
        while (steps++ < 1500 && b.round == round && !b.back) b.step(hand.press(b, way));
        if (b.round != round) won++;
        else if (way != BenchWalk::kStraight && way != BenchWalk::kStraw && seed <= 2)
            printf("%s seed %d: at %.1f %.1f, %s, leg %d\n", name, seed, b.game.hero.x, b.game.hero.y, b.line.c_str(), hand.leg);
        if (way == BenchWalk::kStraight || way == BenchWalk::kStraw) {
            check(b.caught == (way == BenchWalk::kStraight ? Bench::kJam : Bench::kFeet), "she gives the right reason");
            int waits = 0;
            while (b.back && waits < 180) {
                b.step({});
                waits++;
                check(b.game.fits(b.game.hero.x, b.game.hero.y, 5, Rules::kAsHero), "runs clear of the beans and the pile");
            }
            check(!b.back && waits < 180 && b.game.hero.x == Bench::kGate.x, "back before three seconds");
        }
        if (way == BenchWalk::kThrowAtWood) check(b.woodpile, "she turns to the wood pile");
        if (way == BenchWalk::kTurn) check(b.prints.size() == 3, "one print for each look");
        if (way == BenchWalk::kStill) check(b.prints.empty(), "no looks, no single prints");
        if (round == Bench::kGrown) check(b.cup == (way != BenchWalk::kTouch), "only a touch breaks the cup");
        total += steps;
    }
    printf("%s %d/40, mean %.2f seconds\n", name, won, total / 2400.);
    check(won == (way == BenchWalk::kStraight || way == BenchWalk::kStraw ? 0 : 40), name);
}

}  // namespace

int main() {
    listen();
    passage();
    play(Bench::kSix, BenchWalk::kStraight, "Six, with the wind");
    play(Bench::kSix, BenchWalk::kStraw, "Six, across straw");
    play(Bench::kSix, BenchWalk::kSweepOnce, "Six, sweep");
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
