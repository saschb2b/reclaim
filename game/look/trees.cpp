#include "game/look/trees.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <tuple>

#include "view/forest_crowns.h"
#include "view/forest_trees.h"
#include "view/limbs.h"
#include "view/season_leaves.h"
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
    tree.turns = turns_in_our_land(tree, variant);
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
    // That of a fir is as red as a brick, and that of a young lime as pale as a birch. Ours are old.
    parts.bark = tree.bark == BarkSort::kScaly ? BarkSort::kDeep : tree.bark == BarkSort::kSmooth ? BarkSort::kFurrowed : tree.bark;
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
void wake_wood(std::vector<Corner>& of, size_t first, size_t boughs, const Thing& thing, double reach, BarkSort bark, double green, double moss, bool sleeps) {
    for (size_t at = first; at < of.size(); at += 4) {
        Corner* const quad = &of[at];
        const double when = 0.6 * hash(static_cast<double>(at - first), thing.x, 75), much = sleeps ? 0.6 + 0.4 * smooth(when, when + 0.4, green) : smooth(when, when + 0.4, green);
        if (at >= boughs) {
            double far = 0;
            for (int i = 0; i < 4; i++) far = std::max(far, length(static_cast<double>(quad[i].x) - thing.x, (static_cast<double>(quad[i].y) - thing.y) * 1.2));
            if (far > reach) fold(quad, 1 - smooth(0.25, 0.75, green));
        }
        if (!is_wood(quad[0]) || kind_of_wood(quad[0]) == WoodKind::kBlade) {
            if (const double left = much * smooth(0.3, 0.7, moss); left < 1) fold(quad, left);  // Grass at its foot goes with the moss.
            continue;
        }
        for (int i = 0; i < 4; i++) {
            change_bark(quad[i], sleeps ? (much < 0.8 ? BarkSort::kFurrowed : bark) : much < 0.5 ? BarkSort::kBare : bark, much * moss);
            shade_wood(quad[i], 1 - (at >= boughs ? 0.75 : 0.35) * green);  // by the leaves above it
        }
    }
}

// --- From above ------------------------------------------------------------------------------------------------------

// A bough and what grows out of it. The eye is above, so all of them spread, and hardly rise.
void add_bare_bough(const Vector& from, double turn, double far, double thick, int depth, int number, double own, std::vector<Corner>& to) {
    const auto dice = [&](int salt) { return hash(own, number, 900 + salt) * 2 - 1; };
    const auto on = [&](double way, double along) { return Vector{std::cos(way) * along, std::sin(way) * along, along * 0.22}; };
    const Vector knee = from + on(turn + 0.20 * dice(0), far * 0.50), tip = knee + on(turn + 0.45 * dice(1), far * 0.50);
    constexpr double kDark = 0.32;  // from above it is less pale than the ground
    Limb limb;
    limb.bends = {{from, thick, kDark}, {knee, thick * 0.62, kDark}, {tip, 0.22, kDark}};
    limb.bark = BarkSort::kBare;
    limb.is_aloft = true;
    for (const LimbQuad& quad : grow_limb(limb)) {
        if (quad.facing.z < 0) continue;
        for (const WoodCorner& corner : quad.corners) to.push_back(corner.packed());
    }
    if (depth <= 0) return;
    const double side = dice(2) < 0 ? -1 : 1;
    add_bare_bough(from + (knee - from) * 0.75, turn + side * (0.62 + 0.18 * dice(3)), far * 0.52, thick * 0.55, depth - 1, number * 2 + 1, own, to);
    add_bare_bough(knee + (tip - knee) * 0.25, turn - side * (0.58 + 0.18 * dice(4)), far * 0.42, thick * 0.45, depth - 1, number * 2 + 2, own, to);
}

const std::vector<Corner>& grown_from_above(ForestKind kind, int variant, int size, const Season& season, bool lives) {
    static std::map<std::tuple<int, int, int, int, bool>, std::vector<Corner>> all;
    const auto key = std::make_tuple(static_cast<int>(kind), variant, size, static_cast<int>(season.kind), lives);
    const auto found = all.find(key);
    if (found != all.end()) return found->second;
    const double much = kSmallest + kStep * size;
    Tree tree = forest_tree(kind);
    tree.season = season;
    tree.turns = turns_in_our_land(tree, variant);
    for (double* const part : {&tree.high, &tree.radius, &tree.rise, &tree.bulge}) *part *= much;
    std::vector<Corner> grown;
    if (lives) {
        PlantSight sight;
        sight.cosine = 1, sight.sine = 0;
        grown = grow_tree(tree, variant % variants_of(tree), sight, trunk_for(tree, variant)).crown;
    } else {
        const int boughs = 5 + variant % 3;
        const double own = variant * 13 + size, first = hash(own, 0, 899) * kTau;
        for (int i = 0; i < boughs; i++) {
            const double turn = first + kTau * (i + 0.5 * hash(own, i, 898)) / boughs;
            add_bare_bough({tree.middle, 0, 0}, turn, tree.radius * (0.72 + 0.38 * hash(own, i, 897)), 1.7, 2, 1 + i * 16, own, grown);
        }
        begin_again(grown);
    }
    return all.emplace(key, std::move(grown)).first->second;
}

// The same tree as nets. Their pictures cannot change by themselves, so the dead trunk gives way to the living one, and the crown comes out of the dead boughs.
struct Nets {
    std::vector<Corner> dead_foot, foot, boughs, crown;
};

