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
    double nearer = 0;  // see seat_of
};

// Boughs and trunk are made by themselves, and fit together in the picture of the game's own camera. That one looks down from so far above that nobody sees how far the boughs are behind
// the trunk, and a camera close to the ground shows it. So all of the boughs come towards the first one by this much, until their wood goes on where the foot ends. In its picture nothing moves.
constexpr Vector kToEye{0, 0.559, 0.829}, kLean{0, -0.829, 0.559};
constexpr double kStands = -15.8;  // so far north of the place from which a plant is measured is the middle of its trunk
double seat_of(const std::vector<Corner>& boughs, double middle) {
    constexpr double kTop = 20;  // All of our trunks end there.
    constexpr double kBack = 0.514;               // The old wood leans back by this much for each pixel of its height in the picture.
    double low = 1e9, near = -1e9, far = 1e9;
    const auto place = [](const Corner& corner) { return Vector{corner.x, corner.y, corner.z} + kLean * WoodCorner::kAloft; };
    const auto is_trunk = [&](const Corner& corner) { return std::fabs(static_cast<double>(corner.x) - middle) < 8; };
    for (const Corner& corner : boughs) if (is_trunk(corner)) low = std::min(low, dot(place(corner), kLean));
    for (const Corner& corner : boughs) {
        if (!is_trunk(corner) || dot(place(corner), kLean) > low + 2) continue;
        near = std::max(near, dot(place(corner), kToEye)), far = std::min(far, dot(place(corner), kToEye));
    }
    // The old wood begins at `from` and goes on by `up`. It has to pass the middle of the foot where that ends.
    const Vector from = kLean * (low + 1) + kToEye * ((near + far) / 2), up = kLean + kToEye * kBack;
    const double grown = (kTop - from.z) / up.z;
    return std::max((kStands - from.y - grown * up.y) / (kToEye.y - up.y * kToEye.z / up.z), 0.0);
}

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
    parts.nearer = seat_of(parts.boughs, tree.middle);
    // The foot is a little wider there. It gets narrower towards its end, so that no step is left around the old wood.
    for (Corner& corner : parts.foot) {
        const double part = 0.20 * smooth(13, 21, static_cast<double>(corner.z));
        corner.x = static_cast<float>(lerp(static_cast<double>(corner.x), tree.middle, part)), corner.y = static_cast<float>(lerp(static_cast<double>(corner.y), kStands, part));
    }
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
            if (far > reach) fold(quad, 1 - (sleeps ? smooth(0.55, 0.95, green) : smooth(0.25, 0.75, green)));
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

// What a corner of a leaf says besides its place (PlantCorner::packed)
double along_of(const Corner& corner) { return (static_cast<int>(corner.u) >> 3 & 15) / 15.0; }
double flex_of(const Corner& corner) { return (static_cast<int>(corner.v) & 31) / 31.0; }
// A young leaf is lighter than it will be.
void make_young(Corner& corner, double much) {
    const int first = static_cast<int>(corner.u), own = first >> 7 & 63, lighter = std::min(own + static_cast<int>(36 * much), 63);
    corner.u = static_cast<float>(first + ((lighter - own) << 7));
    const double light = (corner.colour >> 16 & 255) / 255.0;
    corner.colour = (corner.colour & ~0xff0000u) | static_cast<uint32_t>(std::lround(255 * lerp(light, std::max(light, 0.92), much))) << 16;
}
// It grows from its stalk, and is narrow at first.
void grow_leaf(Corner* quad, double much, double wide) {
    if (much <= 0) return fold(quad, 0);
    double low = 1, high = 0;
    for (int i = 0; i < 4; i++) low = std::min(low, along_of(quad[i])), high = std::max(high, along_of(quad[i]));
    Vector from{}, to{};
    double roots = 0, tips = 0;
    for (int i = 0; i < 4; i++) {
        const double along = high > low ? (along_of(quad[i]) - low) / (high - low) : 0.5;
        const Vector at{static_cast<double>(quad[i].x), static_cast<double>(quad[i].y), static_cast<double>(quad[i].z)};
        from = from + at * (1 - along), to = to + at * along, roots += 1 - along, tips += along;
    }
    from = from * (1 / roots), to = to * (1 / tips);
    for (int i = 0; i < 4; i++) {
        const double along = high > low ? (along_of(quad[i]) - low) / (high - low) : 0.5;
        const Vector at{static_cast<double>(quad[i].x), static_cast<double>(quad[i].y), static_cast<double>(quad[i].z)}, on = from + (to - from) * along;
        const Vector place = from + (to - from) * (along * much) + (at - on) * (much * wide);
        quad[i].x = static_cast<float>(place.x), quad[i].y = static_cast<float>(place.y), quad[i].z = static_cast<float>(place.z);
    }
}

