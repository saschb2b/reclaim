// The same ground under her foot for the eye, her ear and the pack.
#include "game/rules/fallen.h"
#include "game/rules/waterworks.h"

namespace reclaim {

bool heather_at(const Land& land, double x, double y, bool autumn) {
    const int cell = land.at(x, y);
    if (cell < 0 || land.ground[static_cast<size_t>(cell)] != Ground::kGrass) return false;
    const Point mid = land.middle(cell);
    x = mid.x - kCell / 2;
    y = mid.y - kCell / 2;
    const double chance = smooth(0.52, 0.66, noise(x / 110, y / 110, 35) + (noise(x / 17, y / 17, 32) - 0.5) * 0.24);
    return (autumn ? hash(x + 2, y + 9, 402) : hash(x, y, 200)) < chance;
}

Footing Rules::underfoot(double x, double y) const {
    const int cell = land.at(x, y);
    if (cell < 0) return Footing::kEarth;
    if (x == hero.x && y == hero.y && is_below(hero)) return is_mud_below(land, x, y) ? Footing::kFallen : Footing::kEarth;
    if (land.boards.carry(x, y)) return Footing::kBoards;
    if (depth_of(cell) > 0.05) return is_carried(x, y) ? Footing::kGrass : Footing::kWater;
    if (fallen_at(*this, x, y) >= 0.3) return Footing::kFallen;
    const size_t i = static_cast<size_t>(cell);
    switch (land.ground[i]) {
    case Ground::kBoards: return Footing::kBoards;
    case Ground::kStraw: return Footing::kStraw;
    case Ground::kSkins: return Footing::kFallen;
    case Ground::kSand: return Footing::kSand;
    case Ground::kWall: case Ground::kRock: return Footing::kStone;
    case Ground::kGrass:
        if (land.grass[i] <= 0.08f) return Footing::kEarth;
        if (is_green(cell)) return Footing::kGrass;
        if (heather_at(land, x, y, autumn)) return Footing::kHeather;
        return is_home() && !autumn ? Footing::kGrass : Footing::kStraw;
    default: return Footing::kEarth;
    }
}

double carries(Footing ground) {
    switch (ground) {
    case Footing::kStraw: case Footing::kFallen: case Footing::kHeather: case Footing::kBoards: return 60;
    case Footing::kWater: return 84;  // A ripple.
    default: return 38;
    }
}

}  // namespace reclaim
