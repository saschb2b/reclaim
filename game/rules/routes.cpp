// Adapted from Open Work Work, server/sv_routing.c (MIT).
// Copyright (c) 2024 corepunch
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.

#include "game/rules/routes.h"

#include "game/rules/rules.h"

namespace reclaim {

Point Routes::next(const Rules& game, Point from, Point to, double radius, bool swims) {
    constexpr int kLimit = 512;
    const Land& land = game.land;
    const auto how = swims ? Rules::kSwimming : Rules::kOnFoot;
    const auto fits = [&](Point p) { return game.fits(p.x, p.y, radius, how); };

    // A straight way needs no search. Check both sides of each diagonal, even on a shortcut.
    const auto clear = [&](Point end) {
        const int steps = std::max(1, static_cast<int>(std::ceil(length(end.x - from.x, end.y - from.y) / (kCell * 0.5))));
        Point last = from;
        for (int i = 1; i <= steps; i++) {
            const double t = static_cast<double>(i) / steps;
            const Point at{lerp(from.x, end.x, t), lerp(from.y, end.y, t)};
            if (!fits(at) || !fits({last.x, at.y}) || !fits({at.x, last.y})) return false;
            last = at;
        }
        return true;
    };
    if (clear(to)) return to;

    int start = land.at(from.x, from.y);
    if (start < 0) return from;
    // Beside a wall her feet can fit where the middle of her cell cannot.
    if (!fits(land.middle(start))) {
        int near = -1;
        double distance = 1e9;
        land.each(from.x, from.y, kCell * 2, [&](int i, double x, double y) {
            const double d = length(x - from.x, y - from.y);
            if (d < distance && clear({x, y})) near = i, distance = d;
        });
        if (near < 0) return from;
        start = near;
    }
    const int tx = static_cast<int>(std::floor(to.x / kCell)), ty = static_cast<int>(std::floor(to.y / kCell));
    const auto left = [&](int i) {
        const int x = std::abs(i % land.columns - tx), y = std::abs(i / land.columns - ty);
        return 10 * std::max(x, y) + 4 * std::min(x, y);
    };

    // Cache room for the whole body once per cell, only for this search.
    cells_.resize(land.cells());
    if (++stamp_ == 0) {
        std::fill(cells_.begin(), cells_.end(), Cell{});
        stamp_++;
    }
    const auto cell = [&](int i) -> Cell& {
        Cell& c = cells_[static_cast<size_t>(i)];
        if (c.stamp != stamp_) c = {stamp_, kLimit * 14 + 1, -1, fits(land.middle(i))};
        return c;
    };
    int best = start;
    cell(start).cost = 0;
    open_.clear();
    open_.push_back({start, 0, left(start)});
    for (int seen = 0; !open_.empty() && seen < kLimit; ) {
        std::pop_heap(open_.begin(), open_.end());
        const Visit here = open_.back();
        open_.pop_back();
        const int i = here.cell;
        if (here.cost != cell(i).cost) continue;
        seen++;
        if (left(i) < left(best) || (left(i) == left(best) && here.cost < cell(best).cost)) best = i;
        if (!left(i)) break;
        for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) {
            const int x = i % land.columns + dx, y = i / land.columns + dy;
            if (x < 0 || y < 0 || x >= land.columns || y >= land.rows || (!dx && !dy)) continue;
            const int j = i + dx + dy * land.columns, cost = here.cost + (dx && dy ? 14 : 10);
            Cell& next = cell(j);
            if (!next.free || next.cost <= cost) continue;
            if (dx && dy && (!cell(i + dx).free || !cell(i + dy * land.columns).free)) continue;
            next.cost = cost, next.parent = i;
            open_.push_back({j, cost, cost + left(j)});
            std::push_heap(open_.begin(), open_.end());
        }
    }

    // Walk to the furthest visible bend on the way to the closest place we found.
    for (int i = best; i != start; i = cell(i).parent) {
        const Point at = land.middle(i);
        if (clear(at)) return at;
    }
    return land.middle(start);
}

}  // namespace reclaim
