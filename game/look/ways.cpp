#include "game/look/ways.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "game/rules/numbers.h"

namespace reclaim {

void let_ways_run_out(Land& land) {
    if (land.is_home) return;  // There it ends at her door.
    constexpr int kAround = 16;                      // cells to each side in which one sees whether it goes on
    constexpr double kEnds = 0.115, kGoesOn = 0.215;  // so much of what is around is a way at its end, and in its middle
    constexpr double kThere = 0.2, kGone = 3.2;       // cells from its edge to where it begins now, in its middle and at its end
    const std::vector<Ground> laid = land.ground;
    const auto what = [&](int column, int row) { return laid[static_cast<size_t>(std::clamp(row, 0, land.rows - 1) * land.columns + std::clamp(column, 0, land.columns - 1))]; };
    for (int row = 0; row < land.rows; row++) {
        for (int column = 0; column < land.columns; column++) {
            if (what(column, row) != Ground::kPath) continue;
            double ways = 0, bare = 0, all = 0, edge = kGone;
            for (int down = -kAround; down <= kAround; down++) {
                for (int across = -kAround; across <= kAround; across++) {
                    const double far = length(across, down), much = std::max(1 - far / kAround, 0.0);
                    const Ground ground = what(column + across, row + down);
                    all += much, ways += ground == Ground::kPath ? much : 0, bare += ground == Ground::kBare ? much : 0;
                    if (ground != Ground::kPath) edge = std::min(edge, far);
                }
            }
            const double rag = noise(column / 2.3, row / 2.3, 671) - 0.5, village = bare / std::max(all - ways, 1.0);
            const double goes_on = smooth(kEnds, kGoesOn, ways / all + 0.03 * rag) * (1 - smooth(0.12, 0.42, village + 0.1 * rag));
            if (edge > lerp(kGone, kThere, goes_on) + 0.9 * rag) continue;
            const size_t cell = static_cast<size_t>(row * land.columns + column);
            land.ground[cell] = village > 0.08 ? Ground::kBare : Ground::kGrass;
            if (land.ground[cell] == Ground::kGrass) land.full[cell] = static_cast<float>(0.16 + 0.24 * (1 - goes_on) * (0.7 + 0.6 * (rag + 0.5)));  // short, because some still walk there
        }
    }
}

}  // namespace reclaim
