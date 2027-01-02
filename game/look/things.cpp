#include "game/look/things.h"

#include <algorithm>
#include <cmath>

#include "game/look/boards.h"
#include "game/look/her_room.h"
#include "game/look/trees.h"
#include "game/look/home_things.h"
#include "game/look/yard.h"
#include "view/cactus.h"
#include "view/flora.h"
#include "view/paint_box.h"
#include "view/solids.h"
#include "view/village_models.h"
#include "view/water.h"
#include "view/wood.h"

namespace reclaim {

using namespace beyond;

namespace {

using Box = PaintBox;
using Paint = Modeller::Paint;

ModelSpace space_at(double x, double y, double z = 0) {
    ModelSpace space;
    space.corner = {x, y, z}, space.right = {1, 0, 0}, space.down = {0, 1, 0}, space.out = {0, 0, 1};
    return space;
}

Paint stone(Box::Colour colour, double light = 1, bool mossy = false) { return painted(colour, Matter::kRough, light, 0.62, mossy ? kMossy : 0); }
Paint wood(Box::Colour colour, double light = 1, bool upright = false) { return painted(colour, Matter::kWood, light, 0.75, upright ? kGrownUp : 0); }
Paint thatch(Box::Colour colour, double light = 1) { return painted(colour, Matter::kSand, light, 0.70); }

// A boulder that ice has carried here. It has worn off all edges, but not the sides: each of them is broad and has its own slant, and no two boulders have the same ones. `own` tells them
// apart. It lies deeper in the ground than one thinks, so that it is widest a little above the grass.
void add_boulder(Modeller& to, double x, double y, double r, double high, double own, const Paint& paint) {
    constexpr int kSides = 10;
    constexpr double kBuried = 0.3;  // so much of it lies below the ground
    const double seed = std::floor(own * 997), turn = own * 7, wide = r * (1.10 + 0.20 * hash(seed, 1, 701)), half = high / (2 - 2 * kBuried), middle = high - half;
    struct Side {
        Vector way;
        double far;
    };
    Side sides[kSides];
    for (int i = 0; i < kSides; i++) {
        // Six stand around it, three slope down from its top, and the last one is the top. That one is flat: only the six sleepers have a round back.
        const double angle = turn + kTau * (i < 6 ? i / 6.0 : (i - 6) / 3.0 + 0.1) + 0.7 * (hash(seed, i, 702) - 0.5), rises = i < 6 ? -0.15 + 0.45 * hash(seed, i, 703) : i < 9 ? 0.65 + 0.35 * hash(seed, i, 703) : 1.35 + 0.15 * hash(seed, i, 703);
        sides[i] = {{std::cos(angle) * std::cos(rises), std::sin(angle) * std::cos(rises), std::sin(rises)}, i == 9 ? 0.64 + 0.12 * hash(seed, i, 704) : 0.78 + 0.26 * hash(seed, i, 704)};
    }
    const bool is_small = r < 7 || !to.is_fine();
    to.shell(is_small ? 10 : 26, is_small ? 4 : 8, paint, [&](double across, double below) {
        const double angle = -kPi / 2 - kTau * across, falls = (0.0004 + 0.9996 * below) * (kPi / 2 + 0.52);
        const Vector way{std::cos(angle) * std::sin(falls), std::sin(angle) * std::sin(falls), std::cos(falls)};
        // All sides take part, and the nearest one most: where two of them meet, that rounds the edge.
        double sum = 0;
        for (const Side& side : sides) sum += std::pow(std::max(dot(way, side.way), 0.0) / side.far, 12);
        const double far = std::pow(std::max(sum, 1e-9), -1.0 / 12), blunt = far < 0.92 ? far : 0.92 + 0.13 * std::tanh((far - 0.92) / 0.13);  // no corner sticks out like a beak
        const double out = blunt * (1 + 0.07 * (noise(way.x * 2.4 + seed, way.y * 2.4 + way.z * 2 + 40, 705) - 0.5));
        return Vector{x + way.x * out * wide, y + way.y * out * wide * 0.74, std::max(middle + way.z * out * half, -0.4)};
    });
}

// Some lie alone, and some have others beside them, now on this side and now on that.
void add_rock(const Thing& thing, Modeller& to) {
    const double r = thing.r, own = thing.look * 6 + thing.x * 0.01;
    const auto dice = [&](int salt) { return hash(thing.x, thing.y, salt); };
    const double side = dice(706) < 0.5 ? -1 : 1, other = dice(707) < 0.3 ? side : -side;
    const bool mossy = dice(7) > 0.45;
    if (r > 15 && dice(708) < 0.65) add_boulder(to, side * r * (0.62 + 0.40 * dice(709)), -r * (0.70 + 0.25 * dice(710)), r * (0.45 + 0.25 * dice(711)), r * (0.42 + 0.25 * dice(712)), own + 2, stone(Box::kBoulderDark));
    add_boulder(to, 0, -r * 0.42, r, r * (0.58 + 0.28 * thing.look), own, stone(Box::kBoulder, 1, mossy));
    if (r > 11 && dice(713) < 0.55) add_boulder(to, other * r * (0.90 + 0.30 * dice(714)), r * (0.12 - 0.30 * dice(715)), r * (0.22 + 0.22 * dice(716)), r * (0.18 + 0.20 * dice(717)), own + 4, stone(Box::kBoulderLight));
}

void add_crag(const Thing& thing, Modeller& to) {
    const double r = thing.r, own = thing.look * 9;
    add_boulder(to, -r * 0.4, -r * 0.9, r * 1.0, r * (1.9 + thing.look), own, stone(Box::kBoulderDark));
    add_boulder(to, r * 0.35, -r * 0.4, r * 0.86, r * (1.2 + 0.5 * thing.look), own + 1, stone(Box::kBoulder, 1, thing.look > 0.5));
}

// A slab whose corners are broken off, and no side of which is straight. It goes along an edge that runs `slope` pixels down for each one to the right.
struct Slab {
    double x, y, half, deep, low, top, slope;
};
void add_slab(Modeller& to, const Slab& slab, double own, const Paint& paint) {
    // Two halves of its outline: along the front from the left to the right, and back again behind
    Outline outline;
    const int many = std::max(5, static_cast<int>(slab.half / 4));
    for (const double side : {1.0, -1.0}) {
        for (int i = 0; i <= many; i++) {
            const double across = side * (-1 + 2.0 * i / many), corner = std::fabs(across) > 0.99 ? 0.30 : i == 1 || i == many - 1 ? 0.55 + 0.4 * hash(own, i + 40 * side, 45) : 1, out = 0.74 + 0.42 * hash(own, i + 40 * side, 46);
            outline.push_back({slab.x + across * slab.half * (0.97 + 0.05 * hash(own, i, 47)), slab.y - side * slab.deep * corner * out + slab.slope * (slab.x + across * slab.half)});
        }
    }
    to.plate(outline, {slab.x, slab.y + slab.slope * slab.x}, slab.low, slab.top, std::min(1.1, (slab.top - slab.low) * 0.22), paint, 0.4);
}


LedgeForm form_of(const Thing& ledge) { return static_cast<LedgeForm>(static_cast<int>(ledge.look)); }

// The turf that lies over the stone: earth, and what hangs down from it, here much and there none. Dry it is straw, and it gets green with the water.
void add_turf(const Thing& thing, const Look& look, Modeller& to, Modeller& rough) {
    const double half = thing.r, own = thing.look * 97, top = thing.deep;
    const bool is_awake = look.awake > 0.5;
    if (form_of(thing) != LedgeForm::kBroken) {
        Outline outline;
        for (double x = -half - 1; x <= half + 1.01; x += (2 * half + 2) / 14) outline.push_back({x, turf_front(thing, x)});
        for (double x = half + 1; x >= -half - 1.01; x -= (2 * half + 2) / 9) outline.push_back({x, thing.wide * x - 8.5 - 3 * hash(own, x, 66)});
        to.plate(outline, {0, -5}, top - 1.6, top + 0.5, 0.6, painted(is_awake ? Box::kMossStone : Box::kBark, Matter::kEarth, is_awake ? 0.46 : 0.80, 0.8));
    }
    const Box::Colour dry[] = {Box::kThatch, Box::kThatchOld, Box::kStraw}, green[] = {Box::kDarkLeafGreen, Box::kForest, Box::kLeafGreen};
    for (double x = -half; x < half; x += 1.0 + 2.2 * hash(own, x, 68)) {
        const double much = noise((thing.x + x) / 13, 2, 67);
        if (much < 0.30) continue;
        const double y = turf_front(thing, x), leans = 4 * (hash(own, x, 72) - 0.5);
        const int blades = 2 + static_cast<int>(5 * hash(own, x, 73));
        for (int i = 0; i < blades; i++) {
            const double one = x * 9 + i, long_ = (1 + 6 * much) * (0.3 + 0.8 * hash(own, one, 71)), aside = leans + 6 * (hash(own, one, 74) - 0.5), out = 0.8 + 1.8 * hash(own, one, 75);
            const int tone = static_cast<int>(3 * hash(own, one, 69));
            const bool is_green = hash(own, one, 70) < look.awake;
            rough.rod({{{x + 0.3 * aside, y - 2, top}, 0.4}, {{x + 0.6 * aside, y + 0.4 * out, top + 0.9}, 0.45}, {{x + aside, y + out, top - 0.5 * long_}, 0.32}, {{x + 1.2 * aside, y + 0.9 * out, top - long_}, 0.06}},
                      painted(is_green ? green[tone] : dry[tone], Matter::kGrass, (is_green ? 0.62 : 0.66) + 0.30 * hash(own, one, 76), 0.6));
        }
    }
}

// What comes out of the earth below the turf: roots of what grew up there, and with the water creepers that hang down from the edge.
void add_hanging(const Thing& thing, const Look& look, Modeller& rough) {
    const double half = thing.r, own = thing.look * 97, top = thing.deep;
    if (top < 9) return;
    for (double x = -half + 2; x < half - 1; x += 4 + 11 * hash(own, x, 81)) {
        const double long_ = std::min(top - 2, 7 + 14 * hash(own, x, 82)), aside = 7 * (hash(own, x, 83) - 0.5), y = turf_front(thing, x), thick = 0.55 + 0.75 * hash(own, x, 84);
        const Paint wood = painted(hash(own, x, 85) < 0.5 ? Box::kBark : Box::kGreyWood, Matter::kGrass, 0.62, 0.5);
        rough.rod({{{x, y - 3, top - 2.5}, thick}, {{x + 0.2 * aside, y + 0.5, top - 3.5}, thick}, {{x + 0.9 * aside, y + 0.2, top - 0.6 * long_}, 0.7 * thick}, {{x + 0.6 * aside, y + 1.2, top - long_}, 0.15}}, wood);
        if (thick > 0.8) rough.rod({{{x + 0.6 * aside, y + 0.3, top - 0.45 * long_}, 0.6 * thick}, {{x - 0.5 * aside + 2, y + 1.0, top - 0.8 * long_}, 0.12}}, wood);
    }
    if (look.awake < 0.3) return;
    const Box::Colour green[] = {Box::kDarkLeafGreen, Box::kForest, Box::kLeafGreen};
    for (double x = -half; x < half; x += 1.7) {
        const double much = noise((thing.x + x) / 15, 3, 86) - 0.12 * hash(own, x, 87);
        if (much < 0.50) continue;
        const double long_ = std::min(top - 1.5, (6 + 36 * (much - 0.5)) * (0.6 + 0.6 * hash(own, x, 88))) * smooth(0.3, 0.9, look.awake), y = turf_front(thing, x) + 1.2, aside = 3 * (hash(own, x, 89) - 0.5);
        const auto at = [&](double part) { return Vector{x + aside * part, y + 0.8 * std::sin(part * 3), top + 0.6 - long_ * part}; };
        rough.rod({{at(0), 0.35}, {at(0.5), 0.3}, {at(1), 0.1}}, painted(Box::kForest, Matter::kGrass, 0.5, 0.4));
        for (double down = 0.8; down < long_; down += 1.9) {
            const Vector from = at(down / long_);
            const double side = hash(own + x, down, 90) < 0.5 ? -1 : 1, wide = 1.5 + 1.1 * hash(own + x, down, 91);
            rough.rod({{from, 0.25}, {{from.x + side * 0.55 * wide, from.y + 0.7, from.z - 0.2}, 0.85}, {{from.x + side * wide, from.y + 0.8, from.z - 0.9}, 0.08}}, painted(green[static_cast<int>(3 * hash(own + x, down, 92))], Matter::kGrass, 0.60 + 0.35 * hash(own + x, down, 93), 0.6));
        }
    }
}

// A piece of the rock that holds the ground behind it. Its beds lie at the same height all along, whoever made the pieces: a thick one, a thin soft one that the
// weather has eaten away, so that it lies in the dark, and a hard one on top. That one breaks at few places only.
void add_ledge(const Thing& thing, const Look& look, Modeller& to, Modeller& rough) {
    const LedgeForm form = form_of(thing);
    const double half = thing.r, own = thing.look * 97, slope = thing.wide, brim = thing.deep - 1.6;
    if (form == LedgeForm::kBroken) {
        // What has fallen lies below, the largest next to where it was. Stones look out of the earth.
        struct Fallen { double x, y, half, deep, thick, turned, tilted; };
        const auto on_earth = [&](double y) { return thing.deep * smooth(-17, 17, -2 - y); };
        for (const Fallen& one : {Fallen{-12, 21, 12, 7, 6.5, 0.35, -0.30}, {11, 27, 9.5, 5.5, 6, -0.45, 0.24}, {-1, 37, 5, 3.6, 4, 0.8, 0.15}}) {
            const double across = std::cos(one.turned), down = std::sin(one.turned), flat = std::cos(one.tilted), up = std::sin(one.tilted);
            Modeller there = to.set({one.x, one.y, on_earth(one.y)}, {across * flat, down * flat, up}, {-down, across, 0}, {-across * up, -down * up, flat});
            add_slab(there, {0, 0, one.half, one.deep, -3, one.thick, 0}, own + one.half, stone(Box::kBoulderLight, 0.90 + 0.1 * hash(own, one.half, 77), one.half > 10));
        }
        for (int i = 0; i < 16; i++) {
            const double x = (hash(own, i, 78) * 2 - 1) * half * 0.9, y = lerp(-20, 10, hash(own, i, 79)), size = 1 + 3.4 * std::pow(hash(own, i, 80), 2);
            Modeller there = to.set({0, 0, on_earth(y)}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1});
            add_boulder(there, x, y + slope * x, size, size * 0.8, own + i, stone(i % 3 ? Box::kBoulder : Box::kBoulderLight, 0.95));
        }
        add_turf(thing, look, to, rough);
        return;
    }
    struct Bed { double low, top, back; Box::Colour colour; double light, longest; };
    constexpr Bed kLow[] = {{-3, 8.6, 0, Box::kBoulder, 0.94, 15}, {8, 12.4, 3.4, Box::kBoulderDark, 0.74, 13}, {12, 999, 0.6, Box::kBoulderLight, 0.98, 24}};
    // A wall has beds of every thickness, and leans back a little, so that light falls on what comes out.
    constexpr Bed kWall[] = {{-3, 13, 0, Box::kBoulder, 0.90, 21}, {12.4, 16.4, 4.2, Box::kBoulderDark, 0.70, 13}, {16, 43, 1.6, Box::kBoulderLight, 0.94, 17}, {42.4, 45.4, 5.4, Box::kBoulderDark, 0.70, 15}, {45, 57, 3.0, Box::kBoulder, 0.96, 26},
                              {56.4, 62.6, 7.4, Box::kBoulderDark, 0.74, 12}, {62, 88, 4.4, Box::kBoulderLight, 0.98, 19}, {87.4, 91, 7.6, Box::kBoulderDark, 0.72, 14}, {90.4, 999, 5.6, Box::kBoulder, 1.0, 24}};
    const bool is_wall = brim > kWallFrom;
    const std::vector<Bed> beds = is_wall ? std::vector<Bed>(std::begin(kWall), std::end(kWall)) : std::vector<Bed>(std::begin(kLow), std::end(kLow));
    const bool is_shelf = form == LedgeForm::kShelf;
    for (const Bed& bed : beds) {
        const double top = is_wall && brim - bed.top < 4 ? brim : std::min(bed.top, brim);
        if (top < bed.low + 1.5) break;
        const bool is_last = top == brim;
        const double deep = 4.6, front = is_last && is_shelf ? 7 : 0;
        for (double x = -half; x < half - 2;) {
            // A shelf has a single crack. Every other bed has its joints where it likes.
            const double left = half - x, long_ = is_last && is_shelf ? (x < -half + 1 ? 0.64 : 0.36) * half : std::min(left / 2, bed.longest * (0.55 + 0.45 * hash(own + x, bed.low, 50))), middle = x + long_;
            const double out = (is_wall ? 4.4 : is_last && is_shelf ? 3 : 1.8) * (hash(own + x, bed.low, 52) - 0.5);
            add_slab(to, {middle, -deep - bed.back + out + front / 2, long_ + 0.7, deep + front / 2, bed.low, top, slope}, own + x * 7 + bed.low, stone(bed.colour, bed.light + 0.14 * (hash(own + x, bed.low, 51) - 0.5), is_last && hash(own + x, 9, 53) > 0.5));
            x += 2 * long_ + (left / 2 <= long_ ? 1 : 0);
        }
        if (is_last) break;
    }
    if (brim > 4 && has_turf(thing)) add_turf(thing, look, to, rough), add_hanging(thing, look, rough);
    // Rubble at the foot, more of it where a joint is
    const int fallen = static_cast<int>((is_wall ? 13 : 6) * hash(own, 60));
    for (int i = 0; i < fallen && brim > 7; i++) {
        const double size = 1.2 + (is_wall ? 7.5 : 4) * std::pow(hash(own, i, 61), 2), x = (hash(own, i, 62) * 2 - 1) * half, y = 1 + size * 0.7 + (is_wall ? 22 : 8) * std::pow(hash(own, i, 63), 2);
        add_boulder(to, x, y + slope * x, size, size * 0.8, own + i, stone(i % 2 ? Box::kBoulderLight : Box::kBoulder));
    }
}

// A piece of a bank: hard dark earth, and it runs in any direction. The sun cannot show how high an edge is that runs away from us, so its face has the shade
// that it would have if the light were turned, as on a drawn map. The turf leans over it, and roots and stones look out of the earth.
void add_bank_piece(const Thing& thing, const Look& look, Modeller& to, Modeller& rough) {
    const double turn = (thing.look - 0.5) * kTau, out_x = std::cos(turn), out_y = std::sin(turn), high = thing.deep, part = std::min(1.0, high / 14);
    // From there so far along the edge, so far out from it, and so high
    const auto at = [&](double along, double out, double up) { return Vector{along * thing.r + out_x * out, along * thing.wide + out_y * out, up}; };
    const auto noise_at = [&](double along, double size, double up, int salt) { return noise((thing.x + along * thing.r) / size, (thing.y + along * thing.wide) / size + up, salt); };
    // No bed ends in a straight line: how high it lies and how far it comes out goes up and down along the edge.
    struct Bed { double out, up; Box::Colour colour; double light; };
    const Bed beds[] = {{13.0, -0.06, Box::kBark, 0.62}, {8.6, 0.15, Box::kBark, 0.74}, {6.0, 0.34, Box::kBark, 0.70}, {4.2, 0.55, Box::kBark, 0.62}, {2.4, 0.76, Box::kDark, 0.66}, {0.8, 0.92, Box::kDark, 0.44}};
    constexpr size_t kBeds = sizeof(beds) / sizeof(beds[0]);
    const auto place = [&](size_t bed, double along) {
        const int salt = 951 + static_cast<int>(bed);
        const bool is_free = bed > 0 && bed + 1 < kBeds;
        const double out = beds[bed].out * part + (bed ? 2.6 * (noise_at(along, 5, 0, salt) - 0.5) + 2.4 * (noise_at(along, 14, 3, salt) - 0.5) : 0), up = beds[bed].up + (is_free ? 0.22 * (noise_at(along, 9, 7, salt) - 0.5) : 0);
        return at(along, out, up * high);
    };
    for (size_t i = 0; i + 1 < kBeds; i++) {
        const double much = beds[i].light + 0.16 * (noise_at(0.5, 7, 11, 96 + static_cast<int>(i)) - 0.5);
        to.surface(2, 1, painted(beds[i].colour, Matter::kEarth, much, 1), [&](double along, double down) {
            const double across = 1.24 * (1 - along) - 0.12;  // Its neighbours lie over its ends, so no gap is left between them.
            return place(down < 0.5 ? i + 1 : i, across);
        });
    }
    const double own = thing.x * 3.1 + thing.y * 1.7;
    const Box::Colour green[] = {Box::kDarkLeafGreen, Box::kForest, Box::kLeafGreen};
    if (high > 8) {
        if (hash(own, 1, 97) < 0.62) {  // a root of what grew up there, and a thin one that leaves it
            const double from = hash(own, 2, 97), aside = 7 * (hash(own, 3, 97) - 0.5), long_ = (0.35 + 0.5 * hash(own, 4, 97)) * high, thick = 0.5 + 0.7 * hash(own, 11, 97), top = high * 0.86;
            const auto hangs = [&](double out, double way, double down) { const Vector v = at(from, out, top - down); return Vector{v.x - out_y * way, v.y + out_x * way, v.z}; };
            const Paint wood_of_it = painted(hash(own, 9, 97) < 0.5 ? Box::kBark : Box::kGreyWood, Matter::kWood, 0.72, 0.5);
            rough.rod({{hangs(0.6, 0, -1), thick}, {hangs(4.0, 0.2 * aside, 0.12 * long_), thick}, {hangs(5.6, 0.9 * aside, 0.55 * long_), 0.7 * thick}, {hangs(7.4, 0.6 * aside, long_), 0.14}}, wood_of_it);
            if (thick > 0.75) rough.rod({{hangs(5.2, 0.6 * aside, 0.42 * long_), 0.6 * thick}, {hangs(7.4, 2.5 - 0.5 * aside, 0.85 * long_), 0.12}}, wood_of_it);
        }
        if (hash(own, 12, 97) < 0.34) {  // a stone that looks out of the earth
            const double size = 1.0 + 2.4 * std::pow(hash(own, 13, 97), 2), up = lerp(0.10, 0.62, hash(own, 14, 97));
            const Vector sits = at(hash(own, 15, 97), lerp(10, 3.4, up) * part, up * high);
            Modeller there = to.set({0, 0, sits.z - 0.4 * size}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1});
            add_boulder(there, sits.x, sits.y, size, size * 1.1, own, stone(hash(own, 16, 97) < 0.5 ? Box::kBoulder : Box::kBoulderDark, 0.92));
        }
        if (hash(own, 5, 97) < 0.22) {  // one that has come down
            const double size = 1.4 + 3.2 * std::pow(hash(own, 6, 97), 2);
            const Vector lies = at(0.5, 12 + 6 * hash(own, 7, 97), 0);
            add_boulder(to, lies.x, lies.y, size, size * 0.8, own, stone(hash(own, 8, 97) < 0.5 ? Box::kBoulderLight : Box::kBoulder, 0.95));
        }
        const double creeps = noise((thing.x + thing.y) / 15, 3, 86) - 0.12 * hash(own, 17, 97);
        if (look.awake > 0.3 && creeps > 0.50) {  // With the water creepers hang down from the edge.
            const double from = hash(own, 18, 97), long_ = std::min(high - 1.5, (6 + 36 * (creeps - 0.5)) * (0.6 + 0.6 * hash(own, 19, 97))) * smooth(0.3, 0.9, look.awake), aside = 3 * (hash(own, 29, 97) - 0.5);
            const auto along_it = [&](double down) { const Vector v = at(from, turf_reach(thing, from) + 1.2 + 4 * down, high + 0.4 - long_ * down); return Vector{v.x - out_y * aside * down, v.y + out_x * aside * down, v.z}; };
            rough.rod({{along_it(0), 0.35}, {along_it(0.5), 0.3}, {along_it(1), 0.1}}, painted(Box::kForest, Matter::kGrass, 0.5, 0.4));
            for (double down = 0.8; down < long_; down += 1.9) {
                const Vector leaf = along_it(down / long_);
                const double side = hash(own, down, 90) < 0.5 ? -1 : 1, wide = 1.5 + 1.1 * hash(own, down, 91);
                rough.rod({{leaf, 0.25}, {{leaf.x - out_y * side * 0.55 * wide + 0.5 * out_x, leaf.y + out_x * side * 0.55 * wide + 0.5 * out_y, leaf.z - 0.2}, 0.85}, {{leaf.x - out_y * side * wide + 0.6 * out_x, leaf.y + out_x * side * wide + 0.6 * out_y, leaf.z - 0.9}, 0.08}},
                          painted(green[static_cast<int>(3 * hash(own, down, 92))], Matter::kGrass, 0.60 + 0.35 * hash(own, down, 93), 0.6));
            }
        }
    }
    // The turf: a lid that reaches out a little, as the ground behind it. Below that one sees the earth it grows in, dry and awake. It thins out where the bank ends.
    const bool is_awake = look.awake > 0.5;
    const double thins = smooth(3, 12, high);
    const auto reach = [&](double along) { return turf_reach(thing, along) * part; };
    to.surface(2, 1, painted(is_awake ? Box::kMossStone : Box::kTan, Matter::kEarth, is_awake ? 0.62 : 0.78, 0.8), [&](double along, double down) {
        const double across = 1.24 * (1 - along) - 0.12;
        return down < 0.5 ? at(across, -1.5 - 5.5 * noise_at(across, 6, 0, 100), high - 0.3) : at(across, reach(across), high + 0.4 * thins);
    });
    to.surface(2, 1, painted(Box::kDark, Matter::kEarth, 0.62, 0.9), [&](double along, double down) {
        const double across = 1.24 * (1 - along) - 0.12;
        return down < 0.5 ? at(across, reach(across), high + 0.4 * thins) : at(across, reach(across) - 0.9 * part, high - 2.4 * thins - 1.2 * noise_at(across, 4, 5, 101));
    });
    const Box::Colour dry[] = {Box::kThatch, Box::kThatchOld, Box::kStraw};
    for (int i = 0; i < 9 && high > 3; i++) {
        const double along = hash(own, 100 + i, 97), much = noise_at(along, 11, 2, 99);
        if (much < 0.26 || hash(own, 170 + i, 97) > thins) continue;
        const double long_ = (1.0 + 7.0 * much) * (0.3 + 0.8 * hash(own, 110 + i, 97)) * (0.4 + 0.6 * thins), aside = 4 * (hash(own, 120 + i, 97) - 0.5), from = reach(along);
        const int tone = static_cast<int>(3 * hash(own, 130 + i, 97));
        const bool is_green = hash(own, 140 + i, 97) < look.awake;
        const auto blade = [&](double out, double way, double up) { const Vector v = at(along, from + out, high + up); return Vector{v.x - out_y * way, v.y + out_x * way, v.z}; };
        rough.rod({{blade(-1.5, 0, 0.4), 0.4}, {blade(0.8, 0.3 * aside, 0.8), 0.45}, {blade(2.0, 0.7 * aside, -0.5 * long_), 0.32}, {blade(2.0, aside, -long_), 0.06}}, painted(is_green ? green[tone] : dry[tone], Matter::kGrass, 0.70 + 0.32 * hash(own, 150 + i, 97), 0.6));
    }
}

