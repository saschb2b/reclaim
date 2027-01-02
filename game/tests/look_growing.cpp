// Build the same plants from scratch and check every corner, even when the first one has gone.
#include <algorithm>
#include <chrono>
#include <cstdio>

#include "game/look/growing.h"
#include "game/look/small_things.h"
#include "system_checks.h"

using namespace reclaim;
using beyond::check;
using beyond::LooseBodies;

namespace {

double floor_at(const void*, double x, double) { return x * 0.1; }

bool same(const beyond::Corner& a, const beyond::Corner& b) {
    return a.x == b.x && a.y == b.y && a.z == b.z && a.u == b.u && a.v == b.v && a.colour == b.colour;
}

void one_at_a_time() {
    Growing shapes;
    std::vector<Growth> plants = {
        {Growth::kHedge, 30, 50, 12, 4, 7, 0, 0.2},
        {Growth::kRaft, 44, 66, 15, 5, 14, 0, 0.4},
        {Growth::kThorn, 33, 72, 13, 6, 8, 0, 0.1},
        {Growth::kLily, 15, 90, 9, 6, 16, 0, 0.5},
    };
    check(shapes.follow(plants, floor_at, nullptr) && shapes.built() == 4, "four plants");
    plants[1].t -= 0.1;
    check(!shapes.follow(plants, floor_at, nullptr) && !shapes.built(), "time passes without a change");
    plants[1].t = 0.45;
    check(shapes.follow(plants, floor_at, nullptr) && shapes.built() == 1, "only the raft sinks");
    plants.erase(plants.begin());
    check(shapes.follow(plants, floor_at, nullptr) && !shapes.built(), "the hedge goes and the others keep their shapes");
    LooseBodies::Block block;
    shapes.lay(block);
    Corners expected;
    add_raft(plants[0], 22 / 24., 1, 0.5, expected);
    add_thorns(plants[1], 1, 3.3, expected);
    add_lily(plants[2], 1, 1.5, expected);
    check(std::equal(expected.begin(), expected.end(), block.corners.begin(), block.corners.end(), same), "same corners in the same order");
    check(block.bodies.size() == 3 && block.bodies.front().lies && block.bodies.front().is_land && !block.bodies.back().is_land && block.bodies.back().y == 90, "each at its place");
    std::swap(plants[0], plants[2]);
    check(shapes.follow(plants, floor_at, nullptr) && !shapes.built(), "a new order keeps every plant");
    const auto higher = [](const void*, double x, double) { return x * 0.1 + 1; };
    check(shapes.follow(plants, higher, nullptr) && shapes.built() == 2, "the ground rises under two, the raft stays on the water");
    std::swap(plants[0], plants[2]);
    plants[1].r++;
    plants[2].look += 0.2;
    check(shapes.follow(plants, higher, nullptr) && shapes.built() == 2, "a different size and a different flower");
    check(shapes.follow({}, floor_at, nullptr) && !shapes.built(), "the shore is empty");
    check(!shapes.follow({}, floor_at, nullptr), "it stays empty");
}

// Whoever stands on a raft sees in time that it goes, and it carries her until then.
void a_raft_goes() {
    Growth raft{Growth::kRaft, 0, 0, 15, 5, 14, 0, 0.4};
    check(RaftEnd::of(raft).wilts == 0, "five seconds before its end it is whole");
    raft.t = 2.5;
    check(RaftEnd::of(raft).wilts > 0.25 && RaftEnd::of(raft).sunk == 0, "two and a half before that it is brown at its rim");
    raft.t = RaftEnd::kSinks;
    check(RaftEnd::of(raft).wilts == 1 && RaftEnd::of(raft).sunk == 0, "it sinks last of all");
    raft.t = 0.02;
    check(RaftEnd::of(raft).sunk > 0.95, "and then it is gone");
}

// More than ever appeared together on the walk. Report wall time, but test work, even on a busy machine.
void whole_bank() {
    Growing shapes;
    LooseBodies::Block block;
    std::vector<Growth> plants;
    for (int i = 0; i < 27; i++) plants.push_back({Growth::kRaft, 300. + i * 12., 200, 15, 5, 14, 0, i / 93.});
    for (int frame = 1; frame <= 6; frame++) {
        const auto begin = std::chrono::steady_clock::now();
        const bool changed = shapes.follow(plants, floor_at, nullptr);
        block.clear();
        shapes.lay(block);
        const auto ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - begin).count();
        std::printf("bank %d, built %zu, %.2f ms with the copy\n", frame, shapes.built(), ms);
        check(changed && shapes.built() <= 5 && block.bodies.size() == static_cast<size_t>(std::min(frame * 5, 27)), "each gets a turn");
    }
    check(!shapes.follow(plants, floor_at, nullptr), "the bank is ready");
    for (Growth& plant : plants) plant.t = 0.45;
    shapes.follow(plants, floor_at, nullptr);
    for (Growth& plant : plants) plant.t = 0.1;
    shapes.follow(plants, floor_at, nullptr);
    check(shapes.amount(5) < 0.85 && shapes.amount(10) == 1, "the next takes its size of today");
    plants.clear();
    check(shapes.follow(plants, floor_at, nullptr) && !shapes.built(), "none left to build");
}

}  // namespace

int main() {
    one_at_a_time();
    a_raft_goes();
    whole_bank();
    return beyond::result();
}
