#include "game/rules/coming.h"

#include <algorithm>
#include <cmath>

namespace reclaim {

namespace {

constexpr double kRuns = 24;                   // pixels of the front in a second, however long a day is
constexpr double kRainFirst = 2.2;             // seconds before the spring runs over
constexpr double kBrim = 0.44;                 // days until the lake is full
constexpr double kHollow = 20;                 // seconds that its deepest place takes before the thread finds the way out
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
constexpr double kUpperLong = 353, kLowerLong = 555, kDitchLong = 377, kMargins = 5;  // seconds from the point of the tongue to where it reaches both banks

}  // namespace

Coming coming_at(double x, double y) {
    // On the bed of the lake: where the old brook ran, from its mouth to the deepest place and on to the way out
    static const Line kThread{{1010, 610}, {1004, 648}, {968, 684}, {918, 716}, {880, 770}, {806, 806}, {735, 835}};
    constexpr double kThreadLong = 383, kDeepest = 0.57;
    const double wobble = (noise(x / 38, y / 38, 5) - 0.5) * 14;
    const Beside up = beside(x, y, kUpperBrook), low = beside(x, y, kLowerBrook), thread = beside(x, y, kThread);
    const double half = lerp(9, 25, smooth(0, 0.3, up.along)), upper = half + wobble * 0.4 - up.far, lower = 25 + wobble * 0.4 - low.far;
    const double lake = std::min(kLake.inside(x, y) + wobble, wobble * 0.3 - kIsle.inside(x, y));
    // First there is only a thread, which looks for its way between the banks and gets wider behind its point.
    const double strays = (noise(x / 26, y / 26, 6) - 0.5) * 1.1 + (noise(x / 9, y / 9, 7) - 0.5) * 0.35;
    const auto late = [&](double inside, double wide) { return kMargins * std::pow(clamp(1 - inside / wide + strays * smooth(0, 0.5, inside / wide), 0, 1.3), 1.25) + std::max(0.0, -inside) * kSeeps; };
    const double mouth = kRainFirst + front(1, kUpperLong, kUpperStops);
    const double by_upper = (kRainFirst + front(up.along, kUpperLong, kUpperStops) + late(upper, half)) / kDay;
    const auto on_thread = [&](double along) { return mouth + along * kThreadLong / kRuns + kHollow * smooth(kDeepest - 0.02, kDeepest + 0.03, along); };
    const double by_lower = (on_thread(1) + front(low.along, kLowerLong, kLowerStops) + late(lower, 25)) / kDay;
    // Then it rises. What lies nearest to the thread is the lowest ground.
    double by_lake = (on_thread(thread.along) + 6 + std::max(0.0, thread.far - 9) * 0.35) / kDay + kBrim * std::pow(clamp(1 - lake / 58, 0, 1), 1.25) + std::max(0.0, -lake) * 0.0015;
    if (lake > 0 && thread.far < 9) by_lake = std::min(by_lake, (on_thread(thread.along) + 4 * std::pow(thread.far / 9, 2)) / kDay);
    if (water_at(x, y).when > 1.55) return {kNeverComes, kNeverComes, kNeverComes};
    const double nearest = std::max({upper, lower, lake});
    double water = nearest >= 0 ? std::min({upper >= 0 ? by_upper : 9, lower >= 0 ? by_lower : 9, lake >= 0 ? by_lake : 9}) : std::min({by_upper, by_lower, by_lake});
    // The ditch begins at the edge of the lake, so it runs when that is full. It is narrow, so its front is short, and its own banks wait for it.
    if (const Ditch ditch = ditch_at(x, y); nearest < 0 && ditch.inside > -40) {
        constexpr double kWide = 12, kFringe = 1.4, kOwnBank = -14;
        const double edge = clamp(1 - ditch.inside / kWide + 0.3 * strays, 0, 1.3) * kFringe + std::max(0.0, -ditch.inside) * kSeeps;
        const double by_ditch = mouth / kDay + kBrim + (ditch.along * kDitchLong / kRuns + edge) / kDay;
        water = ditch.inside > kOwnBank ? by_ditch : std::min(water, by_ditch);
    }
    // The rain and the damp of the first night are enough for the first shoots. What lies further from all water has them later, and nowhere is there a line.
    const auto far = [](double inside) { return std::max(0.0, -inside) / 900 * 1.6; };
    const double full = lake > std::max({upper, lower, 0.0}) ? std::max(water + kWaterRises, mouth / kDay + kBrim) : water + kWaterRises;
    return {std::min(water, kNeverComes), std::min({kFirstShoots + far(std::max(upper, lake)), by_lower + 0.35 + far(lower), kNeverComes}), full};
}

// --- How it looks at one corner ---------------------------------------------------------------------------------------

namespace {

constexpr double kFalls = 0.6 / kDay, kFell = 11 / kDay;  // from the first drops until all of the land is dark
constexpr double kDriesFirst = 0.34, kLowLater = 0.42, kDries = 0.16;  // The first evening is dark all over.
constexpr double kFromRain = 0.56, kFromWater = 0.74;  // so much darker. Clay beside the water has to stand out from the rest.
constexpr double kAhead = 34 / kDay, kTakes = 22 / kDay;  // The clay takes the water up before that gets there.
constexpr double kInWater = -2, kCovers = 7 / kDay;  // so near to the bank the picture of the awake land is that of the bed
constexpr double kApart = 0.25, kGreens = 1.6;

double begins_green(const LandCorner& at) { return at.green + kApart * hash(at.x, at.y, 45); }

// The bed of the awake land is green where it is shallow, and nobody should see that before there is water over it.
double covers_bed(const LandCorner& at) { return at.water + 14 / kDay * (1 - smooth(6, 20, at.inside)); }

}  // namespace

double bed_at(double x, double y) {
    constexpr double kSteep = 1.6;
    return std::max(water_at(x, y).inside, kSteep * inside_ditch(x, y));
}

double low_at(double x, double y, double inside) {
    return clamp(0.75 * smooth(-190, -12, inside) + 0.9 * (noise(x / 74, y / 58, 47) - 0.5) + 0.35 * (noise(x / 21, y / 17, 48) - 0.5) + 0.12, 0, 1);
}

double wet_there(const LandCorner& at, double days) {
    // Clay takes the water up far beyond its edge, and more slowly than that gets there. And all of the land is dark from the rain, until it dries from its high places down.
    const double fell = smooth(kFalls, kFell, days), dries = kDriesFirst + kLowLater * at.low, wide = 24 + 34 * at.low;
    if (at.inside <= -wide && days >= dries + kDries) return 0;  // far from the water, and dry again
    const double from_rain = kFromRain * fell * (1 - smooth(dries, dries + kDries, days)), takes = fell * clamp((days + kAhead - at.water) / kTakes, 0, 1);
    return std::max(from_rain, kFromWater * takes * (0.45 * smooth(-wide, -wide * 0.35, at.inside) + 0.55 * smooth(-wide * 0.45, -2, at.inside)));
}

double green_there(const LandCorner& at, double days) {
    return green_there(green_time(at), is_bed(at.inside), days);
}

double green_there(const Span& time, bool is_bed, double days) {
    const double part = clamp((days - time.first) / (time.last - time.first), 0, 1);
    return is_bed || part <= 0 || part >= 1 ? part : std::pow(part, 0.8);
}

bool is_bed(double inside) { return inside > kInWater; }

Span wet_time(const LandCorner& at) { return {kFalls, std::max({kFell, kDriesFirst + kLowLater * at.low + kDries, at.water - kAhead + kTakes})}; }

Span green_time(const LandCorner& at) {
    if (is_bed(at.inside)) return {covers_bed(at), covers_bed(at) + kCovers};
    return {begins_green(at), begins_green(at) + kGreens};
}

// The ditch has to run first, and then she needs a morning for it.
double beans_planted() {
    static const double day = coming_at(435, 894).water + 0.15;
    return day;
}

void let_it_come_slowly(Land& land) {
    land.comes_slowly = true;
    for (size_t i = 0; i < land.cells(); i++) {
        const Point at = land.middle(static_cast<int>(i));
        const Coming coming = coming_at(at.x, at.y);
        land.when[i] = static_cast<float>(coming.water), land.fills[i] = static_cast<float>(coming.full - coming.water), land.green[i] = static_cast<float>(coming.green);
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
