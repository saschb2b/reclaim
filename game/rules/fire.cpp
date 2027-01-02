// Fire, which goes where the wind goes, and what grows out of the root of the land.
#include "game/rules/rules.h"

namespace reclaim {

namespace {
constexpr uint8_t kRooted = 2;  // Rules::tag
}

bool Rules::ignite(int cell, uint8_t given, bool warn) {
    if (cell < 0 || static_cast<size_t>(cell) >= land.cells()) return false;
    const size_t i = static_cast<size_t>(cell);
    if (fire[i] > 0 || (warn && (tag[i] & kSmoking)) || land.solid[i]) return false;
    const bool damp = is_damp(cell), reed = is_wet(cell) && land.reed[i] > 0.3f;
    if (static_cast<double>(land.grass[i]) < 0.16 && !reed) return false;
    if (depth_of(cell) > 0.05 && !reed) return false;
    if (warn && !damp) {
        tag[i] = given | kSmoking;
        smoke.push_back({cell});
        return true;
    }
    fire[i] = static_cast<float>((damp ? 0.5 : 0.9) + dice.roll() * 0.8);
    tag[i] = given;
    burning.push_back(cell);
    return true;
}

int Rules::kindle(double x, double y, double r, uint8_t given) {
    int lit = 0;
    land.each(x, y, r, [&](int cell, double, double) { lit += ignite(cell, given); });
    if (lit) tell(Event::kKindle, x, y);
    return lit;
}

void Rules::burn_out(int cell) {
    const size_t i = static_cast<size_t>(cell);
    fire[i] = 0, land.grass[i] = 0, ash[i] = 1;
    if (!(tag[i] & kRooted) || dice.roll() >= 0.16) return;
    if (std::count_if(growth.begin(), growth.end(), [](const Growth& one) { return one.kind == Growth::kLily; }) >= 9) return;
    const Point at = land.middle(cell);
    grow(Growth::kLily, at.x, at.y, 9, 16);
}

void Rules::fly_ember(Point from, Point to, double radius, uint8_t given) {
    embers.push_back({from, to, radius, given});
    tell(Event::kSparks, from.x, from.y, to.x, to.y);
}

void Rules::step_embers(double dt) {
    // Count only time after the first picture of the warning.
    for (Smoke& one : smoke) {
        uint8_t& seed = tag[static_cast<size_t>(one.cell)];
        const bool out = rain > 0.4 || is_damp(one.cell);
        one.left -= dt;
        if (!out && one.left > 1e-9) continue;
        one.left = 0;
        seed = static_cast<uint8_t>(seed & ~kSmoking);
        if (!out) ignite(one.cell, seed);
    }

    for (Ember& one : embers) {
        one.left -= dt;
        if (one.left > 1e-9 || rain > 0.4) continue;
        if (one.radius > 0) kindle(one.to.x, one.to.y, one.radius, one.tag);
        else ignite(land.at(one.to.x, one.to.y), one.tag);
    }
    // A coal can land in grass which has just begun to smoke. Its own warning came first.
    smoke.erase(std::remove_if(smoke.begin(), smoke.end(), [&](const Smoke& one) {
        return one.left <= 0 || fire[static_cast<size_t>(one.cell)] > 0;
    }), smoke.end());
    embers.erase(std::remove_if(embers.begin(), embers.end(), [](const Ember& one) { return one.left <= 1e-9; }), embers.end());
}

void Rules::step_fire(double dt) {
    step_embers(dt);
    constexpr int kAround[8][2] = {{1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}, {-1, -1}, {0, -1}, {1, -1}};
    const double c = std::cos(wind.a), s = std::sin(wind.a);
    const int columns = land.columns;
    spread += dt;
    if (spread > 0.1) {
        spread -= 0.1;
        // The heat moves on while the grass smokes and as long as it burns.
        // Take both sizes first. The new smoke waits for the next step of the front.
        const size_t flames = burning.size(), hot = flames + smoke.size();
        for (size_t k = 0; k < hot; k++) {
            const int cell = k < flames ? burning[k] : smoke[k - flames].cell;
            const size_t i = static_cast<size_t>(cell);
            if ((k < flames && fire[i] <= 0) || rain > 0.4 || is_damp(cell)) continue;
            const uint8_t given = static_cast<uint8_t>(tag[i] & ~kSmoking);
            const Point at = land.middle(cell);
            const double g = gust(at.x, at.y), here = land.height_at(at.x, at.y);
            for (const auto& [across, down] : kAround) {
                const double far = length(across, down), along = std::max(0.0, across / far * c + down / far * s);
                double chance = (0.022 + 0.5 * along * along * g) * (across && down ? 0.75 : 1);
                if (!land.high.empty()) {
                    const double rise = land.height_at(at.x + across * kCell, at.y + down * kCell) - here;
                    // Twice as likely up a one in four slope. A spark can still catch downhill.
                    chance *= 1 + clamp(4 * rise / (far * kCell), -0.75, 1);
                }
                const int column = cell % columns + across;
                if (column < 0 || column >= columns || dice.roll() >= chance) continue;
                const int next = cell + across + down * columns;
                if (next >= 0 && static_cast<size_t>(next) < land.cells() && !is_damp(next)) ignite(next, given, true);
            }
            if (dice.roll() < 0.018 * g) {  // It jumps.
                const double x = at.x + c * (24 + dice.roll() * 24), y = at.y + s * (24 + dice.roll() * 24);
                fly_ember(at, {x, y}, 0, given);
            }
        }
    }
    for (const int cell : burning) {
        float& left = fire[static_cast<size_t>(cell)];
        left = static_cast<float>(static_cast<double>(left) - dt * (1 + 3 * rain));
        if (left <= 0) burn_out(cell);
    }
    burning.erase(std::remove_if(burning.begin(), burning.end(), [&](int cell) { return fire[static_cast<size_t>(cell)] <= 0; }), burning.end());
    // A part of the land in every step: what has burnt grows again.
    const size_t cells = land.cells(), part = (cells + 19) / 20;
    const double often = 20 * dt;
    for (size_t k = 0; k < part; k++) {
        const size_t i = (sweep_at + k) % cells;
        const bool damp = is_green(static_cast<int>(i));
        if (fire[i] <= 0 && land.grass[i] < land.full[i]) {
            const double full = static_cast<double>(land.full[i]);
            land.grass[i] = static_cast<float>(std::min(full, static_cast<double>(land.grass[i]) + full * often / (damp ? 14 : 60)));
        }
        if (ash[i] > 0) ash[i] = static_cast<float>(std::max(0.0, static_cast<double>(ash[i]) - often / (damp ? 14 : 50)));
    }
    sweep_at = (sweep_at + part) % cells;
}

bool Rules::nearest_fire(double x, double y, double r, Point& at) const {
    bool found = false;
    const auto consider = [&](int cell) {
        const Point place = land.middle(cell);
        const double far = length(place.x - x, place.y - y);
        if (far < r) r = far, at = place, found = true;
    };
    for (const int cell : burning) consider(cell);
    for (const Smoke& one : smoke) consider(one.cell);
    return found;
}

void Rules::grow(Growth::Kind kind, double x, double y, double r, double t) {
    const int cell = land.at(x, y);
    if (kind != Growth::kRaft && (cell < 0 || land.solid[static_cast<size_t>(cell)])) return;
    growth.push_back({kind, x, y, r, t, t, 0, dice.roll()});
    if (growth.size() > 90) growth.erase(growth.begin());
}

void Rules::step_growth(double dt) {
    for (Growth& one : growth) {
        one.t -= dt;
        if (one.kind == Growth::kLily && one.t < one.lasts - 0.8 && hero.hp < kHearts && length(one.x - hero.x, one.y - hero.y) < one.r + 6) {
            one.t = 0;
            hero.hp++;
            tell(Event::kHeal, one.x, one.y);
        }
    }
    growth.erase(std::remove_if(growth.begin(), growth.end(), [](const Growth& one) { return one.t <= 0; }), growth.end());
}

}  // namespace reclaim
