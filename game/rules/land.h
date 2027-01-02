// A land is a grid of cells that says what is where: while it sleeps, which is dry, and when it is awake, with water. There are two of them:
// her house at home, and the heath.
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "game/rules/channel.h"
#include "game/rules/ditch.h"

namespace reclaim {

constexpr int kCell = 8;  // pixels, as large as a tile of the view

enum class Ground : uint8_t { kGrass, kPath, kBed, kRock, kWall, kBare, kSand, kStraw, kBoards, kSkins };  // kSkins: dry mud that has cracked and curled up

// What stands there, for the picture. It blocks the way by the cells below it.
struct Thing {
    // A tree is there by the middle of its trunk, and what the wind has blown together behind a rock by the place where that begins.
    enum Kind : uint8_t { kRock, kHouse, kMill, kFire, kThorn, kStone, kPod, kCrag, kBush, kTree, kBench, kSign, kCactus, kBones, kDrift, kLedge, kBank, kBoards, kInside, kGate, kWall, kWood };
    Kind kind = kRock;
    double x = 0, y = 0;        // its foot
    double r = 0;               // half as wide, or how large a tree is beside others
    double wide = 0, deep = 0;  // of a house. A ledge is as high as `deep`, and `wide` is how far it goes to the south for each pixel to the east.
                                // A piece of a bank begins at its foot and goes on by `r` to the east and `wide` to the south. Its `look` is the way down from it, as a part of a whole turn
                                // A low wall beside the gate begins or ends at its foot and is so long as `r`
    double look = 0;            // from 0 to 1, or which house it is, or what kind of tree: willow, oak, lime, fir or another one
};

// How a piece of an edge looks: turf hangs over the stone, one long slab stands out, or it has broken off and earth is there. It is the whole part of its `look`.
enum class LedgeForm : uint8_t { kTurf, kShelf, kBroken };

// What ends the way in a cell. `kSheer`: only the ground itself, and nothing stands there.
enum Block : uint8_t { kFree, kThere, kSheer };

// Where the road crosses the channel. In `kPassage` one can walk on the road and below it. A `kPier` holds the road up.
enum Bridge : uint8_t { kNoBridge, kPassage, kPier };

struct Land {
    bool is_home = false, comes_slowly = false;  // the second: its water takes days (coming.h)
    int shores_lost = 0;  // how far the lake has sunk: 0 is full, and each one lays `kShore` of its bed bare (Rules::sink_lake)
    int width = 0, height = 0, columns = 0, rows = 0;
    std::vector<uint8_t> solid, shelter;  // what ends the way there, a `Block`, and how far the wind drops behind it
    std::vector<Ground> ground;
    std::vector<float> grass, full;  // how high it is now, and once it has grown again
    std::vector<float> depth, when, fills, green;  // of the water that comes, when it gets there, how long it rises then, and when something grows there. All of it in days (coming.h)
    std::vector<float> reed;
    std::vector<float> high;         // of the ground at each corner of a cell, `columns` + 1 in a row. Empty: all of it is level
    std::vector<Thing> things;
    // What a river has left in its dry bed: round stones that nobody stumbles over, and for each cell how far its mud has dried into pieces, from 0 to 1. Empty: there is none
    struct Cobble { double x, y, r, own; };
    std::vector<Cobble> cobbles;
    std::vector<float> mud;
    Channel channel;
    std::vector<uint8_t> bridge;     // a `Bridge` for each cell. Empty: there is none
    double deck = 0;                 // how high its road lies
    Boards boards;
    struct PackWay {
        Line beds, out, home, rounds[3];
        int boards = 0;  // where the outward way passes the fire
    } pack;