// Before anything else there are buds on the bare boughs. Each is a small leaf of this tree. The crown hides them later, and they are gone then.
constexpr double kBudOn = 0.30;  // of the pieces of its boughs
void add_buds(std::vector<Corner>& to, size_t boughs, const Thing& thing, const std::vector<Corner>& crown, double green) {
    size_t like = 0;
    while (like + 4 <= crown.size() && static_cast<PlantShape>(crown[like].colour >> 24 & 7) != PlantShape::kLeaf) like += 4;
    const size_t end = to.size();
    if (like + 4 > crown.size()) return;
    float lowest = 1e9f, highest = -1e9f;
    for (size_t at = boughs; at < end; at++) lowest = std::min(lowest, to[at].z), highest = std::max(highest, to[at].z);
    for (size_t at = boughs; at < end; at += 4) {
        const double number = static_cast<double>(at - boughs);
        if (hash(number, thing.x, 78) > kBudOn) continue;
        Corner bud[4] = {crown[like], crown[like + 1], crown[like + 2], crown[like + 3]};
        const double own = hash(number, thing.x, 79), turn = kTau * hash(number, thing.x, 80), much = smooth(0.08 + 0.07 * own, 0.13 + 0.07 * own, green) * (1 - smooth(0.34, 0.50, green));
        const double size = 1.4 + 1.2 * smooth(0.10, 0.40, green);  // in pixels
        float middle[3] = {};
        for (int i = 0; i < 4; i++) middle[0] += to[at + static_cast<size_t>(i)].x / 4, middle[1] += to[at + static_cast<size_t>(i)].y / 4, middle[2] += to[at + static_cast<size_t>(i)].z / 4;
        if (middle[2] < lowest + 0.35f * (highest - lowest)) continue;  // None on what comes out at its foot
        for (int i = 0; i < 4; i++) {
            const int first = static_cast<int>(bud[i].u);
            const double along = along_of(bud[i]), across = ((first & 7) / 6.0 * 2 - 1) * 0.55, x = std::cos(turn) * along - std::sin(turn) * across, z = std::sin(turn) * along + std::cos(turn) * across;
            bud[i].u = static_cast<float>((first & 0x1fff) | WoodCorner::kAloft << 13);  // It leans back as the bough does.
            bud[i].x = middle[0] + static_cast<float>(x * size * much), bud[i].y = middle[1] + static_cast<float>(0.4 * much), bud[i].z = middle[2] + static_cast<float>(z * size * much);
            bud[i].colour = (bud[i].colour & 0xff000000u) | 0xffb080u;  // lit, and turned to the eye
            make_young(bud[i], 1);
        }
        to.insert(to.end(), bud, bud + 4);
    }
}

