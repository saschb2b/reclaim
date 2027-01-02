#include "game/rules/rim.h"

#include <array>

namespace reclaim::rim {

namespace {

constexpr double kBedHalf = 40;

// The line of the ground, from place to place without a bump in between. Far from the way it bends to the south on both sides, as the rim of a round hole does.
constexpr Point kLine[] = {{-4200, 4300}, {-3200, 3000}, {-2400, 1850}, {-1600, 1010}, {-950, 560}, {-520, 424}, {-200, 420}, {60, 456}, {300, 506}, {520, 572}, {760, 590}, {980, 556},
                           {1180, 568}, {1350, 634}, {1490, 676}, {1600, 660}, {1720, 596}, {1800, 566}, {1862, 516}, {1924, 568}, {2060, 606}, {2260, 594}, {2520, 660}, {3000, 930},
                           {3700, 1620}, {4500, 2750}, {5400, 4300}};
constexpr size_t kAll = std::size(kLine);

double slope_between(size_t i) { return (kLine[i + 1].y - kLine[i].y) / (kLine[i + 1].x - kLine[i].x); }

std::array<double, kAll> make_slopes() {
    std::array<double, kAll> slopes{};
    slopes.front() = slope_between(0), slopes.back() = slope_between(kAll - 2);
    for (size_t i = 1; i + 1 < kAll; i++) {
        const double a = slope_between(i - 1), b = slope_between(i);
        slopes[i] = a * b <= 0 ? 0 : 2 * a * b / (a + b);
    }
    return slopes;
}

double line_at(double x) {
    static const std::array<double, kAll> slopes = make_slopes();
    if (x <= kLine[0].x) return kLine[0].y + (x - kLine[0].x) * slopes.front();
    if (x >= kLine[kAll - 1].x) return kLine[kAll - 1].y + (x - kLine[kAll - 1].x) * slopes.back();
    const size_t i = static_cast<size_t>(std::upper_bound(std::begin(kLine), std::end(kLine), x, [](double at, const Point& p) { return at < p.x; }) - std::begin(kLine)) - 1;
    const double wide = kLine[i + 1].x - kLine[i].x, t = (x - kLine[i].x) / wide, s = t * t * (3 - 2 * t);
    return lerp(kLine[i].y, kLine[i + 1].y, s) + wide * (slopes[i] * t * (1 - t) * (1 - t) - slopes[i + 1] * t * t * (1 - t));
}

double far_from(const Line& line, const Point& p) {
    double least = 1e9;
    for (size_t i = 1; i < line.size(); i++) {
        const Point a = line[i - 1], b = line[i], along{b.x - a.x, b.y - a.y};
        const double t = clamp(((p.x - a.x) * along.x + (p.y - a.y) * along.y) / (along.x * along.x + along.y * along.y), 0, 1);
        least = std::min(least, length(p.x - a.x - t * along.x, p.y - a.y - t * along.y));
    }
    return least;
}

}  // namespace

double coast(double x) {
    x -= kCorner.x;
    // East of the nose a corner has broken off.
    const double broken = 26 * smooth(1566, 1572, x + 3 * std::sin(x)) * smooth(1634, 1620, x);
    double bites = 0;
    for (const Broken& one : kBroken) {
        const double at = std::fabs(x - one.x + 2 * std::sin(x * 0.7)) / one.wide;
        if (at < 0.6) bites += one.deep * smooth(0.56, 0.20, at) * (0.90 + 0.10 * std::sin(x * 0.45));
    }
    return kCorner.y + line_at(x) - broken - bites + 5 * std::sin(x * 0.031 + 0.6) + 3 * std::sin(x * 0.083);
}

double beyond(double x, double y) {
    const double steep = (coast(x + 6) - coast(x - 6)) / 12;
    return (y - coast(x)) / std::sqrt(1 + steep * steep);
}

Point outward(double x, double y) {
    const Point to{beyond(x + 4, y) - beyond(x - 4, y), beyond(x, y + 4) - beyond(x, y - 4)};
    const double far = std::max(length(to.x, to.y), 1e-6);
    return {to.x / far, to.y / far};
}

double bed(double y) { return kMouth.x + 22 * std::sin((y - kMouth.y) / 120); }

Line way() {
    constexpr Point kFirst[] = {{300, 400}, {430, 398}, {580, 374}, {760, 352}, {940, 372}, {1090, 444}};
    Line all;
    for (const Point& p : kFirst) all.push_back({kCorner.x + p.x, kCorner.y + p.y});
    for (double x = kCorner.x + 1190; x <= kCorner.x + 1790; x += 20) all.push_back({x, coast(x) - 36 - 5 * std::sin(x / 70)});
    for (double y = kMouth.y - 46; y >= kCorner.y - 190; y -= 20) all.push_back({bed(y), y});
    return all;
}

Land make() {
    Land land;
    land.width = 2816, land.height = 2304;
    land.columns = land.width / kCell, land.rows = land.height / kCell;
    const size_t cells = static_cast<size_t>(land.columns * land.rows);
    land.solid.assign(cells, kFree), land.ground.assign(cells, Ground::kBare);
    for (std::vector<float>* const one : {&land.grass, &land.full, &land.depth, &land.when, &land.reed}) one->assign(cells, 0);
    const Line steps = way();
    for (size_t i = 0; i < cells; i++) {
        const Point p = land.middle(static_cast<int>(i));
        land.when[i] = 9;
        const double over = beyond(p.x, p.y), aside = std::fabs(p.x - bed(p.y)), walked = far_from(steps, p);
        const bool is_bed = p.y < kMouth.y + 40 && aside < kBedHalf;
        if (over > -7) land.solid[i] = kSheer;
        else if (p.y < kCorner.y - 560) land.solid[i] = kThere;  // Nothing grows on ground that is closed, so it is closed only where nobody looks.
        if (over > 16) continue;  // The turf there hides the last of it.
        land.ground[i] = is_bed ? Ground::kBed : walked < 15 + 6 * noise(p.x / 20, p.y / 20, 3) ? Ground::kPath : Ground::kGrass;
        if (land.ground[i] != Ground::kGrass) continue;
        const double much = clamp(0.10 + 0.85 * noise(p.x / 70, p.y / 55, 21), 0.05, 0.85);
        land.full[i] = static_cast<float>(much * smooth(4, 30, -over) * smooth(14, 40, walked));
    }
    land.grass = land.full;
    const auto put = [&](Thing::Kind kind, double x, double y, double r, double look, double blocks) {
        land.things.push_back({kind, x, y, r, 0, 0, look});
        if (blocks > 0) land.each(x, y, blocks, [&](int i, double, double) { if (land.solid[static_cast<size_t>(i)] == kFree) land.solid[static_cast<size_t>(i)] = kThere; });
    };
    // The wall of her yard ends before the edge.
    for (double y = kGate.y - 190; y < coast(kGate.x - 14) - 14; y += 8.5) {
        if (std::fabs(y - kGate.y) > 23) put(Thing::kRock, kGate.x - 14 + 3 * hash(y, 1), y, 5.5 + 2.5 * hash(y, 3), hash(y, 4), 6);
    }
    for (const double side : {-1.0, 1.0}) put(Thing::kRock, kGate.x - 12, kGate.y + side * 22, 9, 0.3, 8);
    // Bushes hide the edge for a while, between the gate and the nose.
    for (int i = 0; i < 19; i++) {
        const double x = kCorner.x + 560 + 27 * i + 12 * hash(i, 1);
        put(Thing::kBush, x, coast(x) - 24 - 76 * hash(i, 2) * hash(i, 5), 11 + 8 * hash(i, 3), hash(i, 4), 9);
    }
    // Stones that the river has left, a few together and then none for a while
    for (const double side : {-1.0, 1.0}) for (double y = kMouth.y - 96; y > kCorner.y - 260; y -= hash(y, side, 7) < 0.6 ? 11 + 9 * hash(y, side, 8) : 45 + 80 * hash(y, side, 8)) {
        const double size = 5 + 11 * std::pow(hash(y, side, 5), 2), x = bed(y) + side * (kBedHalf + 2 + size + 20 * std::pow(hash(y, side), 2));
        if (beyond(x, y) < -16 && far_from(steps, {x, y}) > 24) put(Thing::kRock, x, y, size, hash(y, side, 6), size + 1);
    }
    land.mark_shelter();
    return land;
}

}  // namespace reclaim::rim
