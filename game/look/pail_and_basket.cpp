#include "game/look/pail_and_basket.h"

#include <algorithm>
#include <cmath>

#include "view/loose_bodies.h"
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

// It gets narrower towards the top, so that its hoops can be driven down and hold (docs/research/rooms.md).
constexpr int kStaves = 11;
constexpr double kFoot = Bucket::kHalf, kRim = 3.0, kHigh = 6.4, kThick = 0.5, kLevel = 4.9;
constexpr double kEars = 7.5;  // where the handle hangs

// No two staves are equally wide, and none of them is quite as high as the next one.
struct Staves {
    double from[kStaves + 1] = {};
    Staves() {
        for (int i = 0; i < kStaves; i++) from[i + 1] = from[i] + 0.65 + 0.7 * hash(i, 1, 571);
        for (double& angle : from) angle *= kTau / from[kStaves];
    }
    static double high(int i) { return kHigh + 0.34 * (hash(i, 2, 571) - 0.5); }
};

Vector on_stave(double angle, double high, double in) {
    const double out = lerp(kFoot, kRim, high / kHigh) - in;
    return {std::cos(angle) * out, std::sin(angle) * out, high};
}

void add_hoop(double low, double wide, double light, Modeller& to) {
    // Its lower edge stands off the wood, and there is rust where the water stays.
    to.shell(26, 1, painted(Box::kUmber, Matter::kIron, light * 0.5, 1), [&](double across, double way) { return on_stave(kTau * across, std::max(low - 0.22 + 0.3 * way, 0.0), -0.04); });
    to.shell(26, 1, iron(Box::kDarkIron, light), [&](double across, double way) {
        const double angle = kTau * across, high = low + wide * way + 0.1 * std::sin(angle + low);  // It was driven on with a hammer, and is not level.
        return on_stave(angle, high, -0.2 + 0.05 * way);
    });
}

}  // namespace

