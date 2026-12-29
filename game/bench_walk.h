// The same buttons in the film and in the test. The walker knows where the goat eats.
#pragma once

#include "game/rules/bench.h"

namespace reclaim {

struct BenchWalk {
    enum Way { kStraight, kStraw, kSweepOnce, kWait, kThrowAtWood, kLeave, kTouch, kRacket, kStand, kTurn, kStill };
    int leg = 0, pause = 0;
    Input press(const Bench& b, Way way) {
        const Hero& h = b.game.hero;
        const double x = h.x - Bench::kBench.x, y = h.y - Bench::kSeat.y;
        Input in;
        if (way == kStraight) {
            in.x = -1;
            in.act = true;
            return in;
        }
        if (way == kLeave) return y < -1 ? Input{0, 1} : Input{1, 0};
        if (way == kTurn) {
            const double t = b.elapsed;
            return {(t > 1 && t < 2.3) || (t > 3 && t < 4.2) || (t > 5 && t < 6.5) ? 1. : 0., 0};
        }
        if (way == kStill) return {};
        if (b.round == Bench::kGrown) {
            if (way == kRacket && b.noticed && x < 82) return {1, 0};
            if (!b.near() && !b.noticed) return {-1, 0};
            if (way == kRacket) in.sweep = true;
            if (way == kTouch) in.act = true;
            return in;
        }
        if (pause > 0) {
            pause--;
            return {};
        }
        if (way == kWait && b.ear.left > 0) return {};
        if (leg == 0) {
            if (y > -80) return {0, -1};
            leg++;
        }
        if (leg == 1) {
            if (x > -23) return {-1, 0};
            leg++;
        }
        if (leg == 2) {
            if (way == kThrowAtWood) {
                if (y < -44) return {0, 1};
                in.stone = true;
                pause = 32;
            }
            if (way == kSweepOnce) {
                if (y < -8) return {0, 1};
                if (b.ear.left > 0) return {};
                in.sweep = true;
                pause = 100;
            }
            leg++;
            if (in.stone || in.sweep) return in;
        }
        if (leg == 3) {
            if (y < 27) return {0, 1};
            leg++;
        }
        if (b.near()) in.act = true;
        else in.x = 1;
        return in;
    }
};

}  // namespace reclaim