// The roof of a house: so far its eaves reach to both sides, to the north and to the south, how high they are and how much further up its ridge is, how much
// shorter that is on both sides, and where it lies
struct Roof {
    double half, back, front, eaves, rises, shorter, middle;
};

// Bundles of reed in rows, each of which lies over the upper ends of the one below it. No two of them are as long, as thick or as light as each other, and in the
// wet land moss sits between them. In front it ends close to the wall, so that one sees who lives there.
void add_roof(const Roof& roof, bool is_old, double own, Modeller& to) {
    const int kRows = std::max(5, static_cast<int>(std::lround(std::hypot(roof.front - roof.back, 2 * roof.rises) / 13)));  // as long as reed grows
    constexpr double kBundle = 4.6, kThick = 1.9;
    const Box::Colour straw = is_old ? Box::kThatchOld : Box::kThatch;
    const Paint below = thatch(Box::kThatchDark, 0.62);
    // Four slopes, first the one that nobody sees. A place on one of them: from its left end to the right one, and from the eaves up
    const double ridge = roof.half - roof.shorter;
    const auto at = [&](int slope, double across, double up, double out) {
        const double x = lerp(roof.half, ridge, up), north = lerp(roof.back, roof.middle - 2.4, up), south = lerp(roof.front, roof.middle + 2.4, up), z = roof.eaves + roof.rises * (up > 0 ? std::pow(up, 0.92) : up);
        const Vector places[4] = {{lerp(x, -x, across), north - out * 0.7, z + out * 0.7}, {-x - out * 0.7, lerp(north, south, across), z + out * 0.7}, {x + out * 0.7, lerp(south, north, across), z + out * 0.7},
                                  {lerp(-x, x, across), south + out * 0.5, z + out * 0.85}};
        return places[slope];
    };
    for (int slope = 0; slope < 4; slope++) {
        const bool is_side = slope == 1 || slope == 2;
        to.surface(is_side ? 2 : 6, 3, below, [&](double across, double down) { return at(slope, across, 1 - down, -0.4); });
        if (slope == 0) continue;
        for (int row = 0; row < kRows; row++) {
            const double from = static_cast<double>(row) / kRows, till = std::min((row + 1.55) / kRows, 1.0);
            const double wide = is_side ? lerp(roof.front - roof.back, 4.8, from) : 2 * lerp(roof.half, ridge, from);
            const int bundles = std::max(static_cast<int>(std::lround(wide / kBundle)), 2);
            for (int i = 0; i < bundles; i++) {
                const double one = hash(i + 13 * row, own + slope, 121), two = hash(i + 13 * row, own + slope, 122), three = hash(i + 13 * row, own + slope, 123);
                const double left = (i - 0.10) / bundles, right = (i + 1.10) / bundles, foot = std::max(from - (0.045 + 0.05 * one), -0.05);
                const Paint paint = painted(is_old && two > 0.72 ? Box::kThatch : straw, Matter::kSand, (is_old ? 0.74 : 0.80) + 0.34 * two, 0.66, 0);
                to.surface(2, 4, paint, [&](double across, double down) {
                    const double side = across * 2 - 1, along = std::min(down / 0.75, 1.0), up = lerp(till, foot, along), round = 1 - side * side;
                    // It is thickest where it ends, and there it is cut.
                    const double thick = kThick * (0.30 + 0.70 * along) * (0.42 + 0.58 * round) * (0.80 + 0.45 * three);
                    return at(slope, clamp(lerp(left, right, across), -0.01, 1.01), up, down > 0.8 ? -0.6 : thick);
                });
            }
        }
        // Moss in small cushions, many of them side by side, and most where it stays wet longest: near the eaves
        for (int patch = 0; is_old && patch < (is_side ? 3 : 9); patch++) {
            const double over = hash(patch, own + slope, 125), high = 0.06 + 0.80 * std::pow(hash(patch, own + slope, 126), 2), reach = 0.4 + 0.6 * hash(patch, own + slope, 127);
            for (int i = 0; i < 15; i++) {
                const double angle = kTau * hash(i, patch + own, 128), far = std::sqrt(hash(i, patch + own, 129)) * reach, size = (1.9 - 1.0 * far) * (0.7 + 0.5 * hash(i, patch + own, 130));
                const double across = over + std::cos(angle) * far * (is_side ? 0.28 : 0.085), up = high + std::sin(angle) * far * 0.15;
                if (across < 0.01 || across > 0.99 || up < 0.0) continue;
                const Vector middle = at(slope, across, up, kThick * 0.9);
                to.ball({middle.x, middle.y, middle.z - 0.3}, {size, size * 0.8, size * 0.6}, painted(hash(i, patch + own, 131) > 0.5 ? Box::kMossyStone : Box::kLichen, Matter::kEarth, 0.80 + 0.35 * hash(i, patch, 132), 0.8));
            }
        }
    }
    // Its ridge is bound with a roll, over which bent sticks go.
    const double top = roof.eaves + roof.rises;
    to.rod({{{-ridge - 1.5, roof.middle, top - 0.6}, 2.7}, {{-ridge * 0.3, roof.middle, top + 0.5}, 3.1}, {{ridge * 0.4, roof.middle, top + 0.4}, 3.1}, {{ridge + 1.5, roof.middle, top - 0.6}, 2.7}},
           is_old ? painted(Box::kMossyStone, Matter::kEarth, 0.92, 0.8) : thatch(Box::kThatchDark, 1.05));
    for (double x = -ridge + 3; x < ridge - 1; x += 7.5) {
        to.rod({{{x - 1.6, roof.middle + 4.6, top - 3.6}, 0.45}, {{x, roof.middle + 1.6, top + 3.2}, 0.5}, {{x + 1.4, roof.middle - 2.4, top + 2.0}, 0.4}}, wood(Box::kDriftDark));
    }
}

