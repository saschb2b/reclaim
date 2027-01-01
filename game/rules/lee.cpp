// The quiet side of a wall is short. A long steep back shelters the ground for seven times its height.
#include "game/rules/rules.h"

namespace reclaim {

// Remember the reach of each obstacle on its solid footprint. Trees let wind and scent through.
void Land::mark_shelter() {
    shelter.assign(cells(), 0);
    for (const Thing& t : things) {
        if (t.kind == Thing::kHouse) {
            each(t.x, t.y, t.wide + t.deep, [&](int i, double x, double y) {
                if (std::abs(x - t.x) < (t.wide + kCell) / 2 && std::abs(y - t.y + t.deep / 2) < (t.deep + kCell) / 2)
                    shelter[static_cast<size_t>(i)] = 56;
            });
        } else if (t.kind == Thing::kRock || t.kind == Thing::kStone) {
            const double r = t.kind == Thing::kRock ? t.r : 9;
            const double y = t.y - (t.kind == Thing::kRock ? r * 0.6 : 2);
            each(t.x, y, r, [&](int i, double, double) { shelter[static_cast<size_t>(i)] = static_cast<uint8_t>(2 * r); });
        }
    }
}

double Rules::lee(double x, double y, double c, double s, bool low) const {
    if (land.is_home && Indoors::has(x, y)) return 0;
    double left = 1;
    for (double d = 4; d <= 56; d += kCell) {
        const int i = land.at(x - d * c, y - d * s);
        if (i < 0) break;
        const size_t cell = static_cast<size_t>(i);
        if (!land.solid[cell] || !land.shelter[cell]) continue;
        left = smooth(0.55, 1, d / land.shelter[cell]);
        break;
    }
    // Along the floor of the channel its walls lead the wind round every bend.
    if (!low && !land.high.empty() && left > 0) {
        const double ground = land.height_at(x, y);
        double previous = ground, d = 0;
        // Only a tall hill can reach far. Look less often as the ground recedes.
        while (d < 384) {
            const double stride = d < 64 ? kCell : d < 160 ? 2 * kCell : 4 * kCell;
            d += stride;
            const double height = land.height_at(x - d * c, y - d * s);
            const double rise = height - ground;
            if (height - previous > 0.3 * stride && rise * 7 > d) {
                left = std::min(left, smooth(5, 7, d / rise));
                if (!left) break;
            }
            previous = height;
        }
    }
    return left;
}

// Check the way into a nose too. The edge of a puff can reach across a thin wall.
bool Rules::stops_scent(double x, double y, double to_x, double to_y) const {
    const double steps = std::max(1.0, std::ceil(length(to_x - x, to_y - y) / (kCell * 0.5)));
    for (double k = 1; k <= steps; k++) {
        const double px = lerp(x, to_x, k / steps), py = lerp(y, to_y, k / steps);
        const int i = land.at(px, py);
        if (i < 0) return true;
        const size_t cell = static_cast<size_t>(i);
        // The channel is open at its ends. Only a standing wall breaks the trail.
        if (land.solid[cell] && (land.shelter[cell] || land.ground[cell] == Ground::kWall)) return true;
    }
    return false;
}

}  // namespace reclaim
