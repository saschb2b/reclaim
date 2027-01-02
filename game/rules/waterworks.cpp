#include "game/rules/waterworks.h"

#include <utility>

namespace reclaim {

std::vector<Channel::Section> channel_of_the_heath() {
    constexpr double kBroad = 48, kFloor = -24;
    constexpr double kLine[][3] = {{498, 574, 0}, {526, 583, 4}, {556, 594, 17}, {582, 606, 24}, {604, 622, 24}, {613.7, 632.9, 24}, {614.3, 633.7, 0}, {641.7, 671.9, 0}, {642.3, 672.7, 24},
                                   {650, 684, 24}, {670, 704, 23}, {694, 720, 18.5}, {722, 732.7, 2.5}, {744, 740, 2.5}, {768, 745, 13}, {800, 750, 9}, {850, 756, 0}};
    std::vector<Channel::Section> line;
    for (const auto& one : kLine) line.push_back({one[0], one[1], kBroad, one[2], kFloor});
    return line;
}

const Line& way_into_channel() {
    static const Line way{{588, 684}, {628, 722}, {682, 754}, {722, 756}, {734, 738}};
    return way;
}

bool is_mud_below(const Land& land, double x, double y) { return land.channel.at(x, y).across(x, y) > -7; }

namespace {

// The mud has dried in the sun. In the shade of the left wall it has stayed whole, and there a step is quiet.
void cover_floor(Land& land) {
    constexpr double kOpens = 3;
    for (size_t i = 0; i < land.cells(); i++) {
        const Point p = land.middle(static_cast<int>(i));
        const Channel::Reach bed = land.channel.at(p.x, p.y);
        if (!bed.inside() || bed.depth < kOpens || land.solid[i] == kSheer) continue;
        land.grass[i] = land.full[i] = land.reed[i] = 0;
        land.ground[i] = bed.depth >= Channel::kCover && is_mud_below(land, p.x, p.y) ? Ground::kSkins : Ground::kBare;
    }
}

// A bridge is the stretch without depth between two deep ones.
void add_bridge(Land& land) {
    constexpr double kOpen = 21, kBeside = 40, kEnds = 13;  // pixels from its middle line, and beyond each of its ends
    const auto& line = land.channel.line;
    for (size_t k = 2; k + 1 < line.size(); k++) {
        const Channel::Section &from = line[k - 1], &to = line[k];
        if (from.deep > 0 || to.deep > 0 || line[k - 2].deep < Channel::kCover || line[k + 1].deep < Channel::kCover) continue;
        if (land.bridge.empty()) land.bridge.assign(land.cells(), kNoBridge);
        land.deck = land.height_at((from.x + to.x) / 2, (from.y + to.y) / 2);
        const double span = length(to.x - from.x, to.y - from.y), c = (to.x - from.x) / span, s = (to.y - from.y) / span;
        for (size_t i = 0; i < land.cells(); i++) {
            const Point p = land.middle(static_cast<int>(i));
            const double along = (p.x - from.x) * c + (p.y - from.y) * s, across = std::fabs((p.y - from.y) * c - (p.x - from.x) * s);
            const bool is_end = along < 0 || along > span;
            if (along < -kEnds || along > span + kEnds || across > kBeside || (is_end && land.solid[i] != kSheer)) continue;
            land.bridge[i] = across < kOpen ? kPassage : kPier;
        }
    }
}

}  // namespace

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
    cover_floor(land);
    add_bridge(land);
}

}  // namespace reclaim