// Her doors are in both ends, as in every house that stands across the wind. From here one sees the leaf of the open one stand out, and the stone before each.
void add_her_doors(const Look& look, double half, Modeller& to) {
    constexpr double kBack = Indoors::kDoorBack, kFront = Indoors::kDoorFront, kTall = 23;
    for (const int side : {-1, 1}) {
        const bool is_open = (side > 0) == look.lee_is_east;
        const auto put = [&](double from, double back, double low, double till, double front, double high, const Paint& paint) { to.block({std::min(side * from, side * till), back, low}, {std::max(side * from, side * till), front, high}, 0.6, paint); };
        put(half - 0.5, kBack - 1.6, 0, half + 1.2, kFront + 1.6, kTall + 1.6, wood(Box::kPlankDark, 1, true));
        put(half, kBack, 0, half + 1.5, kFront, kTall, is_open ? painted(Box::kIndoors, Matter::kEarth, 0.35) : wood(Box::kTentDark, 0.95, true));
        if (!is_open) put(half + 1.2, kBack - 1, 11, half + 2.6, kFront + 1, 13.4, wood(Box::kDrift));
    }
}

// A low house of clay below a thick roof of reed. It has a door on both sides, and only the one in the lee is open.
void add_house(const Thing& thing, const Look& look, Modeller& to) {
    const bool is_hers = thing.look > 3.5;
    const double half = thing.wide / 2, back = -thing.deep, high = is_hers ? 31 : 26, rises = is_hers ? 36 : 23, out = is_hers ? 6 : 5;
    if (look.inside >= 1) return add_sill(to);
    const size_t first = to.corners().size();
    to.block({-half, look.inside > 0 ? -Indoors::kThick : back, 0}, {half, 0, high}, 1.6, painted(Box::kDaub, Matter::kPlaster, 1, 0.70));
    to.block({-half - 0.8, -1.2, 0}, {half + 0.8, 0.8, 4}, 1.2, stone(Box::kBoulderDark));  // a foot of field stones
    for (const double x : {-half + 1.5, -half * 0.36, half * 0.36, half - 1.5}) to.block({x - 1.3, -0.6, 0}, {x + 1.3, 0.9, high}, 0.6, wood(Box::kDriftDark, 1, true));
    if (is_hers) add_her_doors(look, half, to);
    for (const int side : {-1, 1}) {
        if (is_hers) break;
        const double x = side * (half - 11), wide = 5.4, tall = 18;
        const bool is_open = (side > 0) == look.lee_is_east;
        to.block({x - wide - 1.4, -0.4, 0}, {x + wide + 1.4, 1.1, tall + 1.4}, 0.6, wood(Box::kPlankDark, 1, true));
        if (is_open) {
            to.block({x - wide, 0.2, 0}, {x + wide, 1.3, tall}, 0.4, painted(Box::kIndoors, Matter::kEarth, 0.35));
            to.block({x + side * wide - 1.0, 0.6, 0}, {x + side * wide + 1.0, 6.5, tall}, 0.4, wood(Box::kPlank, 1, true));
        } else {
            to.block({x - wide, 0.4, 0}, {x + wide, 1.8, tall}, 0.6, wood(Box::kPlank, 1, true));
            to.block({x - wide, 1.4, tall * 0.62}, {x + wide, 2.3, tall * 0.62 + 1.8}, 0.4, wood(Box::kPlankDark));
        }
    }
    if (is_hers) {
        // Her window, with light behind it, and the step where one hears what lies below
        to.block({-9, -0.4, 8}, {9, 1.2, 20}, 0.6, wood(Box::kPlankDark));
        to.block({-7.4, 0.4, 9.4}, {7.4, 1.6, 18.6}, 0.3, painted(look.lit ? Box::kDimGlow : Box::kNight, look.lit ? Matter::kFire : Matter::kGlass));
        to.block({-0.8, 1.0, 9.4}, {0.8, 2.0, 18.6}, 0.3, wood(Box::kPlankDark));
        const double step = kHouse.step.x - kHouse.x;
        to.block({step - 10, 2, 0}, {step + 10, 13, 2.6}, 1.0, stone(Box::kHerStone));
        add_her_things(look, half, to);
    }
    // The front sinks, and the roof goes back over the house like a blanket.
    const size_t roof = to.corners().size();
    const float opens = static_cast<float>(look.inside), foot = static_cast<float>(thing.y);
    for (size_t i = first; i < roof && opens > 0; i++) to.corners()[i].z *= 1 - 0.84f * opens;
    add_roof({half + out, back - out, 2.6, high - 2.5, rises, is_hers ? 15.0 : 13.0, back / 2 - 1}, look.awake > 0.5, thing.x + thing.y, to);
    const double x = is_hers ? kHearth.x - thing.x : half * 0.38, ridge = high - 2.5 + rises, middle = back / 2 - 1;
    to.block({x - 3.4, middle - 4, ridge - 6}, {x + 3.4, middle + 2, ridge + 8}, 1.0, stone(Box::kBoulder));
    to.block({x - 4.2, middle - 4.8, ridge + 6.4}, {x + 4.2, middle + 2.8, ridge + 8.8}, 0.8, stone(Box::kBoulderDark));
    for (size_t i = roof; i < to.corners().size() && opens > 0; i++) {
        Corner& corner = to.corners()[i];
        corner.y = foot + static_cast<float>(back) + (corner.y - foot - static_cast<float>(back)) * (1 - opens);
        corner.z *= 1 - 0.35f * opens;
    }
}

