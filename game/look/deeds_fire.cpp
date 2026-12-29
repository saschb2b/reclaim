// Fire as one sees it. The rules burn cell by cell. Here each of them is one tongue on a place of its own, higher where the grass was high, and those with the wind
// behind them lean on. What it leaves is ash (LandModel::follow), and smoke that goes the way the fire goes.
#include <algorithm>
#include <cmath>

#include "game/look/deeds.h"

namespace reclaim {

using namespace beyond;

namespace {
constexpr Colour kFlame{1.0f, 0.55f, 0.14f}, kFlames{1.20f, 0.52f, 0.12f}, kFed{1.05f, 0.62f, 0.22f}, kSmoke{0.40f, 0.37f, 0.40f}, kWarm{1.0f, 0.50f, 0.16f};
constexpr int kFires = 200, kMostLamps = 4;
}

void Deeds::show_fire(const Rules& state, Fx& fx) {
    struct Hearth {  // of many tongues close together
        double x = 0, y = 0, much = 0;
    };
    std::vector<Hearth> hearths;
    const double c = std::cos(state.wind.a), s = std::sin(state.wind.a);
    for (const int cell : state.burning) {
        const size_t i = static_cast<size_t>(cell);
        const Point middle = state.land.middle(cell);
        const double own = hash(middle.x, middle.y, 351), other = hash(middle.x, middle.y, 352), left = static_cast<double>(state.fire[i]);
        if (left <= 0) continue;
        const double wind = state.gust(middle.x, middle.y), high = clamp(static_cast<double>(state.land.full[i]), 0.25, 1);
        const double much = smooth(0, 0.35, left) * (0.75 + 0.25 * std::sin(state.time * 9 + own * 40));
        const double x = middle.x + (own - 0.5) * 7 + c * wind * 3, y = middle.y + (other - 0.5) * 6 + s * wind * 2;
        const Particle foot = fx.at(x, y, 0, 1);
        const double size = (3.2 + 4.4 * high) * (0.8 + 0.4 * own);
        fx.flames(foot, static_cast<float>(size), state.tag[i] & 1 ? kFed : kFlame, static_cast<float>(much), cell);
        Particle top = foot;
        top.z += static_cast<float>(size * 1.4);
        if (fx.every(23, cell)) fx.ember(top, kFlames, 0.6f);
        if (fx.every(31, cell * 3)) fx.smoke(top, 3.6f, kSmoke, 0.24f);
        const auto near = std::find_if(hearths.begin(), hearths.end(), [&](const Hearth& one) { return length(one.x / one.much - x, one.y / one.much - y) < 38; });
        if (near == hearths.end()) hearths.push_back({x * much, y * much, std::max(much, 0.01)});
        else near->x += x * much, near->y += y * much, near->much += much;
    }
    // Only a few lamps light a picture, so the largest of them do.
    std::sort(hearths.begin(), hearths.end(), [](const Hearth& a, const Hearth& b) { return a.much > b.much; });
    for (size_t i = 0; i < hearths.size() && i < static_cast<size_t>(kMostLamps); i++) {
        const Hearth& one = hearths[i];
        const Particle at = fx.at(one.x / one.much, one.y / one.much, 9);
        const float much = static_cast<float>(std::min(0.45 + one.much * 0.09, 1.0));
        fx.lamp(kFires + static_cast<int>(i), at, 70 + 50 * much, kWarm * much, 2 + much);
    }
}

}  // namespace reclaim
