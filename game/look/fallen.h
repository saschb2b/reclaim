// Where the leaves lie in the autumn at her home. The picture strews them by it, and her steps rustle by it, so that one hears what one sees.
#pragma once

#include <algorithm>

#include "game/look/trees.h"
#include "game/rules/indoors.h"
#include "game/rules/rules.h"

namespace reclaim {

// How many of its leaves lie there below a tree, from 0 to 1
inline double litter_at(const Thing& tree, double x, double y) { return keeps_its_leaves(tree) ? 0 : 1 - smooth(22, 92, length(x - tree.x - 8, (y - tree.y - 8) * 1.25) / clamp(tree.r, 0.7, 1.2)); }

// In this part of the yard the wind has laid them down. Bare ground keeps them in drifts, and grass has swallowed most of its own.
constexpr double kStrewnX = 205, kStrewnY = 188, kStrewnWide = 560, kStrewnHigh = 140;
inline double strewn_at(const Land& land, double x, double y) {
    const int cell = land.at(x, y);
    if (cell < 0 || land.solid[static_cast<size_t>(cell)] || Indoors::has(x, y)) return 0;  // nor in her house
    return land.ground[static_cast<size_t>(cell)] == Ground::kPath ? 0.35 + 1.1 * smooth(0.2, 0.6, noise(x / 34, y / 17, 344)) : 0.16;
}

// All that lies under a foot there, from 0 to 1
inline double fallen_at(const Rules& state, double x, double y) {
    if (!state.is_home() || Indoors::has(x, y)) return 0;
    double most = 0;
    for (const Swept& heap : state.swept) if (heap.gone <= 0) most = std::max(most, 1 - smooth(10, 22, length(x - heap.x, y - heap.y)));
    if (!state.autumn) return most;
    if (x > kStrewnX && x < kStrewnX + kStrewnWide && y > kStrewnY && y < kStrewnY + kStrewnHigh) most = std::max(most, strewn_at(state.land, x, y));
    for (const Thing& thing : state.land.things) if (thing.kind == Thing::kTree) most = std::max(most, litter_at(thing, x, y));
    return std::min(most, 1.0);
}

}  // namespace reclaim
