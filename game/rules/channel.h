// The old waterway. Points run downstream. The stone floor is under whatever has fallen in.
#pragma once

#include "game/rules/numbers.h"

namespace reclaim {

struct Channel {
    struct Section {
        double x, y, wide, deep, floor;  // clear width, depth left today, height of the old floor
    };
    std::vector<Section> line;

    static constexpr double kCover = 18;
    struct Reach {
        Point centre, down;
        double far = 1e9, width = 0, depth = 0, along = 0, floor = 0;
        double across(double x, double y) const { return (y - centre.y) * down.x - (x - centre.x) * down.y; }  // below 0 on the left bank
        bool inside() const { return along > 0 && along < 1 && far < width / 2; }
        bool low() const { return inside() && depth >= kCover; }
    };
    Reach at(double x, double y, bool downstream = false) const;
};

}  // namespace reclaim
