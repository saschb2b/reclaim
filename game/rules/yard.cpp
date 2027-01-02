#include "game/rules/yard.h"

#include <algorithm>
#include <cmath>

namespace reclaim {

namespace {

template <typename Act>
void each_cell(double left, double top, double right, double bottom, Act&& act) {
    for (int row = static_cast<int>(top / kCell); row * kCell < bottom; row++) for (int column = static_cast<int>(left / kCell); column * kCell < right; column++) act(column, row);
}

void fill(Land& land, double left, double top, double right, double bottom, uint8_t is) {
    each_cell(left, top, right, bottom, [&](int column, int row) { land.solid[static_cast<size_t>(row * land.columns + column)] = is; });
}

constexpr double kHalf = kCell / 2.0;  // the line of the gate is the middle of a column

}  // namespace

void Gate::build(Land& land) {
    land.things.push_back({Thing::kGate, kLine, kHinge, 0, 0, 0, 0});
    land.things.push_back({Thing::kWall, kLine, kHinge - 2, kWall, 0, 0, 0});
    land.things.push_back({Thing::kWall, kLine, kPost + 4 + kWall, kWall, 0, 0, 1});
    fill(land, kLine - kHalf, kHinge - 4 - kWall, kLine + kHalf, kHinge + 4, 1);
    fill(land, kLine - kHalf, kPost - 4, kLine + kHalf, kPost + 4 + kWall, 1);
    open(land, true);
}

void Gate::leave_out(Land& land) {
    land.things.erase(std::remove_if(land.things.begin(), land.things.end(), [](const Thing& thing) { return thing.kind == Thing::kGate || thing.kind == Thing::kWall; }), land.things.end());
    fill(land, kLine - kHalf, kHinge - 4 - kWall, kLine + kHalf, kPost + 4 + kWall, 0);
    fill(land, kLine - kHalf - 48, kHinge - 4, kLine - kHalf, kHinge + 4, 0);
}

void Gate::open(Land& land, bool is_open) {
    fill(land, kLine - kHalf, kHinge + 4, kLine + kHalf, kPost - 4, !is_open);
    fill(land, kLine - kHalf - 48, kHinge - 4, kLine - kHalf, kHinge + 4, is_open);
}

bool Gate::is_open(const Land& land) { return !land.solid[static_cast<size_t>(static_cast<int>((kHinge + kPost) / 2 / kCell) * land.columns + static_cast<int>(kLine / kCell))]; }

void build_wood_pile(Land& land) {
    land.things.push_back({Thing::kWood, kWoodPile.x, kWoodPile.y, 0, 0, 0, 0});
    fill(land, kWoodPile.x - 24, kWoodPile.y - 15, kWoodPile.x + 24, kWoodPile.y + 1, 1);
}

void Bucket::step(double dt) {
    if (since >= kRocks) return;
    const auto slid = [](double t) { return 2 * smooth(0, kSlides, t); };
    const double before = slid(since);
    since = std::min(since + dt, kRocks);
    at.x += std::cos(way) * (slid(since) - before), at.y += std::sin(way) * (slid(since) - before);
}

// Less each time it comes down on its foot, and a little sooner
double Bucket::leans() const {
    const double left = 1 - since / kRocks;
    return 0.3 * left * left * std::sin(9 * since + 3 * since * since);
}

}  // namespace reclaim
