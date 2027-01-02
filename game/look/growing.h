// Plants that last a few seconds. A new leaf on the water leaves the shape of the others alone.
#pragma once

#include <cstddef>
#include <vector>

#include "game/rules/state.h"
#include "view/loose_bodies.h"

namespace reclaim {

// How the last seconds of a raft look, so that whoever stands on it knows in time. First its leaves wilt and hang into the water, then it goes under. The rules carry her until
// the end of it.
struct RaftEnd {
    static constexpr double kWilts = 3.4, kSinks = 0.9;  // so many seconds before its end
    double wilts = 0, sunk = 0;                          // each from 0 to 1
    static RaftEnd of(const Growth& raft);
};

class Growing {
public:
    using Floor = double (*)(const void*, double, double);
    // In the order of the rules, even when the first plant has gone. True if the block needs replacing.
    bool follow(const std::vector<Growth>& plants, Floor floor, const void* self);
    double amount(size_t i) const { return shapes_[i].there.much; }
    void lay(beyond::LooseBodies::Block& to) const;
    size_t built() const { return built_; }

private:
    struct Size {
        double much = 0;
        RaftEnd end;
        bool operator==(const Size& other) const { return much == other.much && end.wilts == other.end.wilts && end.sunk == other.end.sunk; }
    };
    struct Shape {
        Growth plant;
        double z;
        Size there, wanted;
        std::vector<beyond::Corner> corners;
    };
    std::vector<Shape> shapes_;
    size_t first_ = 0, built_ = 0;
};

}  // namespace reclaim
