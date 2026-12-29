#include "game/rules/coming.h"

#include <algorithm>
#include <cmath>

#include "game/rules/state.h"

namespace reclaim {

namespace {

constexpr double kRuns = 27;                   // pixels of the front in a second, however long a day is
constexpr double kRainFirst = 8;               // seconds before the spring runs over
constexpr double kBrim = 0.55;                 // days until the lake is full
constexpr double kNextDay = 0.85;              // when it runs over: in the morning after
constexpr double kSeeps = 2.1;                 // seconds for each pixel beyond its banks, or the lake would have its water from the brook, through dry land
constexpr double kFirstShoots = 0.36;          // They come in the first night, and nobody sees the first of them before it gets light.

// The front stands still where it has to fill a hollow first. `at` is a part of the way.
struct Stop {
    double at, seconds;
};
template <size_t N>
double front(double along, double wide, const Stop (&stops)[N]) {
    double seconds = along * wide / kRuns;
    for (const Stop& stop : stops) seconds += stop.seconds * smooth(stop.at - 0.004, stop.at + 0.02, along);
    return seconds;
}
constexpr Stop kUpperStops[] = {{0.30, 3}, {0.68, 4}}, kLowerStops[] = {{0.36, 4}, {0.74, 4}};
constexpr double kUpperLong = 353, kLowerLong = 555, kMargins = 5;  // seconds from the point of the tongue to where it reaches both banks

}  // namespace

Coming coming_at(double x, double y) {
    static const Line kThread{{1010, 610}, {1004, 648}, {968, 684}, {918, 716}, {880, 770}};  // on the bed, from its mouth to where the lake is deepest
    const double wobble = (noise(x / 38, y / 38, 5) - 0.5) * 14;
    const Beside up = beside(x, y, kUpperBrook), low = beside(x, y, kLowerBrook), thread = beside(x, y, kThread);
    const double half = lerp(9, 25, smooth(0, 0.3, up.along)), upper = half + wobble * 0.4 - up.far, lower = 25 + wobble * 0.4 - low.far;
    const double lake = std::min(kLake.inside(x, y) + wobble, wobble * 0.3 - kIsle.inside(x, y));
    // First there is only a thread, which looks for its way between the banks and gets wider behind its point.
    const double strays = (noise(x / 26, y / 26, 6) - 0.5) * 1.1 + (noise(x / 9, y / 9, 7) - 0.5) * 0.35;
    const auto late = [&](double inside, double wide) { return kMargins * std::pow(clamp(1 - inside / wide + strays * smooth(0, 0.5, inside / wide), 0, 1.3), 1.25) + std::max(0.0, -inside) * kSeeps; };
    const double mouth = kRainFirst + front(1, kUpperLong, kUpperStops);
    const double by_upper = (kRainFirst + front(up.along, kUpperLong, kUpperStops) + late(upper, half)) / kDay;
    const double by_lower = kNextDay + (front(low.along, kLowerLong, kLowerStops) + late(lower, 25)) / kDay;
    double by_lake = mouth / kDay + 0.02 + kBrim * std::pow(clamp(1 - lake / 58, 0, 1), 1.25) + std::max(0.0, -lake) * 0.0015;
    if (lake > 0 && thread.far < 9) by_lake = std::min(by_lake, (mouth + thread.along * 210 / kRuns + 4 * std::pow(thread.far / 9, 2)) / kDay);
    if (water_at(x, y).when > 1.55) return {kNeverComes, kNeverComes};
    const double nearest = std::max({upper, lower, lake});
    const double water = nearest >= 0 ? std::min({upper >= 0 ? by_upper : 9, lower >= 0 ? by_lower : 9, lake >= 0 ? by_lake : 9}) : std::min({by_upper, by_lower, by_lake});
    // The rain and the damp of the first night are enough for the first shoots. What lies further from all water has them later, and nowhere is there a line.
    const auto far = [](double inside) { return std::max(0.0, -inside) / 900 * 1.6; };
    return {std::min(water, kNeverComes), std::min({kFirstShoots + far(std::max(upper, lake)), by_lower + 0.35 + far(lower), kNeverComes})};
}

// --- How it looks at one corner ---------------------------------------------------------------------------------------

namespace {

constexpr double kFalls = 0.006, kFell = 0.04;       // from the first drops until all of the land is dark
constexpr double kDriesFirst = 0.16, kLowLater = 0.42, kDries = 0.16;
constexpr double kAhead = 0.24, kTakes = 1.0 / 7;    // The clay takes the water up before that gets there.
constexpr double kInWater = -2, kCovers = 1.0 / 30;  // so near to the bank the picture of the awake land is that of the bed
constexpr double kApart = 0.25, kGreens = 1.6;

double begins_green(const LandCorner& at) { return at.green + kApart * hash(at.x, at.y, 45); }

}  // namespace

double wet_there(const LandCorner& at, double days) {
    // Clay takes the water up far beyond its edge, and more slowly than that gets there. And all of the land is dark from the rain, until it dries from its high places down.
    const double fell = smooth(kFalls, kFell, days), dries = kDriesFirst + kLowLater * at.low, wide = 24 + 34 * at.low;
    const double from_rain = 0.40 * fell * (1 - smooth(dries, dries + kDries, days)), takes = fell * clamp((days + kAhead - at.water) / kTakes, 0, 1);
    return std::max(from_rain, 0.62 * takes * (0.45 * smooth(-wide, -wide * 0.35, at.inside) + 0.55 * smooth(-wide * 0.45, -2, at.inside)));
}

double green_there(const LandCorner& at, double days) {
    return at.inside > kInWater ? clamp((days - at.water) / kCovers, 0, 1) : std::pow(clamp((days - begins_green(at)) / kGreens, 0, 1), 0.8);
}

Span wet_time(const LandCorner& at) { return {kFalls, std::max({kFell, kDriesFirst + kLowLater * at.low + kDries, at.water - kAhead + kTakes})}; }

Span green_time(const LandCorner& at) {
    if (at.inside > kInWater) return {at.water, at.water + kCovers};
    return {begins_green(at), begins_green(at) + kGreens};
}

void let_it_come_slowly(Land& land) {
    land.comes_slowly = true;
    for (size_t i = 0; i < land.cells(); i++) {
        const Point at = land.middle(static_cast<int>(i));
        land.when[i] = static_cast<float>(coming_at(at.x, at.y).water);
    }
}

bool stays_dead(const Land& land, const Thing& tree) {
    constexpr Point kAtBridge{462, 590};
    if (!land.comes_slowly || tree.kind != Thing::kTree) return false;
    if (length(tree.x - kAtBridge.x, tree.y - kAtBridge.y) < 24) return true;
    if (length(tree.x - kSpring.x, tree.y - kSpring.y) < 150 || water_at(tree.x, tree.y).inside > -34 || kIsle.inside(tree.x, tree.y) > -4) return false;
    return hash(tree.x, tree.y, 77) < 0.42;
}

}  // namespace reclaim