// The mill at the brook. Its wheel stands still as long as there is no water.
void add_mill(const Look& look, Modeller& to) {
    const double r = 19;
    to.block({-3, -9, 0}, {3, -5, r + 3}, 1, wood(Box::kDriftDark, 1, true));
    const auto at = [&](double angle, double far, double y) { return Vector{std::cos(angle) * far, y, r - 2 + std::sin(angle) * far}; };
    for (int i = 0; i < 8; i++) {
        const double angle = look.turned + kTau * i / 8;
        to.rod({{at(angle, 0, -2), 1.1}, {at(angle, r, -2), 0.9}}, wood(Box::kDrift));
    }
    std::vector<Modeller::Knot> rim;
    for (int i = 0; i <= 24; i++) rim.push_back({at(kTau * i / 24, r, -2), 1.5});
    to.rod(rim, wood(Box::kDriftDark));
    for (int i = 0; i < 12; i++) {
        const double angle = look.turned + kTau * i / 12;
        to.rod({{at(angle, r - 2, -5), 1.5}, {at(angle, r - 2, 3), 1.5}}, wood(Box::kPlank));
    }
    to.ball({0, -1, r - 2}, {3, 2.4, 3}, wood(Box::kDriftDark));
}

// Her stone. It lies in the ground until somebody lifts it, and afterwards it stands.
void add_stone(const Look& look, Modeller& to) {
    const Outline plan = rounded(-9, -6, 9, 3, 3.5);
    if (look.awake < 0.5) to.plate(oval({0, 5}, 14, 7, 14), {0, 5}, 0, 2.4, 1.4, stone(Box::kHerStoneDark, 1, true));
    to.tapered({-9.5, -6.5, 9.5, 2.5, 0}, {-6.5, -5, 7, 0.5, 29}, 2.6, stone(Box::kHerStone, 1, true), 1.4);
    // A line that winds inwards. It has a light of its own once the water has heard it.
    std::vector<Modeller::Knot> line;
    for (int i = 0; i <= 26; i++) {
        const double angle = i * 0.52, far = 1.0 + i * 0.19;
        const double z = 17 + std::sin(angle) * far;
        line.push_back({{std::cos(angle) * far, 2.4 - z * 0.066, z}, 0.62});
    }
    const bool is_awake = look.awake > 0.02;
    to.rod(line, painted(is_awake ? Box::kMarkAwake : Box::kMark, is_awake ? Matter::kFire : Matter::kRough, is_awake ? 1.0 : 0.8));
}

