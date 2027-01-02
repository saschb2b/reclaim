// The wind, and what it carries: the hero's scent, and the leaves of the lake.
#include "game/rules/rules.h"
#include "engine/core/gust.h"

namespace reclaim {

namespace {
constexpr double kLull = 5, kArrives = 9;
}  // namespace

// Leave the hour of dusk and dawn alone. Sometimes a crosswind fits between the two.
void Rules::plan_wind() {
    const double usual = is_night() ? kPi : 0;
    const double until = (is_night() ? kDawn - clock : (clock < 0.56 ? 0.56 : 1.56) - clock) * kDay;
    if (std::fabs(turn(wind.a, usual)) > 0.3) {
        wind.to = usual;
        wind.next = 6 + breezes.roll() * 6;
    } else if (until > 64 && breezes.roll() < (is_night() ? 0.3 : 0.7)) {
        wind.to = usual + (breezes.roll() < 0.5 ? -1 : 1) * kPi / 2;
        wind.next = until - 46 - breezes.roll() * 14;
    } else {
        wind.to = is_night() ? 0 : kPi;
        wind.next = until - kLull;
    }
}

// One sees the front of it cross the land. In her yard the story alone calls the lull.
void Rules::step_wind(double dt) {
    constexpr double kMean = 0.85, kStill = 0.03;
    // On the first afternoon the hours go by faster than the wind does, and it has been planned for the evening.
    if (!is_home() && (cut.on() || ((waits_for_okka || is_first_afternoon()) && (opening != kRiver || (wind.phase == Wind::kBlows && wind.a == 0))))) return;
    if (opening == kRiver && wind.phase == Wind::kBlows && !wind.t && wind.a != 0) tell(Event::kBreath, hero.x, hero.y);
    wind.t += dt;
    if (wind.phase == Wind::kBlows) {
        wind.strong += (kMean - wind.strong) * std::min(1.0, dt);
        if (is_home() || wind.t < wind.next) return;
        wind.phase = Wind::kLull, wind.t = 0;
        tell(Event::kLull, 0, 0);
    } else if (wind.phase == Wind::kLull) {
        wind.strong += (kStill - wind.strong) * std::min(1.0, dt * 1.6);
        if (wind.t < kLull) return;
        wind.phase = Wind::kComes, wind.t = 0, wind.a = wind.to, wind.strong = 0.95;
        if (std::fabs(std::cos(wind.a)) > 0.3) wind.lee_is_east = std::cos(wind.a) > 0;
    } else if (wind.t >= kArrives) {
        wind.phase = Wind::kBlows, wind.t = 0;
        if (!is_home()) plan_wind();
    }
}

// While the land is dry it never rains. The first rain comes when somebody has lifted the stone: it falls on dust, fills the prints and the low places, and only then
// the springs run. From then on there is a shower in every afternoon. For so long nobody hears a step, and no fire lasts.
void Rules::step_weather(double dt) {
    constexpr double kFrom = 0.285, kTo = 0.345, kGathers = 0.03, kComes = 3.5, kSoaks = 8, kDries = 60;
    if (pours > 0 && !cut.on()) pours = std::max(0.0, pours - dt);
    const bool is_first = cut.kind == Cut::kAwake || pours > 0, is_afternoon = awake && wake > 0.5 && !is_home();  // not on the day of the first rain
    const bool falls = cut.kind == Cut::kAwake ? cut.t > 0.3 : pours > 7 || (is_afternoon && !is_first && clock > kFrom && clock < kTo);
    const bool gathers = is_first || (is_afternoon && clock > kFrom - kGathers && clock < kTo + 0.01);
    const auto go = [&](double& value, double to, double takes) { value += clamp(to - value, -dt / takes, dt / takes); };
    go(clouds, gathers ? 1 : 0.3, kComes);
    go(rain, falls ? 1 : 0, kComes);
    // The dry ground drinks most of the first rain. So the front is the first water that lies there, and no puddle takes that from it.
    constexpr double kDrinks = 0.36;
    go(wet, rain <= 0.25 ? 0 : is_first ? kDrinks : 1, rain > 0.25 ? kSoaks : kDries);
}

double Rules::local_wind(double x, double y, Point& direction, bool low, bool steady) const {
    constexpr double kFront = 300;  // pixels in a second
    const double c = std::cos(wind.a), s = std::sin(wind.a), on_way = x * c + y * s, across = y * c - x * s;
    double strong = wind.strong;
    if (wind.phase == Wind::kComes) strong = std::max(0.03, strong * smooth(0, 160, wind.t * kFront - (on_way - std::min(0.0, c * land.width) - std::min(0.0, s * land.height))));
    direction = {c, s};
    const auto bed = land.channel.at(x, y);
    if (land.is_low(low, x, y) && depth_at(x, y) <= kDeep) {
        const double along = c * bed.down.x + s * bed.down.y;
        direction = {bed.down.x * sign(along), bed.down.y * sign(along)};
        strong *= std::abs(along);
    }
    if (steady) return strong * lee(x, y, direction.x, direction.y, land.is_low(low, x, y));
    const double phase = time * 0.62 - on_way / 230 + 0.35 * std::sin(across / 90 + time * 0.23), part = phase - std::floor(phase);
    return strong * lee(x, y, direction.x, direction.y, land.is_low(low, x, y)) * (0.62 + 0.42 * smooth(0, 0.2, part) * (1 - smooth(0.3, 0.85, part)));
}

// This gust is the one the player can see coming. The shorter waves that carry scent must not break it up.
double Rules::step_cover(double x, double y, bool low) const {
    if (is_home() || wind.phase == Wind::kLull || low) return 0;
    Point direction;
    const double strong = local_wind(x, y, direction, low, true);
    const float wave = beyond::GustWave::at(static_cast<float>(x), static_cast<float>(y), static_cast<float>(steps() % 100000),
                                             static_cast<float>(std::cos(wind.a)), static_cast<float>(std::sin(wind.a)));
    return smooth(0.40, 0.60, wave) * smooth(0.03, 0.85, strong);
}

double Rules::gust(double x, double y) const {
    Point direction;
    return local_wind(x, y, direction);
}

Point Rules::wind_at(double x, double y, bool low) const {
    Point direction;
    const double g = 76 * local_wind(x, y, direction, low);
    return {direction.x * g, direction.y * g};
}

// Faster than one walks. Smoke hides it, and so does water.
void Rules::step_scent(double dt) {
    constexpr double kOften = 0.18, kLasts = 2.05, kSwift = 5.0, kStrays = 34;
    hero.puff -= dt;
    if (hero.puff <= 0 && !hero.sits && depth_at(hero.x, hero.y) < 0.1 && (!is_home() || at_bench) && !cut.on()) {
        hero.puff = kOften;
        puffs.push_back({hero.x, hero.y, hero.x, hero.y});
        puffs.back().low = is_low(hero);
    }
    for (Puff& puff : puffs) {
        const Point way = wind_at(puff.x, puff.y, puff.low);
        const double aside = (dice.roll() - 0.5) * kStrays, along = (dice.roll() - 0.5) * kStrays;
        const double x = puff.x + (way.x * kSwift + aside) * dt, y = puff.y + (way.y * kSwift + along) * dt;
        if (stops_scent(puff.x, puff.y, x, y)) {
            puff.strong = 0;
            continue;
        }
        puff.x = x, puff.y = y, puff.low = land.is_low(puff.low, x, y);
        puff.t += length(way.x, way.y) < 10 ? dt * 0.5 : dt;  // In still air a scent hangs twice as long.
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

// Whoever stands on a leaf sails. A raft that comes up from below pushes the leaves aside, and no wind drives one over it.
void Rules::step_leaves(double dt) {
    constexpr double kTakes = 0.62, kSlow = 0.9, kApart = 34, kFloats = 0.3;
    const Leaf* const below = hero.roll > 0 || hero.hit_stop > 0 ? nullptr : leaf_below_hero();
    for (Leaf& leaf : leaves) {
        const Point way = wind_at(leaf.x, leaf.y);
        leaf.across += (way.x * kTakes - leaf.across) * dt * kSlow;
        leaf.down += (way.y * kTakes - leaf.down) * dt * kSlow;
        const auto bed = land.channel.at(leaf.x, leaf.y, true);
        if (bed.inside() && depth_at(leaf.x, leaf.y) > kDeep) {
            // The thread of fast water draws a leaf round a bend, then lets it glide into the lake.
            leaf.across = 148 * bed.down.x + 5 * (bed.centre.x - leaf.x);
            leaf.down = 148 * bed.down.y + 5 * (bed.centre.y - leaf.y);
        }
        double across = leaf.across * dt, down = leaf.down * dt;
        const double x = leaf.x, y = leaf.y;
        const auto from = [](const Growth& raft, double at_x, double at_y) { return length(at_x - raft.x, (at_y - raft.y) * 1.3); };
        for (const Growth& one : growth) {
            const double far = one.kind == Growth::kRaft ? from(one, x, y) : 1e9, covers = leaf.r + one.r - far;
            if (covers <= 0) continue;
            const double push = std::min(covers * 5, 90.0) * dt;
            across = far > 1 ? push * (x - one.x) / far : push, down = far > 1 ? push * (y - one.y) * 1.3 / far : 0;
        }
        const auto floats = [&](double at_x, double at_y) {
            if (depth_at(at_x, at_y) <= kFloats) return false;
            for (const Growth& one : growth) if (one.kind == Growth::kRaft && from(one, at_x, at_y) < std::min(leaf.r + one.r, from(one, leaf.x, leaf.y))) return false;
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
