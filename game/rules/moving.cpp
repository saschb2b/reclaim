// Where everybody can go.
#include "game/rules/rules.h"

namespace reclaim {

double Rules::depth_of(int cell) const {
    if (cell < 0 || !is_wet(cell)) return 0;
    const size_t i = static_cast<size_t>(cell);
    const double since = wake - static_cast<double>(land.when[i]), fills = static_cast<double>(land.fills[i]);
    return static_cast<double>(land.depth[i]) * (since < fills ? since / fills : 1);
}

bool Rules::is_blocked(double x, double y, How how) const {
    const int cell = land.at(x, y);
    if (const Bridge bridge = land.bridge_at(x, y); bridge && (how == kAsHero || how == kFlying) && is_low(hero)) return bridge == kPier;
    if (cell < 0 || land.solid[static_cast<size_t>(cell)]) return true;
    if (how == kFlying || how == kLeaping) return false;
    const double depth = depth_of(cell);
    if (how == kSwimming) return depth < 0.1;
    return depth > kDeep && (how != kAsHero || !is_carried(x, y));
}

bool Rules::fits(double x, double y, double r, How how) const {
    return !(is_blocked(x, y, how) || is_blocked(x - r, y - r * 0.6, how) || is_blocked(x + r, y - r * 0.6, how) || is_blocked(x - r, y + r * 0.6, how) || is_blocked(x + r, y + r * 0.6, how));
}

bool Rules::is_low(const Body& who) const {
    return land.is_low(&who == &hero && hero.low, who.x, who.y) && depth_at(who.x, who.y) <= kDeep;
}

bool Rules::is_apart(const Body& other) const {
    return (land.bridge_at(hero.x, hero.y) == kPassage || land.bridge_at(other.x, other.y) == kPassage) && is_low(hero) != is_low(other);
}

bool Rules::go(Body& body, double across, double down, double r, How how) {
    const bool low = is_low(body);
    bool went = false;
    if (across != 0 && fits(body.x + across, body.y, r, how)) body.x += across, went = true;
    if (down != 0 && fits(body.x, body.y + down, r, how)) body.y += down, went = true;
    if (&body == &hero) hero.low = land.is_low(low, hero.x, hero.y);
    return went;
}

// A straight walk may miss a corner by half a cell. Spend the step getting clear first.
// Rolls, shoves and anyone following a route keep their own direction.
bool Rules::walk_hero(double dx, double dy) {
    constexpr double r = 5;
    const bool across = std::abs(dx) > std::abs(dy);
    const double step = std::abs(across ? dx : dy);
    const auto safe = [&](double x, double y) {
        return fits(x, y, r, kAsHero) && depth_at(x, y) <= kDeep && fire[static_cast<size_t>(land.at(x, y))] <= 0;
    };
    // Below the bridge the edges of its road are over her head.
    const auto is_steep = [&](double x, double y) { return land.steep_at(x, y) && !(land.bridge_at(x, y) && is_low(hero)); };
    // The footprint is ten pixels wide. An eight-pixel tooth of the ledge can slip between its corners.
    const double front = dy > 0 ? 1 : -1;
    const double toe = hero.y + front * r * 0.6;
    if (std::abs(across ? dy : dx) > step * 0.1) {
        const bool along = go(hero, dx, 0, r, kAsHero);
        if (!is_steep(hero.x, toe + dy) && go(hero, 0, dy, r, kAsHero)) return true;
        if (along) return true;
        // A roll or an old journey can already have put a boot on either side. Back out on this bank.
        if (!is_steep(hero.x, toe)) return false;
        const double in = std::fmod(toe, kCell);
        const double out = front > 0 ? in + 1e-6 : kCell - in;
        const double y = hero.y - front * out;
        if (!safe(hero.x, y) || !safe(hero.x + dx, y)) return false;
        const double move = -front * std::min(step, out);
        return safe(hero.x, hero.y + move) && go(hero, 0, move, r, kAsHero);
    }
    if (fits(hero.x + dx, hero.y + dy, r, kAsHero)) {
        if (!across && is_steep(hero.x + dx, toe + dy)) return false;
        return go(hero, dx, dy, r, kAsHero);
    }
    if (fits(hero.x + dx, hero.y + dy, r, kFlying)) return false;  // Stop at the water.
    // How far must the trailing edge of her footprint go to clear the cell?
    for (int side : {-1, 1}) {
        const double edge = across ? hero.y + dy - side * r * 0.6 : hero.x + dx - side * r;
        const double in = std::fmod(edge, kCell);
        const double d = side > 0 ? kCell - in : in + 1e-6;  // A cell includes its left and top edges.
        if (d > kCell / 2) continue;
        const double x = across ? 0 : side, y = across ? side : 0;
        const double to_x = hero.x + d * x, to_y = hero.y + d * y;
        if (!safe(to_x, to_y) || !safe(to_x + dx, to_y + dy)) continue;
        const double move = std::min(step, d);
        if (safe(hero.x + move * x, hero.y + move * y)) return go(hero, move * x, move * y, r, kAsHero);
    }
    return false;
}

// To the nearest place where one can stand, for whoever the water has surprised
void Rules::set_free(double& x, double& y, double r, How how) const {
    if (fits(x, y, r, how)) return;
    for (double far = 6; far < 420; far += 6) {
        for (double a = 0; a < kTau; a += kTau / 16) {
            const double at_x = x + std::cos(a) * far, at_y = y + std::sin(a) * far;
            if (fits(at_x, at_y, r, how)) {
                x = at_x, y = at_y;
                return;
            }
        }
    }
}

// Only the bed of the lake changes its ground in play.
void Rules::move_into(const Land& built) {
    bool is_new = false;
    for (size_t i = 0; i < land.cells(); i++) {
        if (built.ground[i] == Ground::kBed || built.ground[i] == land.ground[i]) continue;
        is_new = true;
        land.ground[i] = built.ground[i], land.full[i] = built.full[i], land.reed[i] = built.reed[i];
        land.grass[i] = std::min(land.grass[i], land.full[i]);
    }
    if (!is_new) return;
    set_free(hero.x, hero.y, 5, kAsHero);
    set_free(hero.safe.x, hero.safe.y, 5, kAsHero);
    set_free(rest.x, rest.y, 5, kAsHero);
    for (Beast& one : wolves) if (!one.under) set_free(one.x, one.y, 6, kOnFoot);
}

// Straight there, and round what is in the way. Gives how far it still was.
double Rules::walk_to(Body& body, double x, double y, double speed, double dt, How how, double r) {
    const double far = length(x - body.x, y - body.y);
    if (body.held > 0 || far < 1) return far;
    // Keep a bend for a short run. A moving trail, a turn or a rising brook can change the way.
    if (time >= body.follow_until || length(x - body.destination.x, y - body.destination.y) > kCell) {
        body.bend = routes.next(*this, {body.x, body.y}, {x, y}, r, how == kSwimming);
        body.destination = {x, y};
        body.follow_until = body.bend.x == x && body.bend.y == y ? 0 : time + 0.25;
    }
    const Point at = body.bend;
    const double distance = length(at.x - body.x, at.y - body.y);
    if (distance < 0.001) return far;  // A dead end is worth remembering too.
    const double a = std::atan2(at.y - body.y, at.x - body.x);
    const double pace = speed * (how == kOnFoot && growth_at(Growth::kHedge, body.x, body.y) ? 0.42 : 1);
    const double step = std::min(pace * dt, distance);
    if (go(body, std::cos(a) * step, std::sin(a) * step, r, how)) {
        body.dir += turn(body.dir, a) * std::min(1.0, dt * 11);
        body.stride += step;
        if (step == distance) body.follow_until = 0;  // At a bend, choose the next one at once.
    } else {
        body.follow_until = 0;
    }
    return far;
}

bool Rules::is_in_view(const Body& from, const Body& to) const {
    // Trace the very same line from either end, even along the edge of a cell.
    if (from.x > to.x || (from.x == to.x && from.y > to.y)) return is_in_view(to, from);
    const double far = length(to.x - from.x, to.y - from.y);
    const bool below = is_low(from);
    if (below != is_low(to)) return false;
    if (below && far > 96) return false;
    // A lip above the line between their eyes hides them from each other.
    if (!land.high.empty()) {
        const double a = land.height_at(from.x, from.y, below) + 12, b = land.height_at(to.x, to.y, below) + 12;
        const double steps = std::ceil(far / (kCell * 0.5));
        for (double i = 1; i < steps; i++) {
            const double t = i / steps;
            if (land.height_at(lerp(from.x, to.x, t), lerp(from.y, to.y, t), below) >= lerp(a, b, t)) return false;
        }
    }
    const double many = std::ceil(far / kCell);
    for (double k = 1; k < many; k++) {
        const int cell = land.at(lerp(from.x, to.x, k / many), lerp(from.y, to.y, k / many));
        if (cell < 0 || !land.solid[static_cast<size_t>(cell)]) continue;
        if (below && !land.bridge.empty() && land.bridge[static_cast<size_t>(cell)] == kPassage) continue;
        if (land.ground[static_cast<size_t>(cell)] == Ground::kWall) {
            const Point p = land.middle(cell);
            const auto bed = land.channel.at(p.x, p.y);
            if (bed.far < bed.width / 2 + kCell && bed.depth < Channel::kCover) continue;
        }
        return false;
    }
    return true;
}

void Rules::ripple(double x, double y, double r) {
    ripples.push_back({x, y, r});
    rings.push_back({x, y, 0, 0.5 + r / 160, r * 0.32, false});
    if (rings.size() > 60) rings.erase(rings.begin());
}

Point Rules::near_water(double x, double y, double deep, double reach) const {
    for (double far = 8; far < reach; far += 8) {
        for (double a = 0; a < kTau; a += kTau / 20) {
            const Point at{x + std::cos(a) * far, y + std::sin(a) * far};
            if (depth_at(at.x, at.y) > deep) return at;
        }
    }
    return {x, y};
}

}  // namespace reclaim
