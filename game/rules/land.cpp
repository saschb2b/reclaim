#include "game/rules/land.h"
#include "game/rules/indoors.h"
#include "game/rules/yard.h"

#include "game/rules/coming.h"
#include "game/rules/wash.h"

namespace reclaim {

const Line kUpperBrook{{1230, 342}, {1195, 410}, {1120, 490}, {1050, 560}, {1010, 615}};
const Line kThread{{1010, 610}, {1004, 648}, {968, 684}, {918, 716}, {880, 770}, {806, 806}, {735, 835}};
const Line kLowerBrook{{735, 835}, {600, 885}, {480, 960}, {420, 1060}, {390, 1210}};

namespace {

const Line kPaths[] = {
    {{0, 620}, {170, 690}, {290, 800}},
    {{330, 805}, {560, 700}, {760, 560}, {900, 430}, {1080, 352}, {1190, 340}},
    {{1270, 350}, {1500, 440}, {1700, 500}, {1920, 520}},
};

struct Stone {
    double x, y, r;
};
constexpr Stone kRocks[] = {
    {820, 330, 22}, {905, 250, 16}, {1010, 215, 20}, {1090, 286, 11}, {1104, 262, 9}, {1130, 180, 14}, {1395, 290, 22}, {1372, 452, 18}, {1490, 330, 14},
    {700, 430, 16}, {610, 520, 14}, {1240, 560, 16}, {1420, 600, 20}, {1560, 760, 24}, {1330, 990, 20}, {900, 1040, 18}, {640, 1050, 16}, {180, 420, 20},
    {420, 380, 18}, {520, 250, 16}, {1700, 300, 22}, {1760, 700, 18}, {1650, 980, 22}, {1500, 1080, 16}, {262, 560, 12}, {1120, 1080, 16}, {960, 360, 12},
    {1330, 215, 14}, {1300, 470, 11}, {560, 610, 10}, {1010, 470, 12}, {820, 1110, 14}, {1790, 420, 13}, {770, 200, 14},
};

constexpr Point kCactuses[] = {{1452, 792}, {1470, 806}, {1612, 742}, {1708, 822}, {1724, 836}, {1696, 846}, {1540, 936}, {1664, 1010}, {1482, 1010}, {1780, 930}, {1580, 1096}, {1398, 884}, {1330, 700}, {1846, 760}};
constexpr Point kBones{1622, 884};

Land empty_land(bool is_home, int width, int height) {
    Land land;
    land.is_home = is_home;
    land.width = width, land.height = height;
    land.columns = (width + kCell - 1) / kCell, land.rows = (height + kCell - 1) / kCell;
    const size_t cells = static_cast<size_t>(land.columns * land.rows);
    land.solid.assign(cells, 0);
    land.ground.assign(cells, Ground::kGrass);
    for (std::vector<float>* const one : {&land.grass, &land.full, &land.depth, &land.when, &land.fills, &land.green, &land.reed}) one->assign(cells, 0);
    return land;
}

void block(Land& land, double x, double y, double r, Block by = kThere) {
    land.each(x, y, r, [&](int i, double, double) {
        uint8_t& is = land.solid[static_cast<size_t>(i)];
        if (is != kThere) is = by;
    });
}

void add_rock(Land& land, const Stone& stone) {
    land.things.push_back({Thing::kRock, stone.x, stone.y + stone.r * 0.6, stone.r, 0, 0, hash(stone.x, stone.y)});
    land.each(stone.x, stone.y, stone.r, [&](int cell, double, double) {
        const size_t i = static_cast<size_t>(cell);
        land.solid[i] = 1, land.grass[i] = 0;
        if (land.ground[i] != Ground::kSand) land.ground[i] = Ground::kRock;
    });
    // On most days the wind comes from the west. So the sand behind the larger ones tells everybody where it is calm.
    if (stone.r >= 13 && water_at(stone.x + stone.r * 2, stone.y).inside < -8) land.things.push_back({Thing::kDrift, stone.x + stone.r * 0.55, stone.y + stone.r * 0.42, stone.r, 0, 0, hash(stone.x, stone.y, 5)});
}

void add_sands(Land& land) {
    for (const Point& at : kCactuses) {
        land.things.push_back({Thing::kCactus, at.x, at.y, 0, 0, 0, hash(at.x, at.y, 6)});
        block(land, at.x, at.y - 3, 6);
    }
    land.things.push_back({Thing::kBones, kBones.x, kBones.y, 0, 0, 0, 0});
    block(land, kBones.x, kBones.y - 4, 8);
}

// One step in the heath, as high as Taper: rock in the south, with a gentle back, and the way to the spring goes up beside it. Where its edge runs and how high
// it is there. At one place it has broken off, and one sees the earth.
constexpr double kBreak[] = {522, 566}, kShelf[] = {566, 640};
double broken_at(double x) { return smooth(kBreak[0], kBreak[0] + 12, x) * (1 - smooth(kBreak[1] - 12, kBreak[1], x)); }
struct Edge {
    double y, high;
};
Edge edge_at(double x) {
    constexpr double kHigh = 24;
    static const Line kEdge{{430, 505}, {540, 540}, {640, 566}, {760, 572}, {850, 540}, {930, 520}};
    double y = x < kEdge.front().x ? kEdge.front().y : kEdge.back().y;
    for (size_t i = 0; i + 1 < kEdge.size(); i++) {
        if (x >= kEdge[i].x && x < kEdge[i + 1].x) y = lerp(kEdge[i].y, kEdge[i + 1].y, (x - kEdge[i].x) / (kEdge[i + 1].x - kEdge[i].x));
    }
    return {y + 26 * (noise(x / 44, 3, 71) - 0.5) + 10 * (noise(x / 15, 5, 72) - 0.5), kHigh * smooth(430, 520, x) * (1 - smooth(780, 930, x))};
}
double step_at(double x, double y) {
    constexpr double kSteep = 12, kRamp = 170, kBack = 330, kOver = 5;  // So far the turf reaches out over the stone.
    const Edge edge = edge_at(x);
    if (edge.high <= 0) return 0;
    const double north = edge.y - y + kOver, way = 1 - smooth(17, 84, beside(x, y, kPaths[1]).far), deep = std::max(lerp(kSteep, kRamp, way), lerp(kSteep, 34, broken_at(x)));
    return edge.high * smooth(-deep / 2, deep / 2, north) * (1 - smooth(40, kBack, north));
}

// Rock all along it, in pieces that lie against each other. Each knows how the edge runs there. At both ends it gets lower and goes into the ground.
void add_ledges(Land& land) {
    constexpr double kLeast = 3.5, kInTheWay = 9;  // What is lower than the second is only a stone in the grass, and one walks over it.
    for (double x = 436; x < 920;) {
        const bool is_shelf = x >= kShelf[0] && x < kShelf[1], is_broken = x >= kBreak[0] && x < kBreak[1];
        const double half = is_shelf ? (kShelf[1] - kShelf[0]) / 2 : is_broken ? (kBreak[1] - kBreak[0]) / 2 : std::min(14 + 7 * hash(x, 73), x < kBreak[0] ? (kBreak[0] - x) / 2 : 99), middle = x + half;
        const Edge edge = edge_at(middle);
        x += std::max(2 * half, 4.0);
        const double high = is_broken ? edge.high : step_at(middle, edge.y - 8) - step_at(middle, edge.y + 14);  // of what one sees of it
        if (high < kLeast || half < 5 || beside(middle, edge.y, kPaths[1]).far < 34) continue;
        const double runs = (edge_at(middle + half).y - edge_at(middle - half).y) / (2 * half);
        const LedgeForm form = is_shelf ? LedgeForm::kShelf : is_broken ? LedgeForm::kBroken : LedgeForm::kTurf;
        land.things.push_back({Thing::kLedge, middle, edge.y + 7, half, runs, high, static_cast<double>(form) + 0.99 * hash(x, 75)});
        if (is_broken) {
            for (const Point& at : {Point{-12, 26}, {9, 30}}) {  // What lies below. No grass grows through it.
                block(land, middle + at.x, edge.y + at.y, 6);
                land.each(middle + at.x, edge.y + at.y, 15, [&](int cell, double, double) { land.grass[static_cast<size_t>(cell)] = land.full[static_cast<size_t>(cell)] = 0; });
            }
            continue;
        }
        for (double at = -half; at <= half && high > kInTheWay; at += 6) block(land, middle + at, edge.y + runs * at + 1, 8, kSheer);
    }
}

// Trees that wait for the water: willows where its banks will be, and further away oaks, limes and firs in groups. While it is dry they stand there bare.
// None of them is in the way of anybody, and no crown will ever hide a path or a place where something happens.
void add_trees(Land& land) {
    constexpr double kApart = 58, kAtBank = 74, kTrunk = 10, kNever = 1.0;
    constexpr struct { double x, y, r; } kOpen[] = {{kSpring.x, kSpring.y, 128}, {kFire.x, kFire.y + 40, 250}, {kPod.x, kPod.y, 120}, {kShelter.x, kShelter.y, 70}, {kSign.x, kSign.y, 80},
                                                    {kFords[0].x, kFords[0].y, 74}, {kFords[1].x, kFords[1].y, 74}, {560, 780, 110}, {30, 620, 90}, {kBed.x, kBed.y, 90}};
    struct Place { double x, y; };
    std::vector<Place> found;
    const auto is_free = [&](double x, double y, double apart) {
        for (const auto& open : kOpen) if (length(x - open.x, y - open.y) < open.r) return false;
        for (const Place& other : found) if (length(x - other.x, (y - other.y) * 1.15) < apart) return false;
        for (const Thing& thing : land.things) {
            const bool is_edge = thing.kind == Thing::kCrag || thing.kind == Thing::kLedge || thing.kind == Thing::kBush || thing.kind == Thing::kCactus;
            if (length(x - thing.x, y - thing.y) < (is_edge ? 44 : thing.kind == Thing::kRock || thing.kind == Thing::kDrift ? thing.r + 26 : 60)) return false;
        }
        if (sand_at(x, y) > -10) return false;
        if (step_at(x, y + 18) + 4 < step_at(x, y - 18)) return false;  // nor on a steep face
        // The crown will hide what lies up to 84 pixels behind the trunk.
        for (double up = -20; up <= 84; up += kCell) {
            for (double across = -32; across <= 32; across += kCell) {
                const int cell = land.at(x + across, y - up);
                if (cell < 0 || land.ground[static_cast<size_t>(cell)] == Ground::kPath || land.ground[static_cast<size_t>(cell)] == Ground::kBare) return false;
            }
        }
        return true;
    };
    const auto plant = [&](double x, double y, int kind) {
        found.push_back({x, y});
        land.things.push_back({Thing::kTree, x, y, 0.82 + 0.34 * hash(x, y, 84), 0, 0, static_cast<double>(kind)});
        land.each(x, y, kTrunk, [&](int cell, double, double) { land.solid[static_cast<size_t>(cell)] = 1, land.grass[static_cast<size_t>(cell)] = 0; });
    };
    for (const bool at_bank : {true, false}) {
        for (double row = 90; row < land.height - 40; row += 14) {
            for (double column = 60; column < land.width - 60; column += 14) {
                const double x = column + 12 * hash(column, row, 81), y = row + 12 * hash(column, row, 82);
                const Water water = water_at(x, y);
                if (water.when > kNever) continue;
                if (at_bank) {
                    if (water.inside < -27 || water.inside > -15 || hash(x, y, 83) > 0.55 || !is_free(x, y, kAtBank)) continue;
                    plant(x, y, 0);
                } else {
                    // Where many of them stand it is a wood, and further away only a few stand by themselves.
                    const double wood = noise(x / 170, y / 170, 85);
                    if (water.inside > -34 || (wood < 0.52 && hash(x, y, 86) > 0.012) || !is_free(x, y, wood > 0.52 ? kApart : 1.6 * kApart)) continue;
                    const double group = noise(x / 120 + 7, y / 120, 87);
                    plant(x, y, group < 0.42 ? 1 : group < 0.60 ? 2 : hash(x, y, 88) < 0.3 ? 3 : 4);
                }
            }
        }
    }
}

void add_house(Land& land, double x, double y, double wide, double deep, int which) {
    land.things.push_back({Thing::kHouse, x, y + deep / 2, 0, wide, deep, static_cast<double>(which)});
    for (int row = static_cast<int>(std::floor((y - deep / 2) / kCell)); row < (y + deep / 2) / kCell; row++) {
        for (int column = static_cast<int>(std::floor((x - wide / 2) / kCell)); column < (x + wide / 2) / kCell; column++) land.solid[static_cast<size_t>(row * land.columns + column)] = 1;
    }
}

// The earth that has run down where the edge has broken off. It comes out of a narrow place and goes on in tongues, each as far as it could. Between them the old
// grass still stands.
double earth_at(double x, double below) {  // above 0: it lies there
    constexpr double kMiddle = (kBreak[0] + kBreak[1]) / 2;
    constexpr struct { double from, goes, far, wide; } kTongues[] = {{-9, -0.62, 40, 8}, {-1, -0.08, 66, 10}, {9, 0.42, 50, 9}, {14, 1.05, 27, 7}};
    double inside = below > -16 && below < 10 ? 12 - std::fabs(x - kMiddle) : -99;  // the place itself
    for (const auto& one : kTongues) {
        const double part = (below + 8) / (one.far + 8);
        if (part < 0 || part > 1) continue;
        const double middle = kMiddle + one.from + one.goes * std::max(below, 0.0) + 7 * (noise(below / 17, one.from, 83) - 0.5);
        inside = std::max(inside, one.wide * (0.75 + 0.5 * part) * std::sqrt(1 - part * part) - std::fabs(x - middle));
    }
    return inside + 7 * (noise(x / 9, below / 9, 78) - 0.5);
}

// Gives the ground its height. Where it is too steep to walk there is rock, and nothing grows.
void raise(Land& land) {
    constexpr double kTooSteep = 0.62;  // pixels up for each pixel ahead
    const int wide = land.columns + 1;
    for (int row = 0; row <= land.rows; row++) for (int column = 0; column <= land.columns; column++) land.high.push_back(static_cast<float>(step_at(column * kCell, row * kCell) - ditch_at(column * kCell, row * kCell).deep));
    for (int row = 0; row < land.rows; row++) {
        for (int column = 0; column < land.columns; column++) {
            const Point here = land.middle(row * land.columns + column);
            const Edge edge = edge_at(here.x);
            if (earth_at(here.x, here.y - edge.y) > 0) {
                const size_t i = static_cast<size_t>(row * land.columns + column);
                land.full[i] = land.reed[i] = 0, land.ground[i] = Ground::kBare;
            }
            const float* const at = &land.high[static_cast<size_t>(row * wide + column)];
            const double across = static_cast<double>(at[1] + at[wide + 1] - at[0] - at[wide]) / (2 * kCell), down = static_cast<double>(at[wide] + at[wide + 1] - at[0] - at[1]) / (2 * kCell);
            if (length(across, down) < kTooSteep) continue;
            const size_t i = static_cast<size_t>(row * land.columns + column);
            if (!land.solid[i]) land.solid[i] = kSheer;
            if (step_at(here.x, here.y) > 0.75 * edge.high || land.ground[i] == Ground::kBare) continue;  // The turf goes on up to the very edge.
            land.full[i] = land.reed[i] = 0, land.ground[i] = Ground::kRock;
        }
    }
}

Land build_heath() {
    Land land = empty_land(false, 1920, 1200);
    size_t i = 0;
    for (int row = 0; row < land.rows; row++) {
        for (int column = 0; column < land.columns; column++, i++) {
            const double x = (column + 0.5) * kCell, y = (row + 0.5) * kCell;
            const Water water = water_at(x, y);
            land.when[i] = static_cast<float>(water.when);
            double depth = clamp(water.inside / 26, 0, 1);
            bool at_ford = false;
            for (const Point& ford : kFords) {
                const double far = length(x - ford.x, y - ford.y);
                if (far < 34) depth = std::min(depth, 0.38);
                at_ford = at_ford || far <= 46;
            }
            land.depth[i] = static_cast<float>(depth);
            bool on_path = false;
            for (const Line& path : kPaths) on_path = on_path || beside(x, y, path).far < 13 + 4 * noise(x / 20, y / 20, 8);
            const bool is_bare = length(x - kFire.x, (y - kFire.y) * 1.2) < 118 + 26 * noise(x / 30, y / 30, 4) || length(x - 420, y - 950) < 46;
            const bool on_isle = kIsle.inside(x, y) > -4;
            const double sand = sand_at(x, y);
            land.ground[i] = water.inside > -3 ? Ground::kBed : on_path ? Ground::kPath : is_bare ? Ground::kBare : sand > 0 ? Ground::kSand : Ground::kGrass;
            if (land.ground[i] == Ground::kGrass) {
                const double tall = (0.32 + 0.95 * noise(x / 85, y / 85, 1) * (0.6 + 0.6 * noise(x / 24, y / 24, 2))) * (1 - 0.5 * smooth(-40, 0, sand));
                land.full[i] = static_cast<float>(clamp(on_isle ? tall * 0.6 : tall, 0.15, 1));
            }
            const bool on_shore = water.inside > -15 && water.inside < 19 && noise(x / 26, y / 26, 9) > 0.44;
            const bool is_free = length(x - kSpring.x, y - kSpring.y) > 74 && !at_ford && !on_path && length(x - 455, y - 950) > 40;
            // It stands in thick groups with open water between them, low at their edges.
            const double group = 0.8 * noise(x / 17, y / 14, 6) + 0.2 * noise(x / 6, y / 6, 7);
            if (on_shore && is_free && group > 0.50) land.reed[i] = static_cast<float>(clamp(0.40 + 4.5 * (group - 0.50), 0, 1));
            const bool at_edge = y < 30 + 36 * noise(x / 60, 0, 3) || y > land.height - 14 || x > land.width - 14 || x < 12;
            const bool in_gate = (x < 20 && std::fabs(y - 620) < 34) || (x > land.width - 30 && std::fabs(y - 520) < 34);
            if (at_edge && !in_gate) land.solid[i] = 1, land.full[i] = 0;
            if (x < 6) land.solid[i] = 1;
        }
    }
    raise(land);
    land.grass = land.full;
    land.boards = kCrossing;
    land.things.push_back({Thing::kBoards, kCrossing.x, kCrossing.y, 0, kCrossing.wide, kCrossing.deep, 0});
    add_ledges(land);
    for (const Stone& stone : kRocks) if (const Edge edge = edge_at(stone.x); edge.high <= 0 || std::fabs(stone.y - edge.y) > 60) add_rock(land, stone);
    for (double x = 20; x < land.width; x += 38 + 22 * hash(x, 1)) land.things.push_back({Thing::kCrag, x, 34 + 26 * noise(x / 60, 0, 3), 22 + 14 * hash(x, 2), 0, 0, hash(x, 3)});
    for (double y = 80; y < land.height; y += 44) {
        if (std::fabs(y - 620) > 50) land.things.push_back({Thing::kBush, 4, y, 18, 0, 0, hash(1, y)});
        if (std::fabs(y - 520) > 50) land.things.push_back({Thing::kBush, land.width - 4.0, y, 18, 0, 0, hash(2, y)});
    }
    for (double x = 20; x < land.width; x += 40) {
        if (std::fabs(x - 390) > 46) land.things.push_back({Thing::kBush, x, land.height - 2.0, 18, 0, 0, hash(x, 5)});
    }
    add_house(land, 208, 742, 62, 32, 0);
    add_house(land, 392, 720, 62, 32, 1);
    add_house(land, 216, 918, 62, 32, 2);
    add_house(land, 408, 938, 52, 32, 3);
    land.things.push_back({Thing::kMill, 446, 958, 0, 0, 0, 0});
    for (int ridge = 0; ridge < BeanBed::kRidges; ridge++) {
        const double x = BeanBed::kLeft + ridge * BeanBed::kBetween;
        land.things.push_back({Thing::kBeans, x, BeanBed::kTop, 0, BeanBed::kWide, BeanBed::kDeep, 0});
        for (int pair = 0; pair < BeanBed::kPairs; pair++) land.things.push_back({Thing::kBeans, x, BeanBed::kTop + 9 + pair * BeanBed::kStep, 0, 0, 0, static_cast<double>(ridge * BeanBed::kPairs + pair)});
    }
    land.things.push_back({Thing::kDryBeans, Wash::kBeans.x, Wash::kBeans.y, 0, Wash::kWide, Wash::kDeep, 0});
    land.things.push_back({Thing::kTub, Wash::kTub.x, Wash::kTub.y, 0, 0, 0, 0});
    land.things.push_back({Thing::kFire, kFire.x, kFire.y, 0, 0, 0, 0});
    land.things.push_back({Thing::kThorn, kSpring.x, kSpring.y - 30, 0, 0, 0, 0});
    land.things.push_back({Thing::kStone, kSpring.x, kSpring.y, 0, 0, 0, 0});
    land.things.push_back({Thing::kPod, 1052, 756, 0, 0, 0, 0});
    land.things.push_back({Thing::kSign, kSign.x, kSign.y, 0, 0, 0, 0});
    block(land, Wash::kTub.x, Wash::kTub.y, 6);
    block(land, kSpring.x, kSpring.y - 34, 9);
    block(land, kSpring.x, kSpring.y - 2, 9);
    block(land, kFire.x, kFire.y - 2, 8);
    block(land, 1052, 750, 8);
    // From the stone down the road, east of the camp and up the lower brook to the last mud.
    land.pack.beds = {{1054, 302}, {1132, 302}, {1186, 246}, {1264, 246}, {1318, 286}, {1378, 342}};
    land.pack.out = {{1220, 370}, {1125, 356}, {1056, 369}, {955, 401}, {879, 449}, {753, 569}, {674, 633}, {576, 690},
                     {498, 752}, {484, 800}, {495, 841}, {529, 876}, {585, 883}, {725, 839}, {830, 790}};
    land.pack.boards = 9;
    // Short hunting grounds on this heath, round the mud, across the sands and along the road.
    land.pack.rounds[2] = {{674, 633}, {753, 569}, {879, 449}, {955, 401}, {879, 449}, {753, 569}};
    land.pack.rounds[1] = {{1150, 808}, {1360, 825}, {1500, 924}, {1320, 980}, {1080, 890}};
    land.pack.rounds[0] = {{720, 812}, {598, 732}, {680, 658}, {812, 699}, {925, 795}};
    // At first light they come back over the lip of the step.
    land.pack.home = {{830, 790}, {676, 710}, {547, 639}, {483, 591}, {434, 588}, {418, 565}, {420, 538}, {466, 459},
                      {478, 451}, {507, 454}, {560, 494}, {726, 532}, {775, 528}, {894, 432}, {1054, 371}, {1125, 356}, {1220, 370}};
    add_sands(land);
    add_trees(land);
    dig_ditch(land);  // An old crown may still lean over the footpath to the boards.
    land.mark_shelter();
    let_it_come_slowly(land);
    return land;
}

}  // namespace

// The old ditch beside the camp, and the boards over it
void dig_ditch(Land& land) {
    static const Line kWay{{508, 726}, {498, 752}, {484, 800}, {495, 841}, {529, 876}, {585, 883}};
    for (size_t i = 0; i < land.cells(); i++) {
        const Point here = land.middle(static_cast<int>(i));
        if (here.x < 400 || here.x > 740 || here.y < 700 || here.y > 925 || land.solid[i]) continue;
        const Ditch ditch = ditch_at(here.x, here.y);
        const bool is_board = kCrossing.carry(here.x, here.y);
        if (ditch.inside < -3 && !is_board) {
            if (land.ground[i] != Ground::kGrass) continue;
            const Beside way = beside(here.x, here.y, kWay);
            const double half = 11 + 12 * noise(here.x / 16, here.y / 17, 8);
            if (way.far >= half * (1 - smooth(0.54, 0.96, way.along))) continue;
            land.ground[i] = Ground::kPath;
            land.grass[i] = land.full[i] = land.reed[i] = 0;
            continue;
        }
        land.grass[i] = land.full[i] = land.reed[i] = 0;
        if (is_board) {
            land.ground[i] = Ground::kBoards, land.depth[i] = 0;
            continue;
        }
        land.ground[i] = Ground::kBed;
        const float deep = static_cast<float>(clamp(ditch.inside / 26, 0, 1));
        land.depth[i] = std::max(land.depth[i], deep);
    }
}

Water water_at(double x, double y) {
    const double wobble = (noise(x / 38, y / 38, 5) - 0.5) * 14;
    const Beside up = beside(x, y, kUpperBrook), low = beside(x, y, kLowerBrook);
    const double upper = lerp(9, 25, smooth(0, 0.3, up.along)) + wobble * 0.4 - up.far, lower = 25 + wobble * 0.4 - low.far;  // it starts small at the spring
    const double lake = std::min(kLake.inside(x, y) + wobble, wobble * 0.3 - kIsle.inside(x, y));
    const double when = std::min({
        0.02 + 0.26 * up.along + std::max(0.0, -upper) / 900,
        0.28 + 0.22 * length(x - 1010, y - 615) / 420 + std::max(0.0, -lake) / 900,
        0.5 + 0.2 * low.along + std::max(0.0, -lower) / 900,
    });
    return {std::max({upper, lower, lake}), when};
}

double inside_now(double x, double y, int shores_lost) {
    const double full = water_at(x, y).inside;
    if (shores_lost <= 0 || full < -kShore) return full;
    const double wobble = (noise(x / 38, y / 38, 5) - 0.5) * 14;
    const Beside up = beside(x, y, kUpperBrook), low = beside(x, y, kLowerBrook), thread = beside(x, y, kThread);
    const double upper = lerp(9, 25, smooth(0, 0.3, up.along)) + wobble * 0.4 - up.far, lower = 25 + wobble * 0.4 - low.far;
    const double wide = lerp(11, 24, std::max(1 - smooth(0, 0.14, thread.along), smooth(0.86, 1, thread.along)));
    return std::min(full, std::max({upper, lower, wide + wobble * 0.5 - thread.far, full - kShore * shores_lost}));
}

double sand_at(double x, double y) { return kSands.inside(x, y) + 62 * (noise(x / 74, y / 74, 11) - 0.5) + 16 * (noise(x / 15, y / 15, 12) - 0.5); }

double dune_at(double x, double y) {
    constexpr double kLong = 86, kCrest = 0.70;
    const double way = (x + 34 * noise(x / 120, y / 60, 13) + 12 * noise(x / 40, y / 30, 14)) / kLong, part = way - std::floor(way);
    const double wave = part < kCrest ? smooth(0, kCrest, part) : 1 - smooth(kCrest, 1, part);
    return wave * (2.2 + 4.0 * noise(x / 95, y / 70, 15)) * smooth(-14, 34, sand_at(x, y));
}

double Land::height_at(double x, double y) const {
    const double lift = boards.lift(x, y), below = ground_at(x, y);
    return lift > 0 ? std::max(below, lift) : below;
}

double Land::ground_at(double x, double y) const {
    if (high.empty()) return 0;
    const double across = clamp(x / kCell, 0, columns - 0.001), down = clamp(y / kCell, 0, rows - 0.001);
    const int column = static_cast<int>(across), row = static_cast<int>(down);
    const float* const at = &high[static_cast<size_t>(row * (columns + 1) + column)];
    const double north = lerp(static_cast<double>(at[0]), static_cast<double>(at[1]), across - column);
    const double south = lerp(static_cast<double>(at[columns + 1]), static_cast<double>(at[columns + 2]), across - column);
    return lerp(north, south, down - row);
}

Land make_heath() {
    static const Land kept = build_heath();  // so that starting again is quick
    return kept;
}

// The feet of many years have worn a way from the yard round each end of the house to its door. It tells from afar where one gets in.
static bool is_way_to_door(double x, double y) {
    constexpr double kNarrow = 16;
    for (const int side : {0, 1}) {
        const Point door = Indoors::door(side), corner{door.x + (side ? 8 : -8), kHouse.y + kHouse.deep / 2 + 14};
        if (std::min(beside(x, y, door, corner).far, beside(x, y, corner, {kHouse.x, corner.y + 10}).far) < kNarrow) return true;
    }
    return false;
}

Land make_home(bool yard) {
    Land land = yard ? empty_land(true, kYardWidth, 552) : empty_land(true, 760, 440);
    // Where they go to pick the beans, and the short grass either side of the worn strip.
    const Line beans{{468, 284}, {471, 225}, {465, 152}, {468, 100}, {425, 93}, {374, 94}};
    const Line path{{330, 262}, {420, 280}, {560, 296}, {760, 300}, {960, 310}};
    size_t i = 0;
    for (int row = 0; row < land.rows; row++) {
        for (int column = 0; column < land.columns; column++, i++) {
            const double x = (column + 0.5) * kCell, y = (row + 0.5) * kCell;
            const double edge = yard ? beside(x, y, beans).far - (8 + 3 * (noise(x / 20, y / 20, 84) - 0.5)) : 14;
            const bool on_path = edge < 0 || beside(x, y, path).far < 17 || length((x - 330) / 118, (y - 236) / 44) < 1 ||
                                 length(x - kHouse.hearth.x, y - kHouse.hearth.y) < 25 || is_way_to_door(x, y) || Gate::sweeps(x, y) ||
                                 length((x - kWoodPile.x - 4) / 1.9, y - kWoodPile.y + 2) < 24;
            land.ground[i] = on_path ? Ground::kPath : Ground::kGrass;
            if (!on_path) land.full[i] = static_cast<float>(smooth(0, 14, edge) * clamp(0.25 + 0.6 * noise(x / 60, y / 60, 21), 0.15, 0.8));
            if (x < 14 || y < 34 || y > 426 || x >= 760 || (x > 750 && std::fabs(y - 300) > 40)) land.solid[i] = 1;
            land.when[i] = land.green[i] = 9;
        }
    }
    land.grass = land.full;
    add_house(land, kHouse.x, kHouse.y, kHouse.wide, kHouse.deep, 4);
    Indoors::build(land);
    // What one sees of it inside, a part for each line in which somebody can stand before it or behind it
    for (const double foot : {Indoors::kFace, -56.0, -40.0, Indoors::kDoorBack, Indoors::kDoorFront}) land.things.push_back({Thing::kInside, kHouse.x, Indoors::kFront + foot, 0, kHouse.wide, kHouse.deep, foot});
    constexpr Stone kTrees[] = {{120, 130, 1}, {610, 130, 1.1}, {560, 390, 1}, {90, 330, 0.9}, {215, 395, 0.8}, {690, 210, 0.9}, {420, 110, 0.8}};
    for (const Stone& tree : kTrees) {
        land.things.push_back({Thing::kTree, tree.x, tree.y, tree.r, 0, 0, std::floor(1 + 3.99 * hash(tree.x, tree.y))});
        block(land, tree.x, tree.y, 10);
    }
    land.things.push_back({Thing::kFire, kHouse.hearth.x, kHouse.hearth.y, 0, 0, 0, 0});
    land.things.push_back({Thing::kBench, kHouse.bench.x, kHouse.bench.y, 0, 0, 0, 0});
    block(land, kHouse.hearth.x, kHouse.hearth.y - 2, 8);
    block(land, kHouse.bench.x, kHouse.bench.y - 4, 10);
    Gate::build(land);
    build_wood_pile(land);
    land.mark_shelter();
    return land;
}

}  // namespace reclaim