void add_thorn(const Look& look, Modeller& to) {
    const double grown = 1 + 0.32 * look.garden;
    const Paint bark = painted(Box::kDriftDark, Matter::kWood, 1, 0.8, kGrownUp);
    const auto rod = [&](std::initializer_list<Modeller::Knot> knots) {
        std::vector<Modeller::Knot> all;
        for (const Modeller::Knot& knot : knots) all.push_back({knot.at * grown, knot.thick * (0.8 + 0.2 * grown)});
        to.rod(all, bark);
    };
    rod({{{2, -6, 20}, 1.6}, {{8, -9, 29}, 1.1}, {{15, -8, 38}, 0.4}});
    rod({{{0, -5, 26}, 1.5}, {{2, -9, 38}, 0.9}, {{-1, -9, 47}, 0.3}});
    rod({{{0, 0, 0}, 4.6}, {{-3, -2, 9}, 3.4}, {{-1, -4, 19}, 2.7}, {{2, -5, 29}, 1.7}, {{5, -5, 40}, 0.5}});
    rod({{{-2, -3, 15}, 2.0}, {{-9, -4, 23}, 1.3}, {{-16, -3, 33}, 0.4}});
    rod({{{-8, -4, 22}, 1.0}, {{-13, -2, 24}, 0.7}, {{-19, -1, 29}, 0.3}});
    rod({{{1, -3, 24}, 1.3}, {{8, -1, 28}, 0.8}, {{13, 1, 35}, 0.3}});
    for (const double x : {-6.0, 6.0}) rod({{{x * 0.4, 0, 1.5}, 1.8}, {{x * 1.2, 2, 0.2}, 0.9}});
}