    void mark_shelter();
    size_t cells() const { return solid.size(); }
    int at(double x, double y) const {  // -1: outside
        const double column = std::floor(x / kCell), row = std::floor(y / kCell);
        return column < 0 || row < 0 || column >= columns || row >= rows ? -1 : static_cast<int>(row) * columns + static_cast<int>(column);
    }
    // Nobody walks there, but only because the ground is too steep. It is no wall: what it hides, its height tells.
    bool steep_at(double x, double y) const {
        const int cell = at(x, y);
        return cell >= 0 && solid[static_cast<size_t>(cell)] == kSheer;
    }
    double height_at(double x, double y) const;  // of what one stands on there, in pixels. Whoever wants to know asks here, the picture too
    double ground_at(double x, double y) const;  // and of the ground itself, which is lower below the boards
    Bridge bridge_at(double x, double y) const {
        const int cell = bridge.empty() ? -1 : at(x, y);
        return cell < 0 ? kNoBridge : static_cast<Bridge>(bridge[static_cast<size_t>(cell)]);
    }
    // Whoever comes along the floor of the channel stays low below the bridge. Everywhere else the place alone decides.
    bool is_low(bool was, double x, double y) const { return bridge_at(x, y) == kPassage ? was : channel.at(x, y).low(); }
    // For whoever stands there: on the floor of the channel or on the road
    double height_at(double x, double y, bool low) const { return bridge_at(x, y) != kPassage ? height_at(x, y) : low ? channel.at(x, y).floor : deck; }
    Point middle(int cell) const { return {(cell % columns + 0.5) * kCell, (cell / columns + 0.5) * kCell}; }
    // All cells whose middle is so close to a place: act(cell, x, y)
    template <typename Act>
    void each(double x, double y, double r, Act&& act) const {
        const int left = std::max(0, static_cast<int>(std::floor((x - r) / kCell))), right = std::min(columns - 1, static_cast<int>(std::floor((x + r) / kCell)));
        const int top = std::max(0, static_cast<int>(std::floor((y - r) / kCell))), bottom = std::min(rows - 1, static_cast<int>(std::floor((y + r) / kCell)));
        for (int row = top; row <= bottom; row++) {
            for (int column = left; column <= right; column++) {
                const double at_x = (column + 0.5) * kCell, at_y = (row + 0.5) * kCell;
                if (length(at_x - x, at_y - y) <= r) act(row * columns + column, at_x, at_y);
            }
        }
    }
};

inline bool keeps_its_leaves(const Thing& tree) { return static_cast<int>(tree.look) == 3; }  // A fir.
bool heather_at(const Land& land, double x, double y, bool autumn = false);

struct Oval {
    double x, y, wide, deep;
    double inside(double at_x, double at_y) const { return (1 - length((at_x - x) / wide, (at_y - y) / deep)) * std::min(wide, deep); }
};

// The places of the heath that the tale knows
constexpr Point kSpring{1230, 326};              // the stone that she put there
constexpr Oval kLake{1000, 770, 290, 165}, kIsle{1050, 765, 72, 48};
constexpr Oval kSands{1585, 900, 300, 235};      // where the wind has laid what it took from everywhere else
constexpr Point kFords[] = {{1140, 468}, {655, 862}};
constexpr Point kFire{300, 822};                 // where the people of the heath sit
constexpr Point kBookSeat{255, 748};             // the middle of the short log at the house
// From the fire, two logs and three stumps around it and one short log at the house.
constexpr struct { Point from, to; } kLogs[] = {{{40.3, -13.5}, {32.6, 26.5}}, {{-40, -34}, {-41.2, 10}},
    {{kBookSeat.x - 9 - kFire.x, kBookSeat.y - kFire.y}, {kBookSeat.x + 9 - kFire.x, kBookSeat.y - kFire.y}}};
constexpr Point kStumps[] = {{25, -30}, {0, -43}, {-26, -46}};
constexpr Point kPod{1052, 764}, kShelter{668, 600}, kSign{1862, 508};
constexpr Point kBed{905, 742};                  // of the old one
extern const Line kUpperBrook, kLowerBrook;
extern const Line kThread;                       // on the bed of the lake: where the old brook ran, from its mouth to the deepest place and on to the way out

// How far inside the water a place will be (below 0: on land), and when the water or the green gets there
struct Water {
    double inside, when;
};
Water water_at(double x, double y);
// The same once the lake has sunk. Its brooks run as before and have cut their way through the bare bed, in and out. The ditch lies too high and gets nothing.
constexpr double kShore = 24;
constexpr int kMostShores = 6;  // After three only the brook is left.
double inside_now(double x, double y, int shores_lost);
// How far inside the sands a place is, and how high they lie there: in long waves that rise slowly on the side from which the wind comes most days, and fall off
// steeply behind their crests.
double sand_at(double x, double y);
double dune_at(double x, double y);

// And those of home
struct House {
    double x = 336, y = 172, wide = 176, deep = 88;  // on whole cells
    Point step{396, 206}, hearth{448, 232}, bench{250, 250};
};
constexpr House kHouse{};
constexpr Point kLeaves[] = {{300, 268}, {352, 280}, {410, 272}};

void dig_ditch(Land& land);
constexpr int kYardWidth = 960;  // the ground beyond the gate in the first two games
Land make_home(bool yard = false);
Land make_heath();

}  // namespace reclaim