// Slowly enough to look at it. What hangs gets longer from above, piece by piece, and every leaf is small and pale before it is full. All its leaves stay narrow, and the dark inside of
// its crown never comes: it is the same tree on every day, only with more and longer strands, and one sees its trunk and its boughs between them.
void come_into_leaf(std::vector<Corner>& of, size_t first, double much, double own) {
    double nearest = 1, farthest = 0;  // how far out the leaves are on their twigs
    for (size_t at = first; at < of.size(); at++) {
        if (static_cast<PlantShape>(of[at].colour >> 24 & 7) != PlantShape::kLeaf || is_wood(of[at])) continue;
        nearest = std::min(nearest, flex_of(of[at])), farthest = std::max(farthest, flex_of(of[at]));
    }
    const double slim = 0.42, old = smooth(0.58, 1, much);
    double before = 1, strand = 0;
    for (size_t at = first; at < of.size(); at += 4) {
        const uint32_t colour = of[at].colour;
        const bool is_inside = static_cast<PlantShape>(colour >> 24 & 7) == PlantShape::kHollow;
        if (is_inside || is_wood(of[at])) {
            fold(&of[at], 0);
            continue;
        }
        const double number = hash(static_cast<double>(at - first), own, 74);
        double flex = 0;
        for (size_t i = at; i < at + 4; i++) flex += flex_of(of[i]) / 4;
        if (flex <= before || farthest <= nearest) strand = hash(static_cast<double>(at - first), own, 81);  // It begins at the bough again.
        before = flex;
        const double out = farthest > nearest ? (flex - nearest) / (farthest - nearest) : number, lies_low = 1 - smooth(0.25, 0.60, (colour >> 16 & 255) / 255.0);
        const double when = 0.12 + 0.50 * strand + 0.18 * out + 0.02 * number + 0.04 * lies_low, age = smooth(when, when + 0.14, much);
        for (size_t i = at; i < at + 4; i++) make_young(of[i], 1 - 0.6 * old);
        grow_leaf(&of[at], age, (0.5 + 0.5 * age) * slim * lerp(lerp(0.16, 0.34, old), 1.45, smooth(0.14, 0.46, out)));  // Where it comes out of the bough a strand is a bare twig.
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

// The picture of a crown cannot get its leaves one by one. Where it sleeps it begins as a low cap on the boughs, and gets longer and wider from there. It fills the last corners again.
static void let_hang(std::vector<Corner>& to, size_t first, const std::vector<Corner>& crown, double green, double left, double foot, bool mirrored, int number, double x) {
    const double comes = smooth(0.16, 0.26, green), wide = comes * lerp(0.62, 1, smooth(0.2, 0.95, green)), tall = comes * lerp(0.30, 1, smooth(0.25, 1, green));
    to.resize(first);
    plant_there(crown, left, foot, 0, mirrored, number, to);
    float top = -1e9f;
    for (size_t i = first; i < to.size(); i++) top = std::max(top, to[i].z);
    for (size_t at = first; at + 4 <= to.size(); at += 4) {
        if (comes <= 0) fold(&to[at], 0);
        else for (size_t i = at; i < at + 4; i++) to[i].x = static_cast<float>(lerp(x, static_cast<double>(to[i].x), wide)), to[i].z = static_cast<float>(lerp(0.8 * static_cast<double>(top), static_cast<double>(to[i].z), tall));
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
        const bool lives = green > (sleeps ? 0.60 : 0.45);  // The living trunk is open at its top, which only a crown can hide.
        const auto add = [&](const std::vector<Corner>& part, double much) {
            const size_t first = to.size();
            plant_there(part, left, foot, 0, mirrored, number, to);
            for (size_t i = first; i < to.size() && sleeps && (&part == &own.dead_foot || &part == &own.boughs); i++) to[i].colour &= ~0xff0000u;  // It has its bark (kPlantNetVertex).
            swell(to, first, much, thing.x, foot);
        };
        add(own.dead_foot, lives ? 0 : 1), add(own.foot, lives ? 1 : 0);
        add(own.boughs, 1 - smooth(0.6, 0.9, green)), add(own.crown, sleeps ? 0 : smooth(0.05, 0.85, green));
        if (sleeps) let_hang(to, to.size() - own.crown.size(), own.crown, green, left, foot, mirrored, number, thing.x);
        return;
    }
    const Grown& parts = grown(kind, variant, size, season);
    const size_t wood = to.size();
    plant_there(parts.foot, left, foot, 0, mirrored, number, to);
    const size_t boughs = to.size();
    plant_there(parts.boughs, left, foot, 0, mirrored, number, to);
    wake_wood(to, wood, boughs, thing, parts.reach, parts.bark, green, season.is(Season::kAutumn) ? 0.35 : 0.8, sleeps);
    if (sleeps) add_buds(to, boughs, thing, parts.crown, green);
    for (size_t i = boughs; i < to.size(); i++) {
        to[i].y += static_cast<float>(kToEye.y * parts.nearer), to[i].z += static_cast<float>(kToEye.z * parts.nearer);
        bring_down(to[i], kLean);
    }
    const size_t first = to.size();
    plant_there(parts.crown, left, foot, 0, mirrored, number, to);
    sleeps ? come_into_leaf(to, first, green, thing.x) : unfold(to, first, green, thing.x);
}

}  // namespace reclaim
