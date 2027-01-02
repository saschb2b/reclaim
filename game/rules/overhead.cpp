// A hill on the bridge of the old channel hears the curled mud below it crack. It stops over her and waits. Is she quiet, it goes on. Does it hear her again, it
// jumps down to her.
#include "game/rules/rules.h"

namespace reclaim {

namespace {
constexpr double kLoud = 50;       // what goes through the stones: a step on the mud, and none on bare earth
constexpr double kGrace = 0.5;     // seconds in which she can still stop
constexpr double kPatience = 3.2;  // and for so long it listens
constexpr double kBends = 0.35, kFalls = 0.3;
}  // namespace

bool Rules::is_over(const Beast& w) const { return land.bridge_at(w.x, w.y) == kPassage && !is_low(w); }

// What a hill can hear where it stands. Between the two levels of the bridge only what is loud gets through.
std::vector<Noise> Rules::heard_by(const Beast& w) const {
    std::vector<Noise> all;
    const bool is_up = is_over(w);
    for (const Noise& one : heard) if (!is_up || !one.low || one.r >= kLoud) all.push_back(one);
    return all;
}

// True as long as it has to do with what is below.
bool Rules::listen_down(Beast& w, double dt) {
    if (w.state == Beast::kDrops) {
        if (w.t < kBends) return true;
        const double part = std::min(1.0, (w.t - kBends) / kFalls);
        w.x = lerp(w.start.x, w.to.x, part), w.y = lerp(w.start.y, w.to.y, part);
        if (part < 1) return true;
        tell(Event::kThud, w.x, w.y);
        hunt(w, Beast::kHeard);
        w.cool = 0.25;
        return true;
    }
    const Noise* below = nullptr;
    if (is_over(w) && dead <= 0) for (const Noise& one : heard) {
        if (one.low && one.r >= kLoud && length(one.x - w.x, one.y - w.y) < one.r) below = &one;
    }
    if (w.state != Beast::kOver) {
        if (!below || (w.state != Beast::kRest && w.state != Beast::kGuard)) return false;
        w.state = Beast::kOver, w.t = 0, w.has_aim = true, w.aim = {below->x, below->y};
        w.post = {w.x, w.y};
        tell(Event::kTrickles, w.x, w.y);
        return true;
    }
    w.dir += turn(w.dir, std::atan2(w.aim.y - w.y, w.aim.x - w.x)) * std::min(1.0, dt * 7);
    constexpr double kSecond = 0.25;  // As long as it stands there, sand falls and shows where.
    if (std::floor(w.t / kSecond) > std::floor((w.t - dt) / kSecond)) tell(Event::kTrickles, w.x, w.y);
    if (below && w.t > kGrace) {
        // Two steps tell it where she is going. It jumps to the nearest place to that on the floor beside the bridge.
        const double ahead = (kBends + kFalls + 0.15) / w.t;
        w.aim = {below->x + (below->x - w.aim.x) * ahead, below->y + (below->y - w.aim.y) * ahead};
        double least = 1e9;
        land.each(w.x, w.y, 90, [&](int cell, double x, double y) {
            const double far = length(x - w.aim.x, y - w.aim.y);
            if (far >= least || land.bridge[static_cast<size_t>(cell)] || !land.channel.at(x, y).low() || !fits(x, y, 6, kOnFoot)) return;
            least = far, w.to = {x, y};
        });
        if (least < 1e9) {
            w.state = Beast::kDrops, w.t = 0, w.start = {w.x, w.y};
            w.dir = std::atan2(w.to.y - w.y, w.to.x - w.x);
            tell(Event::kGrowl, w.x, w.y);
            return true;
        }
    }
    if (w.t > kPatience) w.state = Beast::kGuard, w.t = w.suspects = 0, w.has_aim = false, w.ear = {};
    return true;
}

}  // namespace reclaim