const Nets& nets(ForestKind kind, int variant, int size) {
    static std::map<std::tuple<int, int, int>, Nets> all;
    const auto key = std::make_tuple(static_cast<int>(kind), variant, size);
    const auto found = all.find(key);
    if (found != all.end()) return found->second;
    const double much = kSmallest + kStep * size;
    Tree tree = forest_tree(kind);
    const int trunk = trunk_for(tree, variant);
    Nets parts;
    parts.foot = grow_net(tree, trunk).foot;
    parts.dead_foot = grow_net(dead_tree(), trunk).foot;
    for (double* const part : {&tree.high, &tree.radius, &tree.rise, &tree.bulge}) *part *= much;
    parts.crown = grow_net(tree, variant % variants_of(tree), {}, much).crown;
    const double wide = clamp(0.95 * tree.radius, 21, 27);
    parts.boughs = grow_net(dead_tree(wide), variant, {}, wide / dead_tree().radius).crown;
    return all.emplace(key, std::move(parts)).first->second;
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

// Slowly enough to look at it: every leaf is a bud first and grows for long. The dark inside of a crown comes last, or it would hang there as a black disc.
void come_into_leaf(std::vector<Corner>& of, size_t first, double much, double own) {
    if (much >= 1) return;
    for (size_t at = first; at < of.size(); at += 4) {
        const uint32_t colour = of[at].colour;
        const bool is_inside = static_cast<PlantShape>(colour >> 24 & 7) == PlantShape::kHollow;
        const double dark = is_inside ? 1 : 1 - smooth(0.25, 0.60, (colour >> 16 & 255) / 255.0), number = hash(static_cast<double>(at - first), own, 74), when = lerp(0.42 * number, 0.72 + 0.08 * number, dark);
        fold(&of[at], smooth(when, lerp(when + 0.55, 1, dark), much));
    }
}

void swell(std::vector<Corner>& of, size_t first, double much, double x, double y) {
    if (much >= 1) return;
    const float part = static_cast<float>(much), at_x = static_cast<float>(x), at_y = static_cast<float>(y);
    for (size_t at = first; at < of.size(); at += 4) {
        if (much <= 0) fold(&of[at], 0);
        else for (size_t i = at; i < at + 4; i++) of[i].x = at_x + (of[i].x - at_x) * part, of[i].y = at_y + (of[i].y - at_y) * part, of[i].z *= part;
    }
}

void add_tree_from_above(const Thing& thing, double green, const Season& season, std::vector<Corner>& to) {
    const ForestKind kind = kind_of(thing);
    const Tree& tree = forest_tree(kind);
    const int size = std::clamp(static_cast<int>(std::lround((thing.r - kSmallest) / kStep)), 0, kSizes - 1);
    const int variant = static_cast<int>(hash(thing.x, thing.y, 71) * kTreeVariants), number = static_cast<int>(hash(thing.x, thing.y, 72) * PlantCorner::kBoughs);
    const bool mirrored = hash(thing.x, thing.y, 73) > 0.5;
    plant_there(grown_from_above(kind, variant, size, season, green > 0.45), mirrored ? thing.x + tree.middle : thing.x - tree.middle, thing.y + tree.stands, 0, mirrored, number, to);
}

void add_tree(const Thing& thing, double green, const Season& season, bool leaves, std::vector<Corner>& to, bool sleeps) {
    if (sleeps) green = std::max(green, 0.07);
    const ForestKind kind = kind_of(thing);
    const Tree& tree = forest_tree(kind);
    const int size = std::clamp(static_cast<int>(std::lround((thing.r - kSmallest) / kStep)), 0, kSizes - 1);
    const int variant = static_cast<int>(hash(thing.x, thing.y, 71) * kTreeVariants), number = static_cast<int>(hash(thing.x, thing.y, 72) * PlantCorner::kBoughs);
    const bool mirrored = hash(thing.x, thing.y, 73) > 0.5;
    const double left = mirrored ? thing.x + tree.middle : thing.x - tree.middle, foot = thing.y + tree.stands;
    if (!leaves) {
        const Nets& own = nets(kind, variant, size);
        const bool lives = green > 0.45;  // The living trunk is open at its top, which only a crown can hide.
        const auto add = [&](const std::vector<Corner>& part, double much) {
            const size_t first = to.size();
            plant_there(part, left, foot, 0, mirrored, number, to);
            for (size_t i = first; i < to.size() && sleeps && (&part == &own.dead_foot || &part == &own.boughs); i++) to[i].colour &= ~0xff0000u;  // It has its bark (kPlantNetVertex).
            swell(to, first, much, thing.x, foot);
        };
        add(own.dead_foot, lives ? 0 : 1), add(own.foot, lives ? 1 : 0);
        add(own.boughs, 1 - smooth(0.6, 0.9, green)), add(own.crown, smooth(0.05, 0.85, green));
        return;
    }
    const Grown& parts = grown(kind, variant, size, season);
    const size_t wood = to.size();
    plant_there(parts.foot, left, foot, 0, mirrored, number, to);
    const size_t boughs = to.size();
    plant_there(parts.boughs, left, foot, 0, mirrored, number, to);
    wake_wood(to, wood, boughs, thing, parts.reach, parts.bark, green, season.is(Season::kAutumn) ? 0.35 : 0.8, sleeps);
    const size_t first = to.size();
    plant_there(parts.crown, left, foot, 0, mirrored, number, to);
    sleeps ? come_into_leaf(to, first, green, thing.x) : unfold(to, first, green, thing.x);
}

}  // namespace reclaim
