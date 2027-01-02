// Once the water reaches the west bank the six make the walk together, then sleep where they drank.
#include "game/rules/rules.h"

namespace reclaim {

// Look towards the lake from six points outside the bank. Leave the gap in the middle for Taper.
Point Rules::shore(int k) const {
    constexpr Point from[] = {{714, 805}, {706, 742}, {740, 692}, {803, 646}, {848, 620}, {905, 603}};
    const Point p = from[k];
    const double x = kLake.x - p.x, y = kLake.y - p.y, far = length(x, y);
    const auto along = [&](double d) { return Point{p.x + x * d / far, p.y + y * d / far}; };
    for (double d = -16; d < far; d += 2) {
        const Point edge = along(d);
        if (kLake.inside(edge.x, edge.y) < -7 || depth_at(edge.x, edge.y) <= 0.05) continue;
        for (double back = 6; back <= 30; back += 2) {
            const Point at = along(d - back);
            if (fits(at.x, at.y, 6, Rules::kOnFoot)) return at;
        }
    }
    return p;
}

void Rules::at_lake(Beast& w, double dt) {
    if (w.trip == Beast::kOut) {
        // The last four go back over the bridge, behind the ones already drinking. Keep the middle of the bank clear.
        const int bend = w.next - land.pack.boards - 2;
        constexpr Point behind[] = {{616, 715}, {721, 604}, {798, 564}};
        constexpr int bends[] = {0, 0, 2, 2, 2, 3};
        const bool passing = bend < bends[w.k];
        const Point at = passing ? behind[bend] : shore(w.k);
        // Beyond the boards the hurry goes out of them. The last one walks the rest of the way.
        const double far = walk_to(w, at.x, at.y, 60 - 8.25 * w.k, dt);
        w.post = {w.x, w.y};
        if (far > (passing ? 9 : 3) && !(far < 18 && length(at.x - hero.x, at.y - hero.y) < 15)) return;
        if (passing) {
            w.next++;
            return;
        }
        w.trip = Beast::kShore, w.next = 0, w.state = Beast::kRest, w.drinks = true, w.t = 0;
        w.dir = std::atan2(kLake.y - w.y, kLake.x - w.x);
        return;
    }
    if (w.drinks) {
        const bool coming = std::any_of(wolves.begin(), wolves.end(), [](const Beast& one) {
            return !one.under && !one.hunts() && (one.trip == Beast::kOut || (one.drinks && one.t < 2));
        });
        if (w.t < 3 || (coming && w.t < 60)) return;
        w.drinks = false;
    }
    if (!is_night() || w.k >= shores_lost) {
        if (w.trip == Beast::kRange) {
            w.trip = Beast::kShore, w.next = 0;
            w.state = Beast::kReturn, w.t = 0;
        } else if (w.state != Beast::kSleep) w.state = Beast::kSleep, w.t = 0;
        return;
    }
    // One more piece of ground wakes for each shore left dry.
    if (w.state == Beast::kSleep) w.rising = 1.5;
    w.state = Beast::kGuard, w.trip = Beast::kRange;
    if (w.rising > 0) return;
    const Point to = w.next ? w.post : land.pack.out[size_t(land.pack.boards - 2)];
    if (walk_to(w, to.x, to.y, 80, dt) < 12) w.next = w.next ? 0 : 1;
}

}  // namespace reclaim
