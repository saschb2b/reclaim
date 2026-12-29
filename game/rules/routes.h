// Adapted from Open Work Work, server/sv_routing.c (MIT).
// Copyright (c) 2024 corepunch
// See routes.cpp for the licence.
#pragma once

#include "game/rules/land.h"

namespace reclaim {

class Rules;

// Scratch space for one search. A new search looks at the water as it is now.
class Routes {
public:
    Point next(const Rules& game, Point from, Point to, double radius, bool swims);

private:
    struct Cell {
        uint32_t stamp = 0;
        int cost = 0, parent = -1;
        bool free = false;
    };
    struct Visit {
        int cell, cost, total;
        bool operator<(const Visit& b) const {
            if (total != b.total) return total > b.total;
            if (cost != b.cost) return cost < b.cost;
            return cell > b.cell;
        }
    };
    std::vector<Cell> cells_;
    std::vector<Visit> open_;
    uint32_t stamp_ = 0;
};

}  // namespace reclaim
