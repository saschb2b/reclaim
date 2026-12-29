#include "game/look/things.h"

#include <algorithm>
#include <cmath>

#include "game/look/trees.h"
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

// A boulder of a few flat faces. `own` tells them apart.
void add_boulder(Modeller& to, double x, double y, double r, double high, double own, const Paint& paint) {
    Outline outline;
    constexpr int kSides = 9;
    for (int i = 0; i < kSides; i++) {
        const double angle = kTau * i / kSides + own, far = r * (0.82 + 0.30 * hash(own * 97, i, 41));
        outline.push_back({x + std::cos(angle) * far, y + std::sin(angle) * far * 0.72});
    }
    to.rock(outline, {x + r * (hash(own * 31, 1, 42) - 0.5) * 0.5, y - r * 0.16, high}, 0, high * 0.62, paint);
}

void add_rock(const Thing& thing, Modeller& to) {
    const double r = thing.r, own = thing.look * 6 + thing.x * 0.01;
    const bool mossy = hash(thing.x, thing.y, 7) > 0.45;
    if (r > 15) add_boulder(to, -r * 0.55, -r * 0.75, r * 0.62, r * 0.85, own + 2, stone(Box::kBoulderDark));
    add_boulder(to, 0, -r * 0.42, r * 0.98, r * (1.05 + 0.4 * thing.look), own, stone(Box::kBoulder, 1, mossy));
    if (r > 11) add_boulder(to, r * 0.72, -r * 0.05, r * 0.40, r * 0.42, own + 4, stone(Box::kBoulderLight));
}

void add_crag(const Thing& thing, Modeller& to) {
    const double r = thing.r, own = thing.look * 9;
    add_boulder(to, -r * 0.4, -r * 0.9, r * 1.0, r * (1.9 + thing.look), own, stone(Box::kBoulderDark));
    add_boulder(to, r * 0.35, -r * 0.4, r * 0.86, r * (1.2 + 0.5 * thing.look), own + 1, stone(Box::kBoulder, 1, thing.look > 0.5));
}

