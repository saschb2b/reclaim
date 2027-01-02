// Her house from inside: where its walls, its doors and its things stand, who is in it, and which of its doors is open. It is the same house in the same place, so it is as large
// inside as outside, and whoever goes in walks in. Nothing is solid that one does not see, and that is as large as it looks.
#pragma once

#include "game/rules/land.h"

namespace reclaim {

struct Indoors {
    // Something that stands in there, in pixels from the middle of the house and from the line of its front, so all of `back` and `front` are below 0
    struct Box {
        enum Kind : uint8_t { kWall, kHearth, kTable, kStool, kBed, kWater, kPeat, kChair, kChest } kind;
        double left, back, right, front;
        bool has(double x, double y) const { return x > left && x < right && y > back && y < front; }
    };
    static constexpr double kThick = 8;               // the walls at the front and at both ends,
    static constexpr double kFace = -64;              // and up to here goes the back one, with the hearth and both beds in it
    static constexpr double kDoorBack = -32, kDoorFront = -8, kDoor = (kDoorBack + kDoorFront) / 2;
    static constexpr double kHalf = kHouse.wide / 2, kFront = kHouse.y + kHouse.deep / 2;
    static constexpr Box kBoxes[] = {
        {Box::kWall, -kHalf, -kHouse.deep, kHalf, -80},          // behind the window
        {Box::kWall, -40, -80, kHalf, kFace},                    // with the beds
        {Box::kWall, -kHalf, -80, -80, kDoorBack}, {Box::kWall, kHalf - kThick, kFace, kHalf, kDoorBack},
        {Box::kWall, -kHalf, -kThick, kHalf, 0},
        {Box::kHearth, -32, kFace, 0, -56}, {Box::kPeat, -40, kFace, -32, -56},
        {Box::kTable, -72, -72, -48, -56}, {Box::kStool, -80, -72, -72, -64}, {Box::kStool, -48, -72, -40, -64},
        {Box::kWater, -80, -48, -72, -40},
        {Box::kChair, 0, -56, 16, -40}, {Box::kStool, -40, -48, -32, -40},  // at the fire, hers and the one of the child
        {Box::kChest, -24, -16, 24, -kThick},                              // and what both of them sit on, below the front wall
    };
    static constexpr double kBeds[][2] = {{8, 40}, {46, 78}};  // hers beside the fire, and the one of the child

    static constexpr Point at(double x, double y) { return {kHouse.x + x, kFront + y}; }  // of the land
    // Where both are at supper, and the way they look: at the table, at the bed of the child, in it, and at the hearth with the log
    struct Seat {
        Point at;
        double dir;
    };
    static constexpr Seat kGranSits{{kHouse.x - 73, kFront - 68}, 0}, kTaperKneels{{kHouse.x - 47, kFront - 68}, kPi}, kGranAtBed{{kHouse.x + 65.5, kFront - 59.2}, -117 * kPi / 180}, kTaperInBed{{kHouse.x + 46, kFront - 64}, kPi / 2},
        kGranAtHearth{{kHouse.x - 24, kFront - 58}, kPi};
    static constexpr Point door(int side) { return at((side ? 1 : -1) * (kHalf + 10), kDoor); }  // before it, west or east
    static bool is_wall(double x, double y);     // of the land, with both doors open
    // On the floor of the house or in one of its doors
    static bool has(double x, double y) { return std::fabs(x - kHouse.x) < kHalf - 1 && y > kFront - kHouse.deep && y < kFront - kThick; }
    static void build(Land& land);
    static void open(Land& land, int side, bool is_open);
    static bool is_open(const Land& land, int side);

    static constexpr double kGoes = 0.5;         // seconds until one is in
    double much = 0;                             // from 0 to 1
    double since = 0;                            // seconds by the fire
    void step(bool is_in, double dt);
};

}  // namespace reclaim
