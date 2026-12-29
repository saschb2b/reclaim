// A player for the tests. One press lasts one step. A walk uses the same stick as a person would.
#pragma once

#include <functional>
#include <queue>

#include "game/rules/rules.h"
#include "system_checks.h"

namespace reclaim {

inline Input button(bool Input::*key) {
    Input in;
    in.*key = true;
    return in;
}

struct Play : Rules {
    using Rules::Rules;

    std::function<void(Input)> drive;  // the window can take each press through its own devices

    void press(Input input = {}) {
        if (drive) return drive(input);
        events.clear();
        step(1.0 / 60, input);
    }

    template <class Stop>
    bool wait(double seconds, Stop stop, Input input = {}) {
        for (int i = 0; i < std::round(seconds * 60); i++) {
            press(input);
            if (stop()) return true;
        }
        return false;
    }

    void run(double seconds, Input input = {}) { wait(seconds, [] { return false; }, input); }

    void blow(double a) { wind = {a, a, 0.85, 0, 1e9, Wind::kBlows, std::cos(a) >= 0}; }

    void put(double x, double y) {
        hero.x = x, hero.y = y, hero.safe = {x, y};
        beyond::check(fits(x, y, 5, kAsHero), "room to stand at " + std::to_string(x) + ", " + std::to_string(y));
    }

    void put_near(double x, double y) {
        for (double r = 0; r <= 48; r += 6) {
            for (double a = 0; a < kTau; a += kTau / 16) {
                const double px = x + r * std::cos(a), py = y + r * std::sin(a);
                if (fits(px, py, 5, kAsHero)) return put(px, py);
            }
        }
        beyond::check(false, "no room nearby");
    }

    bool hunted() const {
        return std::any_of(wolves.begin(), wolves.end(), [](const Beast& wolf) { return wolf.hunts(); });
    }

    Input to(double x, double y) const {
        const double far = length(x - hero.x, y - hero.y);
        return far > 0 ? Input{(x - hero.x) / far, (y - hero.y) / far} : Input{};
    }

    // A* over the land. Prefer dry ground. Only the player who knows the pack is there takes the long way round it.
    Line way(double x, double y, bool avoid_pack) const {
        const int from = land.at(hero.x, hero.y), goal = land.at(x, y);
        if (from < 0 || goal < 0) return {};
        std::vector<double> cost(land.cells(), 1e9);
        std::vector<int> previous(land.cells(), -1);
        using Visit = std::pair<double, int>;
        std::priority_queue<Visit, std::vector<Visit>, std::greater<Visit>> open;
        open.emplace(0, from);
        cost[static_cast<size_t>(from)] = 0;
        while (!open.empty()) {
            const int i = open.top().second;
            open.pop();
            if (i == goal) {
                Line path{{x, y}};
                for (int at = goal; at != from; at = previous[static_cast<size_t>(at)]) path.push_back(land.middle(at));
                return path;  // next step at the back
            }
            const Point here = land.middle(i);
            for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) {
                const double px = here.x + dx * kCell, py = here.y + dy * kCell;
                const int next = land.at(px, py);
                if (next < 0 || next == i) continue;
                const size_t j = static_cast<size_t>(next);
                double steps = cost[static_cast<size_t>(i)] + length(dx, dy);
                if (steps >= cost[j] || (next != goal && !fits(px, py, 6, kAsHero))) continue;
                if (avoid_pack && length(px - kSpring.x, (py - kSpring.y) * 1.2) < 330) steps += 8;
                if (depth_of(next) > 0.05) steps += 3;
                if (steps >= cost[j]) continue;
                cost[j] = steps, previous[j] = i;
                open.emplace(steps + length(px - x, py - y) / kCell, next);
            }
        }
        return {};
    }

    bool walk(double x, double y, bool avoid_pack = false, bool stop_on_hunt = false, int seconds = 40) {
        Line path = way(x, y, avoid_pack);
        int stuck = 0;
        for (int i = 0; i < seconds * 60 && !path.empty(); i++) {
            if (dead > 0 || cut.on() || (stop_on_hunt && hunted())) return false;
            if (length(hero.x - x, hero.y - y) < 5) return true;
            const Point last{hero.x, hero.y};
            while (path.size() > 1 && length(path.back().x - hero.x, path.back().y - hero.y) < 7) path.pop_back();
            press(to(path.back().x, path.back().y));
            stuck = length(hero.x - last.x, hero.y - last.y) < 0.3 ? stuck + 1 : 0;
            if (stuck > 40) path = way(x, y, avoid_pack), stuck = 0;
        }
        return false;
    }
};

}  // namespace reclaim
