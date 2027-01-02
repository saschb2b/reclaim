// Below the rim the wind can follow the waterway, but cannot blow across it.
#include "game/rules/channel.h"

namespace reclaim {

Channel::Reach Channel::at(double x, double y, bool downstream) const {
    Reach best;
    double run = 0;
    for (size_t i = 1; i < line.size(); i++) {
        const Section& a = line[i - 1];
        const Section& b = line[i];
        const double span = length(b.x - a.x, b.y - a.y);
        if (!span) continue;
        const Beside near = beside(x, y, {a.x, a.y}, {b.x, b.y});
        // At the outside of a square bend both sections can be equally close.
        // Water takes the next one so a leaf can leave the corner.
        if (near.far < best.far || (downstream && near.far == best.far)) {
            const double t = near.along;
            best = {{lerp(a.x, b.x, t), lerp(a.y, b.y, t)}, {(b.x - a.x) / span, (b.y - a.y) / span},
                    near.far, lerp(a.wide, b.wide, t), lerp(a.deep, b.deep, t), run + span * t, lerp(a.floor, b.floor, t)};
        }
        run += span;
    }
    if (run) best.along /= run;
    return best;
}

}  // namespace reclaim
