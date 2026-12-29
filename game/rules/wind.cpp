// The wind, and what it carries: the hero's scent, and the leaves of the lake.
#include "game/rules/rules.h"

namespace reclaim {

// It blows, falls asleep for some seconds, and comes back from somewhere else. One sees the front of it cross the land.
void Rules::step_wind(double dt) {
    constexpr double kMean = 0.85, kStill = 0.03, kLulls = 5, kArrives = 9, kLeastTurn = 1.3;
    constexpr double kWays[] = {0, 0.6, -0.6, kPi, kPi - 0.6, 0.6 - kPi, kPi / 2, -kPi / 2};
    wind.t += dt;
    if (wind.phase == Wind::kBlows) {
        wind.strong += (kMean - wind.strong) * std::min(1.0, dt);
        if (wind.t <= wind.next) return;
        wind.phase = Wind::kLull, wind.t = 0;
        do wind.to = kWays[static_cast<int>(dice.roll() * 8)];
        while (std::fabs(turn(wind.a, wind.to)) < kLeastTurn);
        tell(Event::kLull, 0, 0);
    } else if (wind.phase == Wind::kLull) {
        wind.strong += (kStill - wind.strong) * std::min(1.0, dt * 1.6);
        if (wind.t <= kLulls) return;
        wind.phase = Wind::kComes, wind.t = 0, wind.a = wind.to, wind.strong = 0.95;
        if (std::fabs(std::cos(wind.a)) > 0.3) wind.lee_is_east = std::cos(wind.a) > 0;
    } else if (wind.t > kArrives) {
        wind.phase = Wind::kBlows, wind.t = 0, wind.next = 32 + dice.roll() * 20;
    }
}

// While the land is dry it never rains. The first rain comes when somebody has lifted the stone: it falls on dust, fills the prints and the low places, and only then
// the springs run. From then on there is a shower in every afternoon. For so long nobody hears a step, and no fire lasts.
void Rules::step_weather(double dt) {
    constexpr double kFrom = 0.285, kTo = 0.345, kGathers = 0.03, kComes = 3.5, kSoaks = 8, kDries = 60;
    if (pours > 0 && !cut.on()) pours = std::max(0.0, pours - dt);
    const bool is_first = cut.kind == Cut::kAwake || pours > 0, is_afternoon = awake && !is_home();
    const bool falls = cut.kind == Cut::kAwake ? cut.t > 1.4 : pours > 7 || (is_afternoon && !is_first && clock > kFrom && clock < kTo);
    const bool gathers = is_first || (is_afternoon && clock > kFrom - kGathers && clock < kTo + 0.01);
    const auto go = [&](double& value, double to, double takes) { value += clamp(to - value, -dt / takes, dt / takes); };
    go(clouds, gathers ? 1 : 0.3, kComes);
    go(rain, falls ? 1 : 0, kComes);
    go(wet, rain > 0.25 ? 1 : 0, rain > 0.25 ? kSoaks : kDries);
}

double Rules::gust(double x, double y) const {
    constexpr double kFront = 300;  // pixels in a second
    const double c = std::cos(wind.a), s = std::sin(wind.a), on_way = x * c + y * s, across = y * c - x * s;
    double strong = wind.strong;
    if (wind.phase == Wind::kComes) strong = std::max(0.03, strong * smooth(0, 160, wind.t * kFront - (on_way - std::min(0.0, c * land.width) - std::min(0.0, s * land.height))));
    const double phase = time * 0.62 - on_way / 230 + 0.35 * std::sin(across / 90 + time * 0.23), part = phase - std::floor(phase);
    return strong * (0.62 + 0.42 * smooth(0, 0.2, part) * (1 - smooth(0.3, 0.85, part)));
}

Point Rules::wind_at(double x, double y) const {
    const double g = 76 * gust(x, y);
    return {std::cos(wind.a) * g, std::sin(wind.a) * g};
}

// Faster than one walks. Smoke hides it, and so does water.
void Rules::step_scent(double dt) {
    constexpr double kOften = 0.18, kLasts = 2.05, kSwift = 5.0, kStrays = 34;
    hero.puff -= dt;
    if (hero.puff <= 0 && !hero.sits && depth_at(hero.x, hero.y) < 0.1 && !is_home() && !cut.on()) {
        hero.puff = kOften;
        puffs.push_back({hero.x, hero.y, hero.x, hero.y});
    }
    for (Puff& puff : puffs) {
        const Point way = wind_at(puff.x, puff.y);
        const double aside = (dice.roll() - 0.5) * kStrays, along = (dice.roll() - 0.5) * kStrays;
        puff.x += (way.x * kSwift + aside) * dt;
        puff.y += (way.y * kSwift + along) * dt;
        puff.t += dt;
        puff.r = 6 + puff.t * 6;
        puff.strong = 1 - puff.t / kLasts;
        const int cell = land.at(puff.x, puff.y);
        if (cell < 0 || fire[static_cast<size_t>(cell)] > 0) puff.strong = 0;
    }
    puffs.erase(std::remove_if(puffs.begin(), puffs.end(), [](const Puff& puff) { return puff.strong <= 0; }), puffs.end());
}

const Growth* Rules::growth_at(Growth::Kind kind, double x, double y) const {
    for (const Growth& one : growth) {
        if (one.kind == kind && length(one.x - x, (one.y - y) * 1.15) < one.r) return &one;
    }
    return nullptr;
}

bool Rules::is_carried(double x, double y) const {
    for (const Leaf& leaf : leaves) {
        if (length(leaf.x - x, (leaf.y - y) * 1.3) < leaf.r + 1) return true;
    }
    return growth_at(Growth::kRaft, x, y) != nullptr;
}

Leaf* Rules::leaf_below_hero() {
    for (Leaf& leaf : leaves) {
        if (length(leaf.x - hero.x, (leaf.y - hero.y) * 1.3) < leaf.r + 1) return &leaf;
    }
    return nullptr;
}

// Whoever stands on a leaf sails.
void Rules::step_leaves(double dt) {
    constexpr double kTakes = 0.62, kSlow = 0.9, kApart = 34, kFloats = 0.3;
    const Leaf* const below = hero.roll > 0 ? nullptr : leaf_below_hero();
    for (Leaf& leaf : leaves) {
        const Point way = wind_at(leaf.x, leaf.y);
        leaf.across += (way.x * kTakes - leaf.across) * dt * kSlow;
        leaf.down += (way.y * kTakes - leaf.down) * dt * kSlow;
        const double across = leaf.across * dt, down = leaf.down * dt, x = leaf.x, y = leaf.y;
        const auto floats = [&](double at_x, double at_y) {
            if (depth_at(at_x, at_y) <= kFloats) return false;
            for (const Leaf& other : leaves) if (&other != &leaf && length(other.x - at_x, other.y - at_y) < kApart) return false;
            return true;
        };
        if (floats(leaf.x + across + sign(across) * 9, leaf.y)) leaf.x += across;
        else leaf.across = 0;
        if (floats(leaf.x, leaf.y + down + sign(down) * 7)) leaf.y += down;
        else leaf.down = 0;
        if (&leaf == below && depth_at(hero.x, hero.y) > 0) hero.x += leaf.x - x, hero.y += leaf.y - y, hero.sails = true;
    }
}

}  // namespace reclaim
