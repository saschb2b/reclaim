#include "game/look/growing.h"

#include <algorithm>
#include <cmath>

#include "game/look/small_things.h"
#include "game/rules/numbers.h"

namespace reclaim {

RaftEnd RaftEnd::of(const Growth& raft) { return {smooth(kWilts, kSinks, raft.t), smooth(kSinks, 0.1, raft.t)}; }

bool Growing::follow(const std::vector<Growth>& plants, Floor floor, const void* self) {
    constexpr double kComes = 0.45, kGoes = 0.9, kSteps = 24, kEndSteps = 12;
    built_ = 0;
    int work = 0;
    bool changed = plants.size() != shapes_.size();
    for (size_t i = 0; i < plants.size(); i++) {
        const Growth& one = plants[i];
        const double z = one.kind == Growth::kRaft ? 0 : floor(self, one.x, one.y);
        // A plant can go in the middle of the row. Its place alone does not tell two flowers apart.
        const auto same = [&](const Shape& shape) {
            const Growth& old = shape.plant;
            return old.kind == one.kind && old.x == one.x && old.y == one.y && old.r == one.r && old.look == one.look && shape.z == z;
        };
        if (i == shapes_.size() || !same(shapes_[i])) {
            changed = true;
            const auto next = std::find_if(shapes_.begin() + static_cast<ptrdiff_t>(i), shapes_.end(), same);
            if (next == shapes_.end()) {
                shapes_.push_back({one, z, {}, {}, {}});
                if (i + 1 < shapes_.size()) std::swap(shapes_[i], shapes_.back());
            } else std::swap(shapes_[i], *next);
        }
        Shape& shape = shapes_[i];
        const bool is_raft = one.kind == Growth::kRaft;
        const RaftEnd end = is_raft ? RaftEnd::of(one) : RaftEnd{};
        const double much = smooth(0, kComes, one.lasts - one.t) * (is_raft ? 1 - 0.2 * end.sunk : smooth(0, kGoes, one.t));
        shape.wanted = {std::round(much * kSteps) / kSteps, {std::round(end.wilts * kEndSteps) / kEndSteps, std::round(end.sunk * kEndSteps) / kEndSteps}};
        if (!(shape.wanted == shape.there) && shape.wanted.much > 0) work += one.kind == Growth::kThorn ? 2 : 1;
    }
    shapes_.resize(plants.size());

    // A whole bank can come back at once. A thorn costs about twice as much as a raft (COST.md).
    // Start next time with the first that did not fit. It gets its current size, with no queue of past shapes.
    // Up to nine change together on a roll. Leave more room for copying when a whole bank grows.
    int left = work > 9 || first_ ? 5 : 9;
    const size_t first = first_;
    first_ = 0;
    for (size_t step = 0; step < plants.size(); step++) {
        const size_t i = (first + step) % plants.size();
        Shape& shape = shapes_[i];
        const Growth& one = plants[i];
        const double there = shape.wanted.much;
        if (shape.wanted == shape.there) continue;
        const int cost = there == 0 ? 0 : one.kind == Growth::kThorn ? 2 : 1;
        if (cost > left) {
            first_ = i;
            break;
        }
        left -= cost;
        changed = true;
        shape.there = shape.wanted;
        shape.corners.clear();
        if (there <= 0) continue;
        built_++;
        switch (one.kind) {
        case Growth::kHedge: add_hedge(one, there, shape.z, shape.corners); break;
        case Growth::kThorn: add_thorns(one, there, shape.z, shape.corners); break;
        case Growth::kLily: add_lily(one, there, shape.z, shape.corners); break;
        case Growth::kRaft: add_raft(one, there, shape.there.end.wilts, shape.there.end.sunk, shape.corners); break;
        }
    }
    return changed;
}

void Growing::lay(beyond::LooseBodies::Block& to) const {
    for (const Shape& shape : shapes_) {
        if (shape.corners.empty()) continue;
        const Growth& one = shape.plant;
        const size_t from = to.corners.size();
        to.corners.insert(to.corners.end(), shape.corners.begin(), shape.corners.end());
        beyond::LooseBodies::Body body;
        body.x = one.x, body.y = one.y, body.row = one.y + 4;
        body.grows = one.kind == Growth::kHedge, body.lies = body.is_land = one.kind == Growth::kRaft;
        to.add(body, from);
    }
}

}  // namespace reclaim
