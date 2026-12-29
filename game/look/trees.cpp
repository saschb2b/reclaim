#include "game/look/trees.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <tuple>

#include "view/forest_crowns.h"
#include "view/forest_trees.h"
#include "view/wood.h"

namespace reclaim {

using namespace beyond;

namespace {

constexpr int kSizes = 6;                                  // so many of each kind differ in that
constexpr double kSmallest = 0.78, kStep = 0.08;

void fold(Corner* quad, double much) {
    if (much <= 0) {  // The wind still moves the corners of a leaf that has no size, unless they are all the same.
        for (int i = 1; i < 4; i++) quad[i] = quad[0];
        return;
    }
    const float part = static_cast<float>(much);
    float middle[3] = {};
    for (int i = 0; i < 4; i++) middle[0] += quad[i].x / 4, middle[1] += quad[i].y / 4, middle[2] += quad[i].z / 4;
    for (int i = 0; i < 4; i++) {
        quad[i].x = middle[0] + (quad[i].x - middle[0]) * part, quad[i].y = middle[1] + (quad[i].y - middle[1]) * part, quad[i].z = middle[2] + (quad[i].z - middle[2]) * part;
    }
}

// The wood of a tree and its leaves, where the middle of its trunk is at 0
struct Grown {
    std::vector<Corner> foot, boughs, crown;
    BarkSort bark;
    double reach;  // so far from there the crown hides what is in it
};

ForestKind kind_of(const Thing& thing) {
    switch (static_cast<int>(thing.look)) {
        case 0: return ForestKind::kWillow;
        case 1: return ForestKind::kOak;
        case 2: return ForestKind::kLime;
        case 3: return ForestKind::kFir;
        default: return ForestKind::kRound;
    }
}

int trunk_for(const Tree& tree, int number) {
    for (int i = 0; i < kTreeVariants; i++) {
        const int trunk = (number + i) % kTreeVariants;
        if (suits(tree, trunk) && can_stand_on(tree, trunk)) return trunk;
    }
    return number;
}

const Grown& grown(ForestKind kind, int variant, int size, const Season& season) {
    static std::map<std::tuple<int, int, int, int>, Grown> all;
    const auto key = std::make_tuple(static_cast<int>(kind), variant, size, static_cast<int>(season.kind));
    const auto found = all.find(key);
    if (found != all.end()) return found->second;
    const double much = kSmallest + kStep * size;
    Tree tree = forest_tree(kind);
    tree.season = season;
    for (double* const part : {&tree.high, &tree.radius, &tree.rise, &tree.bulge}) *part *= much;
    const PlantSight sight;
    Grown parts;
    Plant plant = grow_tree(tree, variant % variants_of(tree), sight, trunk_for(tree, variant));
    // Its ground is the land's own, and the dark behind it would be seen as long as it is bare.
    open_top(plant.foot);
    for (size_t at = 0; at + 4 <= plant.foot.size(); at += 4) {
        const Corner* const quad = &plant.foot[at];
        const WoodKind what = kind_of_wood(quad[0]);
        if (!is_wood(quad[0]) || (what != WoodKind::kSoil && what != WoodKind::kDark)) parts.foot.insert(parts.foot.end(), quad, quad + 4);
    }
    parts.crown = std::move(plant.crown);
    parts.bark = tree.bark == BarkSort::kScaly ? BarkSort::kDeep : tree.bark;  // that of a fir is as red as a brick
    parts.reach = kind == ForestKind::kFir ? 0.30 * tree.radius : 0.66 * tree.radius;
    // Those of the oldest tree of the forest, which has lost nearly all that grew on it. They go on where the trunk ends, and end inside of the crown that comes.
    Tree old = forest_tree(ForestKind::kAncient);
    old.radius = clamp(0.95 * tree.radius, 21, 27), old.high = 15.5 + 1.20 * old.radius;
    const std::vector<Corner> bare = grow_ancient(old, variant * 7919 + 13, sight);
    for (size_t at = 0; at + 4 <= bare.size(); at += 4) {
        if (is_wood(bare[at])) parts.boughs.insert(parts.boughs.end(), &bare[at], &bare[at] + 4);
    }
    begin_again(parts.boughs);
    return all.emplace(key, std::move(parts)).first->second;
}

// A dead one has neither bark nor moss, and no grass grows at its foot. When the water is there all of that comes back in patches. What is so dry that no leaf
// will ever hide it falls off then: that is further than `reach` from the middle of the trunk.
void wake_wood(std::vector<Corner>& of, size_t first, size_t boughs, const Thing& thing, double reach, BarkSort bark, double green) {
    for (size_t at = first; at < of.size(); at += 4) {
        Corner* const quad = &of[at];
        const double when = 0.6 * hash(static_cast<double>(at - first), thing.x, 75), much = smooth(when, when + 0.4, green);
        if (at >= boughs) {
            double far = 0;
            for (int i = 0; i < 4; i++) far = std::max(far, length(static_cast<double>(quad[i].x) - thing.x, (static_cast<double>(quad[i].y) - thing.y) * 1.2));
            if (far > reach) fold(quad, 1 - smooth(0.25, 0.75, green));
        }
        if (!is_wood(quad[0]) || kind_of_wood(quad[0]) == WoodKind::kBlade) {
            if (much < 1) fold(quad, much);
            continue;
        }
        for (int i = 0; i < 4; i++) change_bark(quad[i], much < 0.5 ? BarkSort::kBare : bark, much);
    }
}

}  // namespace

double reach_of(const Thing& thing) { return forest_tree(kind_of(thing)).radius * thing.r + 6; }

void unfold(std::vector<Corner>& of, size_t first, double much, double own) {
    if (much >= 1) return;
    for (size_t at = first; at < of.size(); at += 4) {
        const double when = 0.62 * hash(static_cast<double>(at - first), own, 74);
        fold(&of[at], smooth(when, when + 0.38, much));
    }
}

void add_tree(const Thing& thing, double green, const Season& season, std::vector<Corner>& to) {
    const ForestKind kind = kind_of(thing);
    const Tree& tree = forest_tree(kind);
    const int size = std::clamp(static_cast<int>(std::lround((thing.r - kSmallest) / kStep)), 0, kSizes - 1);
    const int variant = static_cast<int>(hash(thing.x, thing.y, 71) * kTreeVariants), number = static_cast<int>(hash(thing.x, thing.y, 72) * PlantCorner::kBoughs);
    const bool mirrored = hash(thing.x, thing.y, 73) > 0.5;
    const Grown& parts = grown(kind, variant, size, season);
    const double left = mirrored ? thing.x + tree.middle : thing.x - tree.middle, foot = thing.y + tree.stands;
    const size_t wood = to.size();
    plant_there(parts.foot, left, foot, 0, mirrored, number, to);
    const size_t boughs = to.size();
    plant_there(parts.boughs, left, foot, 0, mirrored, number, to);
    wake_wood(to, wood, boughs, thing, parts.reach, parts.bark, green);
    const size_t first = to.size();
    plant_there(parts.crown, left, foot, 0, mirrored, number, to);
    unfold(to, first, green, thing.x);
}

}  // namespace reclaim
