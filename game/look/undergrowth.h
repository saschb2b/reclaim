// What grows and lies on the ground of the land, dry and awake, planted with the engine's cards (view/planter.h).
//
// While it is dry that is straw, heather, and stones in the bed. The green has the ways of the engine's forest (view/undergrowth.cpp): grass in patches that come
// and go, thick where nobody walks; ferns, moss, mushrooms and wet leaves around the trunks; broad leaves, clover and flowers in between; and reed at the banks.
#pragma once

#include <vector>

#include "game/look/cover.h"
#include "game/rules/land.h"
#include "view/planter.h"

namespace reclaim {

double bald_at(double x, double y);  // how much of the sand stays bare when everything else gets green, from 0 to 1

class Undergrowth {
public:
    // How the planter is told what a card is: by its height over the ground, which nothing else needs.
    static constexpr float kStays = 0, kIsDry = 0.02f, kIsAwake = 0.04f, kIsLeft = 0.06f, kIsTaken = 0.08f, kIsShoot = 0.10f;  // the first two of the last three by the front of the water

    // For a part of the land that begins at this cell. `inside` says for the corners of its cells how far they will lie in the water.
    Undergrowth(const Land& land, const Cover& cover, int column, int row, int columns, int rows, const std::vector<float>& inside);
    void plant(beyond::Planter& planter) const;

private:
    struct Place {  // what is around a point, each from 0 to 1
        double inside, shade, bank, used, thick, full;
    };
    bool is_here(double x, double y) const;  // in its part of the land
    bool is_free(double x, double y) const;
    bool is_brim(size_t cell) const;  // where turf reaches out over the edge of a step
    double inside_at(double x, double y) const;
    Place place_at(double x, double y) const;
    void plant_dry(beyond::Planter& planter, int column, int row) const;
    void plant_green(beyond::Planter& planter, int column, int row) const;
    void plant_cover(beyond::Planter& planter, int column, int row) const;   // where the wind has laid the ground
    void plant_groups(beyond::Planter& planter) const;
    void plant_joints(beyond::Planter& planter) const;
    void plant_autumn(beyond::Planter& planter, int column, int row) const;  // at her home, instead of all that is dry
    void plant_reed(beyond::Planter& planter, int column, int row) const;
    void plant_straw(beyond::Planter& planter, int column, int row) const;   // that the wind has laid down before her bench
    void plant_shoots(beyond::Planter& planter, int column, int row) const;
    void plant_bare_bed(beyond::Planter& planter, int column, int row) const;
    void plant_yard(beyond::Planter& planter) const;
    void plant_old_yard(beyond::Planter& planter) const;  // what grows along the walls of her house, and where nobody walks
    void plant_roots(beyond::Planter& planter, const Thing& tree) const;
    void plant_brim(beyond::Planter& planter, const Thing& ledge) const;
    void plant_sods(beyond::Planter& planter, const Thing& ledge) const;
    void plant_bank(beyond::Planter& planter, const Thing& bank) const;
    size_t cell(int column, int row) const { return static_cast<size_t>((row_ + row) * land_.columns + column_ + column); }

    const Land& land_;
    const Cover& cover_;
    const int column_, row_, columns_, rows_;
    const std::vector<float>& inside_;
    std::vector<const Thing*> trees_;   // that have their shade here
    std::vector<float> used_;           // how much of a way is around each cell, with a rim of one
};

}  // namespace reclaim