// A piece of the rock that holds the ground behind it: flat courses, one on the other, each further back than the one below it. No joint lies over another one.
// Those on top are the broadest, and they stand out over what is below them. What has come off lies at the foot.
void add_ledge(const Thing& thing, Modeller& to) {
    const double half = thing.r, own = thing.look * 97;
    const int courses = thing.deep > 15 ? 4 : thing.deep > 9 ? 3 : 2;
    // Its corners are broken off, and no side is straight.
    const auto slab = [&](double x, double y, double wide, double deep, double low, double top, double salt, const Paint& paint) {
        Outline outline;
        constexpr struct { double x, y; } kAround[] = {{-0.55, -1}, {0.10, -1}, {0.70, -0.94}, {1, -0.45}, {0.98, 0.40}, {0.62, 0.92}, {0.12, 1.04}, {-0.42, 0.90}, {-0.95, 0.62}, {-1, -0.35}};
        int i = 0;
        for (const auto& at : kAround) {
            const double out = 0.88 + 0.24 * hash(salt, i++, 46), aside = at.x * wide * (0.94 + 0.12 * hash(salt, i, 47));
            outline.push_back({x + aside, y + at.y * deep * out + thing.wide * (x + aside)});
        }
        to.plate(outline, {x, y + thing.wide * x}, low, top, std::min(1.1, (top - low) * 0.22), paint, 0.5);
    };
    double low = -2;
    for (int course = 0; course < courses; course++) {
        const bool is_top = course == courses - 1;
        const double high = thing.deep * (course + 1) / courses + (is_top ? 1.2 : 1.6 * (hash(own, course, 48) - 0.5)), back = -2 - 3.1 * course + (is_top ? 2.6 : 0);
        const double deep = is_top ? 9.5 : 7;
        // From the left to the right, and a little over both ends
        for (double x = -half - 5 * hash(own, course, 49); x < half - 3;) {
            const double long_ = (is_top ? 9 : 7) + 8 * hash(own + x, course, 50), middle = x + long_;
            const double tone = 0.86 + 0.26 * hash(own + x, course, 51), out = 2.6 * (hash(own + x, course, 52) - 0.5);
            const bool mossy = is_top && hash(own + x, 9, 53) > 0.62;
            slab(middle, back - deep + out, long_ * 1.05, deep, low - 1, high + (is_top ? 1.6 * (hash(own + x, 3, 54) - 0.4) : 0), own + x * 7 + course,
                 stone(is_top ? Box::kBoulderLight : course % 2 ? Box::kBoulder : Box::kBoulderDark, tone, mossy));
            x += 2 * long_ - 0.5;
        }
        low = high;
    }
    const int fallen = static_cast<int>(5.5 * hash(own, 60));
    for (int i = 0; i < fallen; i++) {
        const double size = 1.4 + 4.6 * std::pow(hash(own, i, 61), 2), x = (hash(own, i, 62) * 2 - 1) * half, y = 1 + size * 0.7 + 7 * std::pow(hash(own, i, 63), 2);
        add_boulder(to, x, y + thing.wide * x, size, size * 0.85, own + i, stone(i % 2 ? Box::kBoulderLight : Box::kBoulder));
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
    constexpr int kRows = 5;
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

// A low house of clay below a thick roof of reed. It has a door on both sides, and only the one in the lee is open.
void add_house(const Thing& thing, const Look& look, Modeller& to) {
    const bool is_hers = thing.look > 3.5;
    const double half = thing.wide / 2, back = -thing.deep, high = is_hers ? 31 : 26, rises = is_hers ? 27 : 23, out = is_hers ? 6 : 5;
    to.block({-half, back, 0}, {half, 0, high}, 1.6, painted(Box::kDaub, Matter::kPlaster, 1, 0.70));
    to.block({-half - 0.8, -1.2, 0}, {half + 0.8, 0.8, 4}, 1.2, stone(Box::kBoulderDark));  // a foot of field stones
    for (const double x : {-half + 1.5, -half * 0.36, half * 0.36, half - 1.5}) to.block({x - 1.3, -0.6, 0}, {x + 1.3, 0.9, high}, 0.6, wood(Box::kDriftDark, 1, true));
    for (const int side : {-1, 1}) {
        const double x = side * (half - (is_hers ? 14 : 11)), wide = is_hers ? 6 : 5.4, tall = is_hers ? 21 : 18;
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
        to.block({half - 24, 2, 0}, {half - 4, 13, 2.6}, 1.0, stone(Box::kHerStone));
    }
    add_roof({half + out, back - out, 2.6, high - 2.5, rises, is_hers ? 15.0 : 13.0, back / 2 - 1}, look.awake > 0.5, thing.x + thing.y, to);
    const double x = half * 0.38, ridge = high - 2.5 + rises, middle = back / 2 - 1;
    to.block({x - 3.4, middle - 4, ridge - 6}, {x + 3.4, middle + 2, ridge + 8}, 1.0, stone(Box::kBoulder));
    to.block({x - 4.2, middle - 4.8, ridge + 6.4}, {x + 4.2, middle + 2.8, ridge + 8.8}, 0.8, stone(Box::kBoulderDark));
}

void add_fire(Modeller& to) {
    for (int i = 0; i < 9; i++) {
        const double angle = -kPi / 2 + kTau * ((i % 2 ? 9 - i / 2 - 1 : i / 2) + 0.5) / 9;  // those behind first
        add_boulder(to, std::cos(angle) * 11, std::sin(angle) * 7 - 1, 3.4, 3.2, i, stone(i % 3 ? Box::kBoulderDark : Box::kBoulder));
    }
    to.rod({{{-7, -3, 1.2}, 1.7}, {{7, 0, 2.2}, 1.5}}, wood(Box::kCoal));
    to.rod({{{-6, 1, 1.4}, 1.6}, {{6, -4, 2.6}, 1.4}}, wood(Box::kDriftDark));
    to.rod({{{-1, 3, 1.2}, 1.5}, {{1, -5, 4.4}, 1.2}}, wood(Box::kCoal));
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

void add_lamp(const Look& look, Modeller& to) {
    to.block({-2.4, -2, 0}, {2.4, 2, 3}, 0.8, stone(Box::kBoulderDark));
    to.rod({{{0, 0, 2}, 1.5}, {{0, 0, 27}, 1.2}}, wood(Box::kDriftDark, 1, true));
    to.tapered({-4, -3.4, 4, 3.4, 27}, {-5.2, -4.4, 5.2, 4.4, 37}, 0.8, painted(look.lit ? Box::kGlow : Box::kPaleGlass, look.lit ? Matter::kFire : Matter::kGlass));
    for (const double x : {-4.8, 4.8}) to.rod({{{x * 0.86, 3.6, 27}, 0.6}, {{x, 4.4, 37}, 0.6}}, painted(Box::kLampIron, Matter::kIron));
    to.tapered({-6.4, -5.4, 6.4, 5.4, 37}, {-1.4, -1.2, 1.4, 1.2, 43}, 0.8, painted(Box::kLampIron, Matter::kIron));
}

void add_bench(Modeller& to) {
    for (const double x : {-13.0, 13.0}) to.block({x - 2, -8, 0}, {x + 2, -1, 7}, 0.8, wood(Box::kDriftDark, 1, true));
    to.block({-18, -9.5, 7}, {18, 0.5, 9.6}, 0.9, wood(Box::kDrift));
}

void add_sign(Modeller& to) {
    to.rod({{{0, -1, 0}, 1.8}, {{0.6, -1, 25}, 1.5}}, wood(Box::kDriftDark, 1, true));
    const Outline arrow{{-12, -26}, {-12, -15}, {9, -15}, {15, -20.5}, {9, -26}};
    Modeller board = to.upright({0, 1.4, 0});
    board.plate({arrow.rbegin(), arrow.rend()}, {0, -20.5}, 0, 2.2, 0.6, wood(Box::kPlank));
}

// What the wind has let fall behind a rock. It is highest there, and runs out in a tongue. With the water it goes: grass holds what is left of it.
void add_drift(const Thing& thing, const Look& look, Modeller& to) {
    const double left = 1 - look.awake, r = thing.r, far = r * (2.3 + 1.1 * thing.look), high = r * 0.44 * left;
    if (left < 0.02) return;
    to.surface(12, 8, painted(Box::kBlownSand, Matter::kSand, 1, 0.55), [&](double across, double down) {
        const double side = down * 2 - 1, half = r * 0.80 * std::pow(1 - across, 0.55), bend = r * 0.20 * std::sin(across * 3 + thing.look * 6) * across;
        // Its crest lies a little to the south, and it is as steep behind that as sand can be.
        const double over = side < 0.2 ? smooth(-1, 0.2, side) : 1 - smooth(0.2, 1, side);
        return Vector{far * across, bend - r * 0.42 + side * half * 0.70, high * std::pow(1 - across, 1.25) * over};
    });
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
    return kind == Thing::kHouse || kind == Thing::kMill || kind == Thing::kThorn || kind == Thing::kStone || kind == Thing::kPod || kind == Thing::kLamp || kind == Thing::kBush || kind == Thing::kTree ||
        kind == Thing::kCactus || kind == Thing::kDrift;
}

Built build(const Thing& thing, const Look& look, bool leaves) {
    Built built;
    Modeller to(space_at(thing.x, thing.y), true, built.body);
    const double own = hash(thing.x, thing.y, 17);
    const int variant = static_cast<int>(hash(thing.x, thing.y, 18) * kTreeVariants);
    switch (thing.kind) {
    case Thing::kRock: add_rock(thing, to), built.wide = thing.r * 1.25, built.deep = thing.r * 0.8; break;
    case Thing::kCrag: add_crag(thing, to), built.wide = thing.r * 1.3, built.deep = thing.r * 0.6; break;
    case Thing::kHouse: add_house(thing, look, to), built.wide = thing.wide * 0.62, built.deep = 12; break;
    case Thing::kMill: add_mill(look, to), built.wide = 16, built.deep = 6; break;
    case Thing::kFire: add_fire(to), built.wide = 16, built.deep = 10; break;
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
        if (look.autumn) season.kind = Season::kAutumn;
        add_tree(thing, look.awake, season, leaves, built.plant), built.wide = 15 * thing.r, built.deep = 9 * thing.r;
        break;
    }
    case Thing::kLamp: add_lamp(look, to), built.wide = 6, built.deep = 4; break;
    case Thing::kBench: add_bench(to), built.wide = 20, built.deep = 8; break;
    case Thing::kSign: add_sign(to), built.wide = 6, built.deep = 4; break;
    case Thing::kCactus: add_cactus(thing, look, leaves, to, built.plant), built.wide = 8, built.deep = 5; break;
    case Thing::kBones: add_bones(built.body, thing.x, thing.y), built.wide = 13, built.deep = 9; break;
    case Thing::kDrift: add_drift(thing, look, to); break;
    case Thing::kLedge: add_ledge(thing, to), built.wide = thing.r * 1.25, built.deep = 11; break;
    }
    return built;
}

}  // namespace reclaim
