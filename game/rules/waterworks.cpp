#include "game/rules/waterworks.h"

#include <utility>

namespace reclaim {

std::vector<Channel::Section> channel_of_the_heath() {
    constexpr double kBroad = 48, kFloor = -24;
    constexpr double kLine[][3] = {{498, 574, 0}, {526, 583, 4}, {556, 594, 17}, {582, 606, 24}, {604, 622, 24}, {617.7, 637.2, 24}, {618.3, 638, 0}, {637.7, 666, 0}, {638.3, 666.8, 24},
                                   {650, 684, 24}, {670, 704, 22}, {698, 722, 13}, {730, 736, 5}, {764, 744, 13}, {800, 750, 9}, {850, 756, 0}};
    std::vector<Channel::Section> line;
    for (const auto& one : kLine) line.push_back({one[0], one[1], kBroad, one[2], kFloor});
    return line;
}

void lay_channel(Land& land, std::vector<Channel::Section> line) {
    constexpr double kSoftens = 7, kTooSteep = 0.62;  // pixels up for each pixel ahead
    land.channel.line = std::move(line);
    const size_t wide = static_cast<size_t>(land.columns + 1);
    if (land.high.empty()) land.high.assign(wide * static_cast<size_t>(land.rows + 1), 0);
    std::vector<float> sunk(land.high.size(), 0);
    for (size_t i = 0; i < sunk.size(); i++) {
        const Channel::Reach here = land.channel.at(static_cast<double>(i % wide) * kCell, static_cast<double>(i / wide) * kCell);
        if (here.along <= 0 || here.along >= 1) continue;
        sunk[i] = static_cast<float>(here.depth * (1 - smooth(here.width / 2 - 1, here.width / 2 + kSoftens, here.far)));
        land.high[i] -= sunk[i];
    }
    for (size_t i = 0; i < land.cells(); i++) {
        const float* const at = &sunk[i / static_cast<size_t>(land.columns) * wide + i % static_cast<size_t>(land.columns)];
        const double across = static_cast<double>(at[1] + at[wide + 1] - at[0] - at[wide]) / (2 * kCell), down = static_cast<double>(at[wide] + at[wide + 1] - at[0] - at[1]) / (2 * kCell);
        if (length(across, down) < kTooSteep) continue;
        if (!land.solid[i]) land.solid[i] = kSheer;
        land.grass[i] = land.full[i] = land.reed[i] = 0, land.ground[i] = Ground::kRock;
    }
}

}  // namespace reclaim