// A seed as large as a barrel. The water opens it.
void add_pod(const Look& look, Modeller& to) {
    const double open = smooth(0.4, 1, look.awake) * (look.taken ? 1.25 : 1);
    for (int turn = 0; turn < 2; turn++) {
        for (int i = 0; i < 6; i++) {
            const double angle = -kPi / 2 + kTau * (i + 0.5 * turn) / 6;
            const bool is_front = std::sin(angle) > 0;
            if (is_front != (turn == 1)) continue;
            const double out = 7 + 13 * open, up = 20 - 9 * open;
            const Vector foot{std::cos(angle) * 5, std::sin(angle) * 3.4 - 4, 1}, belly{std::cos(angle) * (9 + 4 * open), std::sin(angle) * (6 + 3 * open) - 4, 9 - 2 * open};
            const Vector tip{std::cos(angle) * (out * open + 1.6), std::sin(angle) * (out * open * 0.7 + 1) - 4, up};
            to.rod({{foot, 2.6}, {belly, 5.2 - open}, {{(belly.x + tip.x) / 2, (belly.y + tip.y) / 2, (belly.z + tip.z) / 2 + 1}, 4.0 - open}, {tip, 0.8}}, painted(open > 0.3 ? Box::kHuskOpen : i % 2 ? Box::kHusk : Box::kHuskLight, Matter::kLeaves, 1, 0.7));
        }
        if (turn == 0 && open > 0.2 && !look.taken) to.ball({0, -4, 9}, {5.5 * open, 4.4 * open, 5.5 * open}, painted(Box::kHeart, Matter::kFire));
    }
}

// As high as the knee of an old woman. In the yard of the beginning it goes from north to south, and whoever sits on it has the gate behind her.
void add_bench(Modeller& to, bool goes_south) {
    constexpr double kHigh = 5.2, kThick = 1.7, kHalf = 18, kFoot = 13;
    if (goes_south) {
        for (const double y : {-kFoot, kFoot}) to.block({-3.5, y - 2, 0}, {3.5, y + 2, kHigh - kThick}, 0.8, wood(Box::kDriftDark, 1, true));
        to.block({-5, -kHalf, kHigh - kThick}, {5, kHalf, kHigh}, 0.7, wood(Box::kDrift));
        return;
    }
    for (const double x : {-kFoot, kFoot}) to.block({x - 2, -8, 0}, {x + 2, -1, kHigh - kThick}, 0.8, wood(Box::kDriftDark, 1, true));
    to.block({-kHalf, -9.5, kHigh - kThick}, {kHalf, 0.5, kHigh}, 0.7, wood(Box::kDrift));
}

void add_sign(Modeller& to) {
    to.rod({{{0, -1, 0}, 1.8}, {{0.6, -1, 25}, 1.5}}, wood(Box::kDriftDark, 1, true));
    const Outline arrow{{-12, -26}, {-12, -15}, {9, -15}, {15, -20.5}, {9, -26}};
    Modeller board = to.upright({0, 1.4, 0});
    board.plate({arrow.rbegin(), arrow.rend()}, {0, -20.5}, 0, 2.2, 0.6, wood(Box::kPlank));
}

// What the wind has let fall behind a rock. It is highest there, and runs out in a tongue. With the water it goes: grass holds what is left of it.
void add_drift(const Thing& thing, const Look& look, Modeller& to, Modeller& rough) {
    const double left = 1 - look.awake, r = thing.r, far = r * (2.3 + 1.1 * thing.look), high = r * 0.44 * left, own = thing.x + thing.y;
    if (left < 0.02) return;
    const auto at = [&](double across, double down) {
        // The wind frays it: it ends in tongues, and those of its two sides have nothing to do with each other.
        const double side = down * 2 - 1, which = side < 0 ? 31 : 32, tongues = 0.42 + 0.72 * noise(across * far / 8 + own, which, 704) + 0.75 * (noise(across * far / 3 + own, which, 705) - 0.5);
        const double wide = lerp(1, tongues, smooth(0.15, 0.8, std::fabs(side)) * smooth(0, 0.2, across)), long_ = 0.80 + 0.34 * noise(side * 2.2 + own, 33, 706) + 0.24 * noise(side * 8 + own, 34, 707);
        const double half = r * 0.80 * std::pow(1 - across, 0.55), bend = r * 0.20 * std::sin(across * 3 + thing.look * 6) * across;
        // Its crest lies a little to the south, and it is as steep behind that as sand can be.
        const double over = side < 0.2 ? smooth(-1, 0.2, side) : 1 - smooth(0.2, 1, side);
        return Vector{far * across * long_, bend - r * 0.42 + side * half * 0.70 * wide, high * std::pow(1 - across, 1.25) * over * (0.86 + 0.28 * noise(across * 5 + own, side * 2 + 5, 708))};
    };
    to.surface(to.is_fine() ? 26 : 14, 8, painted(Box::kBlownSand, Matter::kSand, 1, 0.55), at);
    // Grass that it has covered comes up through it again, most where the sand is thin.
    const Box::Colour dry[] = {Box::kThatch, Box::kThatchOld, Box::kStraw};
    for (int tuft = 0; tuft < 4 + static_cast<int>(r / 2.5); tuft++) {
        const double across = 0.12 + 0.84 * hash(own, tuft, 709), down = hash(own, tuft, 710);
        const Vector foot = at(across, down);
        for (int i = 0; i < 2 + static_cast<int>(3 * hash(own, tuft, 711)); i++) {
            const double one = hash(own + i, tuft, 712), lean = 4.4 * (one - 0.35), tall = (4.0 + 4.4 * hash(own + i, tuft, 713)) * (0.6 + 0.4 * across), aside = 1.5 * (hash(own + i, tuft, 714) - 0.5);
            rough.rod({{{foot.x + aside, foot.y, foot.z - 0.4}, 0.42}, {{foot.x + aside + lean, foot.y + 0.4, foot.z + tall}, 0.05}}, painted(dry[static_cast<int>(3 * one)], Matter::kGrass, 0.78 + 0.25 * one, 0.6));
        }
    }
}

