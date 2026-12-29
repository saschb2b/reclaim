// Where everybody can go.
#include "game/rules/rules.h"

namespace reclaim {

bool Rules::is_blocked(double x, double y, How how) const {
    const int cell = land.at(x, y);
    if (cell < 0 || land.solid[static_cast<size_t>(cell)]) return true;
    if (how == kFlying || how == kLeaping) return false;
    const double depth = depth_of(cell);
    if (how == kSwimming) return depth < 0.1;
    return depth > kDeep && (how != kAsHero || !is_carried(x, y));
}

bool Rules::fits(double x, double y, double r, How how) const {
    return !(is_blocked(x, y, how) || is_blocked(x - r, y - r * 0.6, how) || is_blocked(x + r, y - r * 0.6, how) || is_blocked(x - r, y + r * 0.6, how) || is_blocked(x + r, y + r * 0.6, how));
}

bool Rules::go(Body& body, double across, double down, double r, How how) {
    bool went = false;
    if (across != 0 && fits(body.x + across, body.y, r, how)) body.x += across, went = true;
    if (down != 0 && fits(body.x, body.y + down, r, how)) body.y += down, went = true;
    return went;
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
    const double far = length(to.x - from.x, to.y - from.y);
    const bool below = land.channel.at(from.x, from.y).low() && depth_at(from.x, from.y) <= kDeep;
    if (below != (land.channel.at(to.x, to.y).low() && depth_at(to.x, to.y) <= kDeep)) return false;
    if (below && far > 96) return false;
    const double many = std::ceil(far / kCell);
    for (double k = 1; k < many; k++) {
        const int cell = land.at(lerp(from.x, to.x, k / many), lerp(from.y, to.y, k / many));
        if (cell < 0 || !land.solid[static_cast<size_t>(cell)]) continue;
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

Point Rules::near_water(double x, double y, double deep) const {
    for (double far = 8; far < 340; far += 8) {
        for (double a = 0; a < kTau; a += kTau / 20) {
            const Point at{x + std::cos(a) * far, y + std::sin(a) * far};
            if (depth_at(at.x, at.y) > deep) return at;
        }
    }
    return {x, y};
}

}  // namespace reclaim
