#include "game/rules/indoors.h"

#include <algorithm>
#include <cmath>

namespace reclaim {

namespace {

template <typename Act>
void each_cell(double left, double top, double right, double bottom, Act&& act) {
    for (int row = static_cast<int>(top / kCell); row < bottom / kCell; row++) for (int column = static_cast<int>(left / kCell); column < right / kCell; column++) act(column, row);
}

// The cells of a door in the end wall of a side
template <typename Act>
void each_of_door(int side, Act&& act) {
    const double left = side ? Indoors::kHalf - Indoors::kThick : -Indoors::kHalf;
    const Point from = Indoors::at(left, Indoors::kDoorBack), to = Indoors::at(left + Indoors::kThick, Indoors::kDoorFront);
    each_cell(from.x, from.y, to.x, to.y, act);
}

}  // namespace

bool Indoors::is_wall(double x, double y) {
    return std::any_of(std::begin(kBoxes), std::end(kBoxes), [&](const Box& box) { return box.has(x - kHouse.x, y - kFront); });
}

void Indoors::build(Land& land) {
    const Point from = at(-kHalf, -kHouse.deep), to = at(kHalf, 0);
    each_cell(from.x, from.y, to.x, to.y, [&](int column, int row) {
        const size_t i = static_cast<size_t>(row * land.columns + column);
        land.solid[i] = is_wall((column + 0.5) * kCell, (row + 0.5) * kCell);
        land.ground[i] = Ground::kBoards, land.full[i] = land.grass[i] = 0;
    });
    for (const int side : {0, 1}) open(land, side, false);
}

void Indoors::open(Land& land, int side, bool is_open) {
    each_of_door(side, [&](int column, int row) { land.solid[static_cast<size_t>(row * land.columns + column)] = !is_open; });
}

bool Indoors::is_open(const Land& land, int side) {
    bool found = true;
    each_of_door(side, [&](int column, int row) { found = found && !land.solid[static_cast<size_t>(row * land.columns + column)]; });
    return found;
}

// One may turn round in the doorway at any moment, and it goes back from where it is.
void Indoors::step(bool is_in, double dt) {
    much = clamp(much + (is_in ? dt : -dt) / kGoes, 0, 1);
    since = much == 1 ? since + dt : 0;
}

}  // namespace reclaim