void add_bones(Corners& to, double x, double y) {
    const VillageBody* const bones = find_bones(42, 82);  // of the village's desert
    if (!bones) return;
    Modeller there(space_at(x - 16, y - 17), true, to);
    bones->model(there, 3);
    bones->around(there, 3);
}

// The flower of one, for the lighter qualities: two rings of pointed petals
void add_star(const Vector& at, PlantColours colours, Modeller& to) {
    const Box::Colour colour = colours == kYellowColours ? Box::kCitron : colours == kWhiteColours ? Box::kSnow : Box::kPaleAmethyst;
    for (int i = 0; i < 9; i++) {
        const bool is_inner = i > 5;
        const double angle = kTau * (is_inner ? (i - 6) / 3.0 + 0.08 : i / 6.0), far = is_inner ? 3.4 : 5.6;
        const Vector tip{at.x + std::cos(angle) * far, at.y + std::sin(angle) * far, at.z + (is_inner ? 3.0 : 1.4)}, half{(at.x + tip.x) / 2, (at.y + tip.y) / 2, at.z + (is_inner ? 1.4 : 0.4)};
        to.rod({{at, 0.5}, {half, 1.2}, {tip, 0.15}}, painted(colour, Matter::kPlaster, is_inner ? 1.1 : 0.95, 0.7));
    }
}

// One of those in the village. When the water has come its dry star is a flower.
void add_cactus(const Thing& thing, const Look& look, bool leaves, Modeller& body, Corners& to) {
    const Tree& tree = *find_tree(45, 79);
    constexpr int kVariants = 36, kShift = 27;
    const int variant = static_cast<int>(thing.look * kVariants) % (leaves ? kVariants : kPlantCells[kCactusPicture].variants);  // There are pictures of the first ones only.
    std::vector<Corner> grown = grow_cactus(tree, variant);
    const auto colours_of = [](const Corner& corner) { return corner.colour >> kShift; };
    const auto give = [](Corner& corner, PlantColours colours) { corner.colour = (corner.colour & ((1u << kShift) - 1)) | static_cast<uint32_t>(colours) << kShift; };
    float top = 0, middle[2] = {}, count = 0;
    for (const Corner& corner : grown) if (!is_wood(corner) && colours_of(corner) == kCactusColours) top = std::max(top, corner.z);
    const auto is_star = [&](const Corner& corner) { return !is_wood(corner) && colours_of(corner) == kDryColours && corner.z > top - 0.5f; };
    for (const Corner& corner : grown) if (is_star(corner)) middle[0] += corner.x, middle[1] += corner.y, count++;
    const PlantColours blossom = thing.look < 0.4 ? kYellowColours : thing.look < 0.7 ? kWhiteColours : kVioletColours;
    if (!leaves) {
        const Plant net = grow_net(tree, variant);
        plant_there(net.crown, thing.x - tree.middle, thing.y + tree.stands, 0, false, 0, to);
        if (count < 1) return;  // Not every one has a star.
        // Its picture has the dry star, and the flower lies on that. A card would have the shade that its root has, on the ground behind the cactus.
        if (look.awake > 0.4) add_star({static_cast<double>(middle[0] / count) - tree.middle, tree.stands + static_cast<double>(middle[1] / count) + 7, static_cast<double>(top) + 5}, blossom, body);
        return;
    }
    const float opens = static_cast<float>(1 + 0.55 * smooth(0.4, 1, look.awake));
    for (Corner& corner : grown) {
        if (is_star(corner) && look.awake > 0.4) {
            corner.x = middle[0] / count + (corner.x - middle[0] / count) * opens, corner.y = middle[1] / count + (corner.y - middle[1] / count) * opens;
            give(corner, blossom);
        } else if (!is_wood(corner) && colours_of(corner) == kCactusColours) {
            give(corner, kHedgeColours);  // Those of the village are the needles of a fir here.
        }
    }
    plant_there(grown, thing.x - tree.middle, thing.y + tree.stands, 0, false, 0, to);
}

// `size` says how much of the tree that has a picture it is.
void add_leaves(const Tree& tree, double size, int variant, double x, double y, double own, bool leaves, Corners& to, double open = 1) {
    const Plant plant = leaves ? grow_tree(tree, variant) : grow_net(tree, variant, {}, size);
    const int number = static_cast<int>(own * PlantCorner::kBoughs);
    const bool mirrored = own > 0.5;
    const double left = x - tree.middle;
    const size_t first = to.size();
    plant_there(plant.foot, mirrored ? x + tree.middle : left, y, 0, mirrored, number, to);
    plant_there(plant.crown, mirrored ? x + tree.middle : left, y, 0, mirrored, number, to);
    if (leaves) unfold(to, first, open, x);
    else swell(to, first, open, x, y);
}

}  // namespace

Tree alder(double size) {
    Tree tree = large_tree();
    for (double* const part : {&tree.high, &tree.radius, &tree.rise, &tree.bulge, &tree.trunk, &tree.stands}) *part *= size;
    tree.leaf = 5.6;
    return tree;
}

Tree bush(double size, bool is_dry) {
    Tree tree = is_dry ? dead_bush() : flora_of(kOwnLand).bush;
    for (double* const part : {&tree.high, &tree.radius, &tree.rise, &tree.bulge}) *part *= size;
    if (size > 1.4) tree.boughs[0] = 6, tree.boughs[1] = 3;
    return tree;
}

bool changes(Thing::Kind kind) {
    return kind == Thing::kHouse || kind == Thing::kInside || kind == Thing::kMill || kind == Thing::kThorn || kind == Thing::kStone || kind == Thing::kPod || kind == Thing::kFire || kind == Thing::kBush || kind == Thing::kTree ||
        kind == Thing::kCactus || kind == Thing::kDrift || kind == Thing::kLedge || kind == Thing::kBank ||
        kind == Thing::kGate || kind == Thing::kWood;
}

void add_ledge_end(const Thing& ledge, int side, Corners& to) {
    Modeller there(space_at(ledge.x, ledge.y), true, to);
    struct Rubble { double out, down, size, part; };
    constexpr Rubble kBlocks[] = {{14, -9, 6.0, 0.42}, {4, -5, 8.5, 0.92}, {21, -3, 4.2, 0.20}, {11, -1, 7.0, 0.55}, {-2, 3, 6.0, 0.62}, {17, 5, 4.6, 0.24}, {6, 6, 5.4, 0.36}, {-5, 10, 3.6, 0.20}, {11, 12, 3.0, 0.12}};
    for (const Rubble& one : kBlocks) {
        const double own = hash(ledge.x + one.out, side, 101), x = side * (ledge.r + one.out), size = one.size * (0.85 + 0.3 * own);
        add_boulder(there, x, ledge.wide * x + one.down, size, std::max(ledge.deep * one.part, size * 0.5), own * 9, stone(own < 0.6 ? Box::kBoulderLight : Box::kBoulder, 0.88 + 0.14 * own));
    }
}

void add_loose(double x, double y, double z, double r, double own, Corners& to) {
    ModelSpace space = space_at(x, y);
    space.corner.z = z - 0.2 * r;
    Modeller there(space, true, to);
    add_boulder(there, 0, 0, r, r * (0.75 + 0.3 * own), own * 9, stone(own < 0.5 ? Box::kBoulderLight : Box::kBoulder, 0.86 + 0.16 * own));
}

