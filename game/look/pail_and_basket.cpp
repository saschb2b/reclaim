#include "game/look/pail_and_basket.h"

#include <algorithm>
#include <cmath>

#include "view/paint_box.h"
#include "view/solids.h"
#include "view/turn.h"

namespace reclaim {

using namespace beyond;

namespace {

using Box = PaintBox;
using Paint = Modeller::Paint;
using Knot = Modeller::Knot;

Paint wood(Box::Colour colour, double light, double foot = 0.8) { return painted(colour, Matter::kWood, light, foot); }
Paint iron(Box::Colour colour, double light) { return painted(colour, Matter::kIron, light, 1); }

// --- The bucket ------------------------------------------------------------------------------------------------------

constexpr int kStaves = 13;
constexpr double kFoot = 2.75, kRim = Bucket::kHalf, kHigh = 6.2, kThick = 0.5, kLevel = 4.5;

// No two staves are equally wide, and none of them is quite as high as the next one.
struct Staves {
    double from[kStaves + 1] = {};
    Staves() {
        for (int i = 0; i < kStaves; i++) from[i + 1] = from[i] + 0.75 + 0.5 * hash(i, 1, 571);
        for (double& angle : from) angle *= kTau / from[kStaves];
    }
    static double high(int i) { return kHigh + 0.3 * (hash(i, 2, 571) - 0.5); }
};

Vector on_stave(double angle, double high, double in) {
    const double out = lerp(kFoot, kRim, high / kHigh) - in;
    return {std::cos(angle) * out, std::sin(angle) * out, high};
}

void add_hoop(double low, double wide, double light, Modeller& to) {
    to.shell(26, 1, iron(Box::kDarkIron, light), [&](double across, double way) {
        const double angle = kTau * across, high = low + wide * way + 0.1 * std::sin(angle + low);  // It was driven on with a hammer, and is not level.
        return on_stave(angle, high, -0.11 - 0.05 * way);
    });
}

}  // namespace

void add_bucket(const Bucket& bucket, double floor, Corners& to) {
    // It rocks on the edge of its foot, on that side to which it leans.
    const double leans = bucket.leans(), side = leans < 0 ? -1 : 1;
    const Vector way{std::cos(bucket.way), std::sin(bucket.way), 0};
    const Turn turn = turn_around({-way.y, way.x, 0}, leans);
    const Vector edge = way * (kFoot * side);
    ModelSpace space;
    space.corner = Vector{bucket.at.x, bucket.at.y, floor} + edge - turned(edge, turn);
    space.right = turned(Vector{1, 0, 0}, turn), space.down = turned(Vector{0, 1, 0}, turn), space.out = turned(Vector{0, 0, 1}, turn);
    space.whole = true;
    Modeller pail(space, true, to);
    static const Staves staves;
    // What is added later covers what was there: its inside, the water, and then the staves in front of both.
    const auto stave = [&](int i, bool inside) {
        const double from = staves.from[i], till = staves.from[i + 1], own = hash(i, 3, 571);
        const Paint paint = wood(own > 0.55 ? Box::kDrift : Box::kPlank, (inside ? 0.62 : 0.8) + 0.24 * hash(i, 4, 571), inside ? 1 : 0.6);
        pail.surface(2, 3, paint, [&](double across, double down) {
            const double angle = lerp(from, till, inside ? 1 - across : across) + 0.018 * (across < 0.5 ? 1 : -1) * (across > 0.1 && across < 0.9 ? 0 : 1) * (inside ? -1 : 1);
            return on_stave(angle, down * Staves::high(i), inside ? kThick : 0);
        });
        if (!inside) {
            pail.surface(2, 1, wood(Box::kDrift, 1.0 + 0.14 * own, 1), [&](double across, double down) { return on_stave(lerp(from, till, across), Staves::high(i), kThick * down); });
        }
    };
    for (int i = 0; i < kStaves; i++) stave(i, true);
    // The water stays level while the wood around it does not.
    const double slope = std::tan(leans) * 1.25;
    const auto level_at = [&](double x, double y) { return kLevel + slope * (x * way.x + y * way.y); };
    const double wide = lerp(kFoot, kRim, kLevel / kHigh) - kThick + 0.1;
    pail.surface(16, 3, painted(Box::kSea, Matter::kGlass, 0.66, 1), [&](double across, double down) {
        const double angle = kTau * across, far = wide * (1 - down), x = std::cos(angle) * far, y = std::sin(angle) * far;
        return Vector{x, y, level_at(x, y)};
    });
    // One sees the sky in it, as a pale edge on the far side.
    pail.surface(8, 1, painted(Box::kSky, Matter::kGlass, 0.95, 1), [&](double across, double down) {
        const double angle = lerp(-2.5, -0.9, across), far = wide * (0.9 - 0.2 * down * std::sin(kPi * across)), x = std::cos(angle) * far, y = std::sin(angle) * far;
        return Vector{x, y, level_at(x, y) + 0.03};
    });
    for (int i = 0; i < kStaves; i++) stave(i, false);
    add_hoop(1.0, 0.75, 1.0, pail), add_hoop(4.35, 0.8, 1.12, pail);
    // Two staves are longer, and the handle hangs in them. Her hand has worn it bright in the middle, and it has worn the holes.
    for (const double end : {-1.0, 1.0}) {
        const double out = kRim - 0.22;
        pail.block({end * out - 0.32, -0.95, kHigh - 1.4}, {end * out + 0.32, 0.95, 8.0}, 0.26, wood(Box::kDrift, 0.98, 0.9));
        pail.ball({end * (out + 0.3), 0, 7.25}, {0.16, 0.36, 0.42}, wood(Box::kIndoors, 0.8, 1));
    }
    std::vector<Knot> bail;
    const double rest = 1.02 + 0.5 * leans;  // It has fallen to the back, and lies above the rim.
    for (int i = 0; i <= 12; i++) {
        const double angle = kPi * i / 12, high = 3.5 * std::pow(std::sin(angle), 0.8);
        bail.push_back({{-std::cos(angle) * (kRim + 0.12), -high * std::sin(rest), 7.25 + high * std::cos(rest)}, 0.2});
    }
    pail.rod(bail, iron(Box::kDarkIron, 1.05));
    std::vector<Knot> worn;
    for (int i = 4; i <= 8; i++) worn.push_back({bail[static_cast<size_t>(i)].at + Vector{0, 0, 0.02}, 0.29 - 0.03 * std::abs(i - 6)});
    pail.rod(worn, iron(Box::kIron, 1.5));
}

// --- The basket ------------------------------------------------------------------------------------------------------

void add_bean_basket(const Vector& at, double way, Corners& to) {
    const Vector ahead{std::cos(way), std::sin(way), 0};
    ModelSpace space;
    space.corner = at, space.right = {-ahead.y, ahead.x, 0}, space.down = ahead * -1, space.out = {0, 0, 1};
    space.whole = true;
    Modeller basket(space, true, to);
    constexpr double kTop = kBasketHigh;
    // Somebody has made it over the knee, and it has dried a little crooked.
    const auto place = [](double angle, double high, double out = 0) {
        const double part = high / kTop, wave = 1 + 0.035 * std::sin(2 * angle + 0.6) + 0.02 * std::sin(3 * angle + 2), belly = 0.25 * std::sin(kPi * part);
        return Vector{std::cos(angle) * (lerp(3.0, 3.85, part) * wave + belly + out), std::sin(angle) * (lerp(2.0, 2.68, part) * wave + belly + out), high + part * (0.28 * std::sin(2 * angle + 2.2) + 0.12 * std::sin(5 * angle))};
    };
    const auto willow = [](int row, double light) { return wood(row % 3 == 1 ? Box::kUmber : row % 3 == 2 ? Box::kOchre : Box::kPlankDark, light * (0.92 + 0.22 * hash(row, 1, 573)), 0.85); };
    // Its floor and the dark between the rods
    basket.surface(24, 2, wood(Box::kPlankDark, 0.55, 1), [&](double across, double down) {
        const Vector edge = place(kTau * across, 0.35);
        return Vector{edge.x * (1 - down), edge.y * (1 - down), 0.35};
    });
    for (int i = -3; i <= 3; i++) basket.rod({{{i * 0.8, -1.85 + 0.08 * i * i, 0.42}, 0.18}, {{i * 0.8, 1.85 - 0.08 * i * i, 0.42}, 0.18}}, willow(i + 3, 0.72));
    basket.surface(24, 3, wood(Box::kPlankDark, 0.5, 1), [&](double across, double down) { return place(kTau * (1 - across), kTop * down, -0.12); });
    basket.surface(24, 3, wood(Box::kPlankDark, 0.6, 0.8), [&](double across, double down) { return place(kTau * across, kTop * down, 0.02); });
    // Each rod goes before one stake and behind the next, and the one above it the other way round.
    constexpr int kStakes = 22, kRows = 7;
    for (int row = 0; row < kRows; row++) {
        std::vector<Knot> rod;
        for (int i = 0; i <= kStakes; i++) rod.push_back({place(kTau * (i + 0.5 * row) / kStakes, 0.36 + 0.5 * row, 0.05 + ((i + row) % 2 ? 0.15 : -0.13)), 0.26 + 0.05 * hash(row, i, 574)});
        basket.rod(rod, willow(row, 0.95));
    }
    // The rim is wound from thicker ones. In one place it broke, and somebody has wound new, pale willow round it.
    std::vector<Knot> rim;
    for (int i = 0; i <= 28; i++) rim.push_back({place(kTau * i / 28, kTop - 0.05, 0.05), 0.42});
    basket.rod(rim, willow(1, 1.05));
    constexpr double kFrom = 0.95, kTill = 1.75;  // on the side that looks to her, and to us when she comes towards us
    const auto wind = [&](double angle, double thick, const Paint& paint) {
        const Vector middle = place(angle, kTop - 0.05, 0.05), out{std::cos(angle), std::sin(angle), 0}, along{-out.y * 0.28, out.x * 0.28, 0};
        basket.rod({{middle - out * 0.47 - along + Vector{0, 0, -0.1}, thick}, {middle + Vector{0, 0, 0.42}, thick}, {middle + out * 0.49 + along + Vector{0, 0, -0.2}, thick}}, paint);
    };
    for (int i = 0; i < 46; i++) {
        const double angle = kTau * i / 46;
        if (std::min(std::fabs(angle - kPi - kFrom - 0.4), std::fabs(angle - kFrom - 0.4)) < 0.4 && angle < kTill) continue;
        wind(angle, 0.16, willow(i, 1.12));
    }
    for (int i = 0; i < 11; i++) wind(lerp(kFrom, kTill, i / 10.0), 0.21, wood(Box::kBlownSand, 1.0 + 0.16 * hash(i, 2, 575), 1));
    const Vector end = place(kTill + 0.05, kTop - 0.3, 0.5);
    basket.rod({{end, 0.2}, {end + Vector{0.3, 0.55, -0.5}, 0.1}}, wood(Box::kBlownSand, 1.05, 1));  // the end that was never cut off
}

}  // namespace reclaim
