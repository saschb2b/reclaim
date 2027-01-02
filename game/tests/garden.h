// The same route from the heath to the garden in the rules test and the game window.
#pragma once

#include "play.h"

namespace reclaim {

struct Garden : Play {
    using Play::Play;

    void act() { press(button(&Input::act)); }
    void settle() { wait(20, [&] { return !cut.on(); }); }
    void aim(Point at, bool Input::*key) {
        Input in = to(at.x, at.y);
        in.*key = true;
        press(in);
    }

    bool rest_until_night() {
        act();
        if (panel.kind != Panel::kResting) return false;
        if (panel.rows.front() == Panel::kUntilMorning) {
            act();
            settle();
            act();
        }
        if (panel.kind != Panel::kResting || panel.rows.front() != Panel::kUntilNight) return false;
        act();
        settle();
        return is_night();
    }

    bool stone() {
        walk(kFire.x, kFire.y + 26);
        if (!rest_until_night()) return false;
        // The road belongs to the pack. Come downwind once they have left the stone.
        for (int tries = 0; tries < 8 && !awake; tries++) {
            if (dead > 0) run(3);
            if (!is_night() || clock > 0.85) {
                walk(kShelter.x + 4, kShelter.y + 20, true);
                if (dead > 0) continue;
                if (!rest_until_night()) return false;
            }
            const auto ready = [&] {
                return wind.phase != Wind::kLull && std::cos(wind.a) < 0 && wind.t < wind.next - 14;
            };
            for (int i = 0; i < 16 && clock < 0.85 && is_night() && !ready(); i++) run(4);
            if (!is_night() || !ready()) continue;
            const double c = std::cos(wind.a), s = std::sin(wind.a);
            walk(clamp(kSpring.x + c * 330, 900, 1560), clamp(kSpring.y + s * 260, 120, 620), true, true);
            const auto alarm = [&] { return dead > 0 || hunted(); };
            if (!alarm()) walk(kSpring.x + c * 14, 346, false, true);
            if (!alarm()) wait(4.5, [&] { return awake || alarm(); }, button(&Input::hold));
            if (!awake) for (int i = 0; i < 12 * 60 && dead <= 0; i++) press(to(700, 600));
        }
        return awake && wait(6, [&] { return !cut.on(); }) && wind_on_roll();
    }

    // The water needs its time. She puts the wind on the roll where she rests, and sleeps there until the pod on the isle opens and it is day.
    bool wind_on_roll() {
        for (int rests = 0; rests < 5 && (!is_isle() || is_night() || !has(kWind, kRoll)); rests++) {
            if (!walk(1264, 350)) {
                if (dead > 0) run(3);
                continue;
            }
            act();
            if (panel.kind != Panel::kResting) return false;
            for (size_t i = 0; i < panel.rows.size() && panel.rows.at(static_cast<size_t>(panel.row)) != Panel::kWindRow; i++) press(button(&Input::down));
            press(button(&Input::roll));
            if (!has(kWind, kRoll) || !panel.open()) return false;
            for (size_t i = 0; i < panel.rows.size() && panel.row != 0; i++) press(button(&Input::up));
            if (panel.row != 0) return false;
            act();
            settle();
        }
        return is_isle() && has(kWind, kRoll);
    }

    bool bind_roll(Piece piece) {
        if (!have[piece] || panel.kind != Panel::kBind || panel.rows.front() != Panel::kRootRow) return false;
        for (int i = 0; i < kSkills && !has(piece, kRoll); i++) press(button(&Input::right));
        act();
        return has(piece, kRoll) && !panel.open();
    }

    // The east bank gives even eight-way keys a straight crossing below the tree.
    // Wait on land until the grass bends west. The shallows around the isle look like a shore too.
    bool isle() {
        const double y = kPod.y + 20;
        if (!walk(kLake.x + kLake.wide + kCell, y)) return false;
        if (!wait(kDay, [&] { return wind_at(hero.x, hero.y).x < -60; })) return false;
        Input west{-1, 0};
        west.roll = true;
        press(west);
        run(1.5);
        if (kIsle.inside(hero.x, hero.y) <= -10 || !walk(kPod.x, y)) return false;
        wait(1.2, [&] { return panel.open(); }, button(&Input::hold));
        return bind_roll(kRoot);
    }

    // Make noise on the north shore. Dodge the jump and strike while the old one is stuck.
    Input fight(int& side) const {
        const Beast& one = old.front();
        const Input toward = to(one.x, one.y);
        const bool roll = hero.cool[kRoll] <= 0;
        if (one.state == Beast::kStuck) {
            if (length(one.x - hero.x, one.y - hero.y) > 58) return toward;
            return hero.cool[kSweep] <= 0 ? Input{toward.x, toward.y, true} : Input{};
        }
        if (one.state == Beast::kJump && one.t > 0.42 && roll && length(one.to.x - hero.x, one.to.y - hero.y) < 80) {
            Input dodge{0.3 * side, -1};
            dodge.roll = true;
            return dodge;
        }
        if (one.state == Beast::kMouth) {
            Input dodge{-toward.y, toward.x};
            dodge.roll = one.t > 0.4 && roll;
            return dodge;
        }
        if (hero.x > 880) side = -1;
        if (hero.x < 800) side = 1;
        return {0.8 * side, (606 - hero.y) * 0.05};
    }

    // The fight can end on the isle or in the shallows around it, with no way on foot to the shore. Pass the tree before gliding north, even with eight-way keys.
    void leave_isle() {
        if (!way(850, 606, false).empty()) return;
        walk(1010, 736);
        for (int i = 0; i < 8 * 60 && hero.y >= 606 && dead <= 0; i++) {
            Input in = to(980, 590);
            in.roll = hero.cool[kRoll] <= 0;
            press(in);
        }
    }

    bool lake() {
        run(3);
        if (old.empty()) return false;
        for (int tries = 0; tries < 5 && !old_rests(); tries++) {
            if (dead > 0) run(3);
            leave_isle();
            if (dead > 0) continue;
            walk(850, 606);
            int side = 1;
            for (int i = 0; i < 150 * 60 && dead <= 0 && !old_rests(); i++) press(fight(side));
        }
        return old_rests() && garden == 3 && depth_at(kBed.x, kBed.y) < 0.1;
    }

    bool stay() {
        run(1);
        leave_isle();
        // A bridge of leaves can fade under her on the way back. Look for the shore again.
        if (!walk(1264, 350)) {
            if (dead > 0) run(3);
            leave_isle();
            if (!walk(1264, 350)) return false;
        }
        act();
        if (panel.kind != Panel::kResting || panel.place != Place::kAtGarden) return false;
        for (size_t i = 0; i < panel.rows.size() && panel.rows.at(static_cast<size_t>(panel.row)) != Panel::kStay; i++) press(button(&Input::down));
        act();
        if (!over) return false;
        const double x = hero.x, before = clock;
        press({-1, 0});
        if (hero.x >= x || clock == before) return false;
        run(2);
        return over && !panel.open() && wait(1, [&] { return !over; }, {-1, 0});
    }
};

}  // namespace reclaim