std::vector<CampWood> camp_wood(const Land& land) {
    std::vector<CampWood> all;
    if (std::none_of(land.things.begin(), land.things.end(), [](const Thing& thing) { return thing.kind == Thing::kFire && thing.x == kFire.x && thing.y == kFire.y; })) return all;
    const auto lies = [&](const Point& from, double north, auto&& add) {
        constexpr double kRow = 8;  // Things take turns in rows of a tile, and nobody may sit in the row of his own wood.
        CampWood one;
        one.at = {kFire.x + from.x, kFire.y + from.y}, one.back = kFire.y + north - kRow;
        Modeller there(space_at(one.at.x, one.at.y, land.height_at(one.at.x, one.at.y)), true, one.body);
        add(there);
        all.push_back(std::move(one));
    };
    for (const auto& [from, along] : kLogs) lies(from, std::min(from.y, along.y), [&, from = from, along = along](Modeller& to) { add_log({along.x - from.x, along.y - from.y}, to); });
    for (const Point& seat : kStumps) lies(seat, seat.y, [](Modeller& to) { add_stump(to); });
    return all;
}

double foot_of(const Land& land, const Thing& thing) { 
    if (thing.kind == Thing::kLedge) return land.height_at(thing.x, thing.y - 16) - thing.deep;
    if (thing.kind == Thing::kBoards) return 0;  // They lie from one bank to the other.
    if (thing.kind != Thing::kBank) return land.height_at(thing.x, thing.y);
    const double turn = (thing.look - 0.5) * kTau;
    return land.height_at(thing.x - std::cos(turn) * kCell, thing.y - std::sin(turn) * kCell) - thing.deep;
}

bool has_turf(const Thing& ledge) { return ledge.deep < kWallFrom || noise(ledge.x / 130, ledge.y / 130, 67) > 0.52; }

double turf_front(const Thing& ledge, double x) {
    const LedgeForm form = form_of(ledge);
    const double at = (ledge.x + x) / 10, ragged = noise(at, 1, 65) + 0.4 * noise(at * 2.7, 4, 65) - 0.7;
    const double side = x < 0 ? 1 : 2, bites = 9 * smooth(0.70, 1.0, std::fabs(x) / ledge.r) * (0.35 + 0.65 * hash(ledge.x, side, 98));  // It frays at both ends of a piece, and never ends like a plank.
    return ledge.wide * x + std::max(-bites, -6.5) + (form == LedgeForm::kShelf ? 0.5 + 9 * ragged : form == LedgeForm::kBroken ? -18 + 13 * (x / ledge.r) * (x / ledge.r) + 5 * ragged : 2.6 + 3 * ragged);
}

double turf_reach(const Thing& bank, double along) { return 2.2 + 3.2 * noise((bank.x + along * bank.r) / 5, (bank.y + along * bank.wide) / 5, 98); }

double turf_over(const Land& land, const Thing& ledge, double x, double y) {
    if (ledge.kind == Thing::kBank) {
        const double turn = (ledge.look - 0.5) * kTau, out_x = std::cos(turn), out_y = std::sin(turn), whole = ledge.r * out_y - ledge.wide * out_x;
        const double along = ((x - ledge.x) * out_y - (y - ledge.y) * out_x) / whole, out = (x - ledge.x - along * ledge.r) * out_x + (y - ledge.y - along * ledge.wide) * out_y;
        if (along < 0 || along > 1 || out < -8 || out > 7 || ledge.deep < 5) return -1;
        return out > turf_reach(ledge, along) - 0.6 ? -2 : foot_of(land, ledge) + ledge.deep + 0.2;
    }
    const double across = x - ledge.x, down = y - ledge.y;
    if (std::fabs(across) > ledge.r + 1 || form_of(ledge) == LedgeForm::kBroken || ledge.deep < 5 || !has_turf(ledge) || down < ledge.wide * across - 13 || down > ledge.wide * across + (form_of(ledge) == LedgeForm::kShelf ? 8 : 1)) return -1;
    if (down > turf_front(ledge, across)) return -2;
    return foot_of(land, ledge) + ledge.deep + 0.5;
}

Built build(const Thing& thing, const Look& look, bool leaves) {
    Built built;
    Modeller to(space_at(thing.x, thing.y), true, built.body);
    Modeller rough(space_at(thing.x, thing.y), false, built.body);  // for what is small and many
    const double own = hash(thing.x, thing.y, 17);
    const int variant = static_cast<int>(hash(thing.x, thing.y, 18) * kTreeVariants);
    switch (thing.kind) {
    case Thing::kRock: add_rock(thing, to), built.wide = thing.r * 1.25, built.deep = thing.r * 0.8; break;
    case Thing::kCrag: add_crag(thing, to), built.wide = thing.r * 1.3, built.deep = thing.r * 0.6; break;
    case Thing::kHouse: add_house(thing, look, to), built.wide = thing.wide * 0.62, built.deep = 12; break;
    case Thing::kInside: {
        Modeller room(space_at(kHouse.x, Indoors::kFront), true, built.body);
        add_inside(thing.look, look, room);
        break;
    }
    case Thing::kMill: add_mill(look, to), built.wide = 16, built.deep = 6; break;
    case Thing::kFire: add_fireplace(look, true, to), built.wide = 16, built.deep = 10; break;
    case Thing::kThorn:
        add_thorn(look, to), built.wide = 14, built.deep = 8;
        if (look.garden > 0.05) {
            const double size = 0.62 + 0.16 * look.garden;
            Tree crown = alder(size);
            crown.trunk = 0, crown.high *= 1.15;
            add_leaves(crown, size, variant, thing.x, thing.y - 3, own, leaves, built.plant);
        }
        break;
    case Thing::kStone: add_stone(look, to), built.wide = 14, built.deep = 8; break;
    case Thing::kPod:
        if (look.taken) add_leaves(alder(0.72), 0.72, variant, thing.x, thing.y, own, leaves, built.plant);
        else add_pod(look, to);
        built.wide = 13, built.deep = 8;
        break;
    case Thing::kBush:
        // The withered one goes while the green one comes.
        add_leaves(bush(thing.r / 9, true), thing.r / 9, variant, thing.x, thing.y + 6, own, leaves, built.plant, 1 - smooth(0.2, 0.7, look.awake));
        add_leaves(bush(thing.r / 9, false), thing.r / 9, variant, thing.x, thing.y + 6, own, leaves, built.plant, look.awake);
        built.wide = thing.r, built.deep = thing.r * 0.6;
        break;
    case Thing::kTree: {
        Season season;
        if (look.autumn) season = late_autumn();
        add_tree(thing, look.awake, season, leaves, built.plant, look.sleeps), built.wide = 15 * thing.r, built.deep = 9 * thing.r;
        break;
    }
    case Thing::kBench: add_bench(to, thing.look > 0), built.wide = thing.look > 0 ? 7 : 20, built.deep = thing.look > 0 ? 20 : 8; break;
    case Thing::kGate: add_gate(look.gate, built.body), built.wide = 0; break;
    case Thing::kWall: add_field_wall(thing, built.body); break;
    case Thing::kWood: add_wood_pile(look.autumn, built.body); break;
    case Thing::kSign: add_sign(to), built.wide = 6, built.deep = 4; break;
    case Thing::kCactus: add_cactus(thing, look, leaves, to, built.plant), built.wide = 8, built.deep = 5; break;
    case Thing::kBones: add_bones(built.body, thing.x, thing.y), built.wide = 13, built.deep = 9; break;
    case Thing::kDrift: add_drift(thing, look, to, rough); break;
    case Thing::kBank: add_bank_piece(thing, look, to, rough), built.wide = thing.deep > 6 ? 17 : 0, built.deep = 10; break;
    case Thing::kLedge: add_ledge(thing, look, to, rough), built.wide = thing.look < 2 ? thing.r * 1.1 : 0, built.deep = 10; break;
    case Thing::kBoards: add_boards(thing, to); break;
    }
    return built;
}

}  // namespace reclaim