void add_bucket(const Bucket& bucket, double floor, Corners& to) {
    const size_t first = to.size();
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
    // Sun and water have made the wood grey. So it also stands out from the path, which has the colour of fresh wood.
    const auto stave = [&](int i, bool inside) {
        const double from = staves.from[i], till = staves.from[i + 1], own = hash(i, 3, 571);
        const Paint paint = wood(own > 0.35 ? Box::kDriftDark : Box::kDrift, (inside ? 0.72 : 1.02) * (own > 0.35 ? 1 : 0.72) + 0.2 * hash(i, 4, 571), inside ? 1 : 0.62);
        pail.surface(2, 3, paint, [&](double across, double down) {
            const double angle = lerp(from, till, inside ? 1 - across : across) + 0.032 * (across < 0.5 ? 1 : -1) * (across > 0.1 && across < 0.9 ? 0 : 1) * (inside ? -1 : 1);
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
    pail.surface(8, 1, painted(Box::kSky, Matter::kGlass, 1.15, 1), [&](double across, double down) {
        const double angle = lerp(-2.5, -0.9, across), far = wide * (0.9 - 0.2 * down * std::sin(kPi * across)), x = std::cos(angle) * far, y = std::sin(angle) * far;
        return Vector{x, y, level_at(x, y) + 0.03};
    });
    // The dark between the staves, which have dried and shrunk many times
    pail.shell(22, 1, wood(Box::kIndoors, 0.5, 1), [&](double across, double way_up) { return on_stave(kTau * across, way_up * (kHigh - 0.3), 0.05); });
    for (int i = 0; i < kStaves; i++) stave(i, false);
    add_hoop(0.1, 0.95, 0.95, pail), add_hoop(3.3, 0.9, 1.1, pail);
    // Two straps of iron are riveted to the staves, and the handle hangs in them.
    for (const double end : {-1.0, 1.0}) {
        const auto strap = [&](double high) { return end * (lerp(kFoot, kRim, high / kHigh) + 0.2); };
        pail.rod({{{strap(3.4), 0, 3.4}, 0.34}, {{strap(5.6), 0, 5.6}, 0.4}, {{strap(7), 0, 7}, 0.44}, {{strap(7.5), 0.05, kEars + 0.45}, 0.34}}, iron(Box::kDarkIron, 1.1));
        pail.ball({strap(5.0) + end * 0.3, 0, 5.0}, {0.2, 0.2, 0.2}, iron(Box::kIron, 1.1));
    }
    // It has fallen to the back, and lies above the rim. The smith has twisted its two arms and left the middle thick for a hand.
    const double rest = 1.05 + 0.5 * leans, out = lerp(kFoot, kRim, kEars / kHigh) + 0.45;
    const auto bail = [&](double part) {
        const double angle = kPi * part, high = 3.3 * std::pow(std::sin(angle), 0.75) + 0.16 * std::sin(5 * angle);
        return Vector{-std::cos(angle) * out, -high * std::sin(rest), kEars + high * std::cos(rest)};
    };
    constexpr double kArm = 0.34;
    for (const bool second : {false, true}) {
        for (const int strand : {0, 1}) {
            std::vector<Knot> wire;
            for (int i = 0; i <= 14; i++) {
                const double part = kArm * i / 14, turned_by = kPi * strand + i * 1.15;
                wire.push_back({bail(second ? 1 - part : part) + Vector{0, std::cos(turned_by), std::sin(turned_by)} * 0.14, 0.17});
            }
            pail.rod(wire, iron(strand ? Box::kDarkIron : Box::kIron, strand ? 0.9 : 0.85));
        }
    }
    // Her hand has worn it bright there, in all the years.
    std::vector<Knot> worn;
    for (int i = 0; i <= 8; i++) worn.push_back({bail(lerp(kArm - 0.02, 1 - kArm + 0.02, i / 8.0)), 0.24 + 0.14 * std::sin(kPi * i / 8)});
    pail.rod(worn, iron(Box::kIron, 1.5));
    go_around(to, first);
}

// --- The basket ------------------------------------------------------------------------------------------------------

void add_bean_basket(const Vector& at, double way, Corners& to) {
    const size_t first = to.size();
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
    // What grew on the bank that year, peeled or not: every rod has a colour and a thickness of its own.
    const auto willow = [](int rod, double light) {
        constexpr Box::Colour kRods[] = {Box::kPlankDark, Box::kUmber, Box::kDriftDark, Box::kDrift, Box::kUmber};
        return wood(kRods[static_cast<size_t>(5 * hash(rod, 4, 573))], light * (0.78 + 0.4 * hash(rod, 1, 573)), 0.85);
    };
    // Its floor and the dark between the rods
    basket.surface(24, 2, wood(Box::kPlankDark, 0.55, 1), [&](double across, double down) {
        const Vector edge = place(kTau * across, 0.35);
        return Vector{edge.x * (1 - down), edge.y * (1 - down), 0.35};
    });
    for (int i = -3; i <= 3; i++) basket.rod({{{i * 0.8, -1.85 + 0.08 * i * i, 0.42}, 0.18}, {{i * 0.8, 1.85 - 0.08 * i * i, 0.42}, 0.18}}, willow(i + 3, 0.72));
    basket.surface(24, 3, wood(Box::kPlankDark, 0.5, 1), [&](double across, double down) { return place(kTau * (1 - across), kTop * down, -0.12); });
    basket.surface(24, 3, wood(Box::kPlankDark, 0.6, 0.8), [&](double across, double down) { return place(kTau * across, kTop * down, 0.02); });
    // Each rod goes before one stake and behind the next, and the one above it the other way round. None reaches all the way:
    // where one ends the next one is pushed in beside it, and its thick end stands out.
    constexpr int kStakes = 18, kRows = 5;
    for (int row = 0; row < kRows; row++) {
        const int from = static_cast<int>(kStakes * hash(row, 5, 574)), long_as = 7 + static_cast<int>(4 * hash(row, 6, 574));
        for (int start = 0, rod = 0; start < kStakes; start += long_as, rod++) {
            const int till = std::min(start + long_as, kStakes), own = row * 7 + rod;
            const double thick = 0.31 + 0.12 * hash(own, 2, 574);
            std::vector<Knot> bent;
            for (int i = start; i <= till; i++) {
                const double high = 0.42 + 0.7 * row + 0.16 * (hash(own, i, 575) - 0.5), ends = i == start || i == till ? 0.16 : 0;
                bent.push_back({place(kTau * (from + i) / kStakes, high, 0.06 + ends + ((from + i + row) % 2 ? 0.19 : -0.15)), thick * (i == till ? 0.7 : 1)});
            }
            basket.rod(bent, willow(own, 0.98));
        }
    }
    // The rim is two thick rods, twisted round each other. In one place it broke, and somebody has wound new, pale willow round it.
    for (const int strand : {0, 1}) {
        std::vector<Knot> rim;
        for (int i = 0; i <= 84; i++) {
            const double twist = kPi * strand + kTau * 14 * i / 84;
            rim.push_back({place(kTau * i / 84, kTop - 0.05 + 0.15 * std::sin(twist), 0.05 + 0.15 * std::cos(twist)), strand ? 0.34 : 0.38});
        }
        basket.rod(rim, wood(strand ? Box::kUmber : Box::kPlankDark, strand ? 0.95 : 1.2, 1));
    }
    constexpr double kFrom = 0.95, kTill = 1.75;  // on the side that looks to her, and to us when she comes towards us
    const auto wind = [&](double angle, double thick, const Paint& paint) {
        const Vector middle = place(angle, kTop - 0.05, 0.05), out{std::cos(angle), std::sin(angle), 0}, along{-out.y * 0.28, out.x * 0.28, 0};
        basket.rod({{middle - out * 0.47 - along + Vector{0, 0, -0.1}, thick}, {middle + Vector{0, 0, 0.42}, thick}, {middle + out * 0.49 + along + Vector{0, 0, -0.2}, thick}}, paint);
    };
    for (int i = 0; i < 11; i++) wind(lerp(kFrom, kTill, i / 10.0) + 0.05 * (hash(i, 3, 575) - 0.5), 0.2 + 0.06 * hash(i, 4, 575), wood(Box::kBlownSand, 1.0 + 0.16 * hash(i, 2, 575), 1));
    const Vector end = place(kTill + 0.05, kTop - 0.3, 0.5);
    basket.rod({{end, 0.2}, {end + Vector{0.3, 0.55, -0.5}, 0.1}}, wood(Box::kBlownSand, 1.05, 1));  // the end that was never cut off
    go_around(to, first);
}

}  // namespace reclaim
