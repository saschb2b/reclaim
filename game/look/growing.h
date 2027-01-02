// Plants that last a few seconds. A new leaf on the water leaves the shape of the others alone.
#pragma once

#include <cstddef>
#include <vector>

#include "game/rules/state.h"
#include "view/loose_bodies.h"

namespace reclaim {

class Growing {
public:
    using Floor = double (*)(const void*, double, double);
    // In the order of the rules, even when the first plant has gone. True if the block needs replacing.
    bool follow(const std::vector<Growth>& plants, Floor floor, const void* self);
    double amount(size_t i) const { return shapes_[i].there; }
    void lay(beyond::LooseBodies::Block& to) const;
    size_t built() const { return built_; }

private:
    struct Shape {
        Growth plant;
        double z, there = 0, wanted = 0;
        std::vector<beyond::Corner> corners;
    };
    std::vector<Shape> shapes_;
    size_t first_ = 0, built_ = 0;
};

}  // namespace reclaim
