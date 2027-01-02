// The same buttons in the film and in the test. The walker knows the ground and sees Gran tip an ear.
#pragma once

#include "game/rules/bench.h"

namespace reclaim {

struct BenchWalk {
    enum Way { kStraight, kStraw, kWest, kNorth, kSweepOnce, kWait, kThrowAtWood, kLeave, kTouch, kRacket, kStand, kTurn, kStill };
    int leg = 0, pause = 0;
    Input press(const Bench& b, Way way) {
        const Hero& h = b.game.hero;
        const double x = h.x - Bench::kSeat.x, y = h.y - Bench::kSeat.y;
        Input in;
        if (way == kStraight) {
            in.x = -1;
            in.act = true;
            return in;
        }
        if (way == kLeave) return x < 488 || y >= 16 ? Input{1, 0} : Input{0, 1};
        if (way == kThrowAtWood && leg == 0) {
            // Go behind the house and come down on the far side of the bench.
            if (x > 0 && y > -164) return x < 196 ? Input{1, 0} : Input{0, -1};
            if (x > -87) return {-1, 0};
            leg++;
        }
        if (way == kThrowAtWood && leg == 1) {
            if (y < 55) return {0, 1};
            if (x < -42) return {1, 0};
            leg++;
        }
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
        if ((way == kWait || way == kNorth) && b.ear.left > 0) return {};
        if (leg == 0) {
            if (way == kNorth) {
                if (x > 183) {
                    if (y > -72) return {0, -1};
                    return {-1, 0};
                }
                if (y < -26) return {0, 1};
            } else if (y < 74) return {0, 1};
            leg++;
        }
        if (leg == 1) {
            if (x > (way == kWest ? -110 : -41)) return {-1, 0};
            leg++;
        }
        if (leg == 2) {
            if (way == kThrowAtWood) {
                if (y > 56) return {0, -1};
                in.x = 1;
                in.stone = true;
                pause = 32;
            }
            if (way == kSweepOnce) {
                if (y > 40) return {0, -1};
                if (b.ear.left > 0) return {};
                in.sweep = true;
                pause = 100;
            }
            leg++;
            if (in.stone || in.sweep) return in;
        }
        if (leg == 3) {
            if (std::abs(y) > 1) return {0, -sign(y)};
            leg++;
        }
        if (b.near()) in.act = b.game.gran.touch < 0;  // and let go, or her hand stays
        else in.x = 1;
        return in;
    }
};

// Come back once for jam, then stop at the sound of the straw. Run after the hat where it lands.
struct FirstGame {
    static constexpr int kLimit = 11 * 60 * 60;  // eleven minutes including the time to read each reply
    BenchWalk hands;
    int wait = 0;
    bool again = false;
    int wait_stone = 0, touched = 0, behind = 0, peeks = 0;
    int looks = 3;
    bool holds = false;
    int along = -1, watch = 0;
    Input follow(Point here, Point there) {
        const double x = there.x - here.x, y = there.y - here.y, far = length(x, y);
        if (far <= 3) {
            along++;
            watch = 0;
            return {};
        }
        return {x / far, y / far};
    }
    Input morning(const Rules& g) {
        const auto& h = g.hero;
        Input in;
        ++watch;
        if (h.sits) {
            if (watch < 200) in.x = looks && ((watch >= 50 && watch < 92) || watch > 150) ? 1 : 0;
            else in.act = true, watch = 0;
        } else if (!g.broom) {
            if (h.y < 286) in.x = in.y = 0.7;
            else if (watch > 60) in.act = true, watch = 0;
        } else if (along < 0) return follow({h.x, h.y}, {267, 263});
        else if (along < 4) {
            if (watch == 35) in.sweep = true, in.x = 1;
            if (watch > 70) return follow({h.x, h.y}, {298. + along * 32, 263});
        } else if (along < 9) {
            constexpr Point way[] = {{470, 260}, {470, 193}, {393, 191}, {290, 191}, {290, 172}};
            return follow({h.x, h.y}, way[along - 4]);
        } else if (!h.jar) {
            if (watch > 76) in.act = true, watch = 0;
        } else if (along < 12) {
            constexpr Point way[] = {{290, 190}, {320, 190}, {320, 176}};
            return follow({h.x, h.y}, way[along - 9]);
        } else if (!g.has_ember()) {
            if (watch > 55) in.act = true, watch = 0;
        } else if (along == 12) return follow({h.x, h.y}, {320, 191});
        else if (along == 13) return follow({h.x, h.y}, {402, 191});
        else if (!g.knife) {
            if (watch > 55) in.act = true, watch = 0;
        } else if (along == 14) return follow({h.x, h.y}, {470, 196});
        else if (along == 15) return follow({h.x, h.y}, {470, 296});
        else if (h.x < Bench::kGate.x - 20 || g.gate == 1) in.x = 1;
        return in;
    }
    int bank = 0, pause = 0;
    Input river(const Rules& g) {
        const auto& h = g.hero;
        constexpr Point way[] = {{416, 1066}, {452, 1000}, {488, 954}, {495, 880}, {484, 840}, {484, 771}, {362, 782}, {353, 820}};
        if (bank < int(std::size(way))) {
            if (++pause < (bank ? 50 : 135)) return {};
            const double x = way[bank].x - h.x, y = way[bank].y - h.y, far = length(x, y);
            if (far < 4) {
                bank++, pause = 0;
                return {};
            }
            return {x / far, y / far};
        }
        const auto& okka = g.people.front();
        if (g.near.act == Act::kTalk && !g.near.which) {
            Input ask;
            ask.act = ++pause >= 56;
            return ask;
        }
        // Before the wind turns she sits west of the fire. Go round it to the south, between the stones and the dog.
        const bool goes_round = okka.x < kFire.x && h.x > kFire.x + 3;
        const Point to = goes_round ? Point{kFire.x, h.x > kFire.x + 40 && h.y < kFire.y + 20 ? kFire.y + 40 : kFire.y + 26} : Point{okka.x, okka.y};
        const double x = to.x - h.x, y = to.y - h.y, far = std::max(1., length(x, y));
        return {x / far, y / far};
    }
    bool stay = true, sit = true;
    Input years(const Bench& b) {
        const auto& g = b.game;
        const auto& h = g.hero;
        Input in;
        if (g.opening == State::kTwelve) {
            if (h.sits) {
                if (g.talk.which == Talk::kMyTurn || g.talked[Talk::kShoulder] || g.talk.which == Talk::kShoulder) return {};
                if (holds && !g.talk.on() && ++behind >= 22) holds = false, behind = 0;
                if (!holds && peeks < looks && ++behind > (peeks == 1 ? 76 : 59)) {
                    peeks++, holds = true, behind = 0;
                }
                if (holds) in.x = 1;
            } else if (stay && !g.talked[Talk::kStoneInHand]) {
                const auto& boy = g.people[1];
                if (g.near.act == Act::kTake) in.act = true;
                else if (h.x < boy.x - 8) in.x = 1;
            } else if (g.has_stone) in.stone = ++wait_stone == 90;
            else if (stay && !g.talked[Talk::kWoodBack]) {
                if (!g.shots.empty() || b.back) return {};
                if (b.near()) in.act = !g.saying.there() && g.gran.touch < 0;
                else in.x = -1;
            } else if (h.x > 490 && h.y < Bench::kGate.y - 6) in.y = 1;
            else if (h.x < Bench::kGate.x - 8) in.x = 1, in.run = true;
        } else if (g.opening == State::kGrown) {
            if (!g.talked[Talk::kRain]) {
                if (b.near()) in.act = ++touched == 120;
                else if (h.x < 530 && h.y > Bench::kSeat.y + 12) in.y = -1;
                else in.x = -1;
            } else if (!g.talked[Talk::kAshes] && !sit) in.x = 1;
            else if (!g.talked[Talk::kSlippery]) in.act = ++touched % 75 == 0;
            else if (!g.talked[Talk::kHens]) in.x = 1;
            else if (g.gate == 1) {
                if (g.near.act == Act::kReach) in.act = true;
                else if (h.x < 520 || h.y > 292) in.x = 1;
                else in.y = 1;
            } else if (!g.gate) {
                if (h.x > 520 || h.y < 208) in.x = -1;
                else in.y = -1;
            }
        }
        return in;
    }
    Input press(const Bench& b) {
        const auto& g = b.game;
        const bool next = g.talk.on() && g.talk.t + 1. / 60 >= g.talk.lasts();
        if (g.opening == State::kAgain && b.chasing()) {
            const auto& h = g.hero;
            Input in;
            in.run = true;
            in.act = next;
            // From the near side go round the wood pile before turning east.
            if (h.x < Bench::kWood.x && h.y < Bench::kWood.y + 22) in.y = 1;
            else if (h.y < 296) in.y = 1;
            else if (std::abs(g.hat.at.x - h.x) > 3) in.x = sign(g.hat.at.x - h.x);
            else in.y = sign(g.hat.at.y - h.y);
            return in;
        }
        if (g.opening == State::kAgain && g.hat.wearer == State::Hat::kTaper &&
            (!g.talk.on() || (g.talk.which == Talk::kTooBig && g.saying.who == 0 && g.saying.t > 1))) {
            const auto& her = g.people.front();
            const double x = her.x - g.hero.x, y = her.y - g.hero.y, far = length(x, y);
            Input in;
            if (far > 18) in.x = x / far, in.y = y / far;
            in.act = next;
            return in;
        }
        if (g.talk.on()) {
            Input reading = g.opening == State::kTwelve && g.hero.sits ? years(b) : Input{};
            reading.act = next;
            reading.skip = g.talk.which == Talk::kAtTheGate && b.elapsed > 0.35 && b.elapsed < 0.95;  // let go before the line fills
            return reading;
        }
        if (g.opening == State::kAutumn) return morning(g);
        if (g.opening == State::kRiver) return river(g);
        if (g.opening >= State::kTwelve) return years(b);
        if (g.opening == State::kJourney) return {};
        if (b.back) return {};
        if (g.opening == State::kSix && !b.catches) return b.elapsed ? Input{-1, 0} : Input{};
        if (g.opening == State::kAgain && !again) hands = {}, again = true;
        if (!again && b.near() && (g.saying.there() || wait++ < 78)) return {};
        return hands.press(b, again ? BenchWalk::kWest : BenchWalk::kWait);
    }
};

}  // namespace reclaim
