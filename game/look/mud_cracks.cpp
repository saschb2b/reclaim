#include "game/look/mud_cracks.h"

#include <algorithm>
#include <cmath>

#include "game/look/things.h"
#include "view/modeller.h"
#include "view/paint_box.h"

namespace reclaim {

using namespace beyond;

namespace {

constexpr double kWide = 4.6, kHigh = 4.1;  // from the middle of one plate to the next

struct Seed {
    double x, y, strong;  // A strong one takes more of the ground from those around it.
};
Seed seed_of(double column, double row) { return {(column + 0.06 + 0.88 * hash(column, row, 651)) * kWide, (row + 0.06 + 0.88 * hash(column, row, 652)) * kHigh, 20 * std::pow(hash(column, row, 653), 2.5)}; }

// A side of a plate, from one corner to the next, and which of its neighbours lies behind it. -1 for none.
struct Side {
    Dot from;
    int behind;
};

// What is left of a plate on the near side of a line
void cut(std::vector<Side>& sides, double way_x, double way_y, double far, int behind) {
    std::vector<Side> left;
    for (size_t i = 0; i < sides.size(); i++) {
        const Dot &a = sides[i].from, &b = sides[(i + 1) % sides.size()].from;
        const double out_a = a.x * way_x + a.y * way_y - far, out_b = b.x * way_x + b.y * way_y - far;
        const auto between = [&] { return Dot{lerp(a.x, b.x, out_a / (out_a - out_b)), lerp(a.y, b.y, out_a / (out_a - out_b))}; };
        if (out_a <= 0) left.push_back(sides[i]);
        if (out_a <= 0 && out_b > 0) left.push_back({between(), behind});
        if (out_a > 0 && out_b <= 0) left.push_back({between(), sides[i].behind});
    }
    sides = left;
}

}  // namespace

double way_down(double x, double y, double bed, double now) {
    return clamp(bed / std::max(bed - now, 1.0) + 0.22 * (noise(x / 21, y / 15, 65) - 0.5) + 0.10 * (noise(x / 17, y / 17, 32) - 0.5), 0, 1);
}

double plate_at(double x, double y) {
    const double column = std::floor(x / kWide), row = std::floor(y / kHigh);
    double least = 1e9, own = 0;
    for (int i = 0; i < 25; i++) {
        const double c = column + i % 5 - 2, r = row + i / 5 - 2;
        const Seed seed = seed_of(c, r);
        const double far = (seed.x - x) * (seed.x - x) + (seed.y - y) * (seed.y - y) - seed.strong;
        if (far < least) least = far, own = hash(c, r, 654);
    }
    return own;
}

std::vector<MudCrack> mud_cracks(const Land& land, double left, double top, double right, double bottom) {
    std::vector<MudCrack> cracks;
    if (!land.shores_lost) return cracks;
    const auto open = [&](double x, double y) {
        const double bed = water_at(x, y).inside, now = inside_now(x, y, land.shores_lost);
        if (bed < 0 || now > -1 || now > bed - 1 || land.boards.lift(x, y) > 0) return 0.0;
        return smooth(0, 4, bed) * (1 - smooth(0.34, 0.84, way_down(x, y, bed, now)));
    };
    for (double row = std::floor(top / kHigh) - 1; row * kHigh < bottom; row++) {
        for (double column = std::floor(left / kWide) - 1; column * kWide < right; column++) {
            const Seed here = seed_of(column, row);
            if (here.x < left || here.x >= right || here.y < top || here.y >= bottom) continue;
            const double bed = water_at(here.x, here.y).inside;
            if (bed < -kWide || inside_now(here.x, here.y, land.shores_lost) > bed - 1) continue;
            constexpr double kFar = 2.2 * kWide;
            std::vector<Side> sides{{{-kFar, -kFar}, -1}, {{kFar, -kFar}, -1}, {{kFar, kFar}, -1}, {{-kFar, kFar}, -1}};
            for (int i = 0; i < 25; i++) {
                if (i == 12) continue;
                const Seed other = seed_of(column + i % 5 - 2, row + i / 5 - 2);
                const double x = other.x - here.x, y = other.y - here.y, far = length(x, y);
                cut(sides, x / far, y / far, (far * far + here.strong - other.strong) / (2 * far), i);
            }
            for (size_t i = 0; i < sides.size(); i++) {
                if (sides[i].behind <= 12) continue;  // The plate behind it has it already.
                const Dot &a = sides[i].from, &b = sides[(i + 1) % sides.size()].from;
                const double side = length(b.x - a.x, b.y - a.y), own = hash(column * 25 + sides[i].behind, row, 656);
                if (side < 0.3) continue;
                // Here and there one goes on and on that is much wider. Some end in the middle of a plate, and some have not torn yet.
                const double at = 0.3 + 0.4 * hash(own, 1, 657), bent = 0.24 * side * (hash(own, 2, 657) - 0.5), middle_x = here.x + lerp(a.x, b.x, at) - (b.y - a.y) / side * bent, middle_y = here.y + lerp(a.y, b.y, at) + (b.x - a.x) / side * bent;
                const double wide = lerp(0.30, 0.62, own) + 0.42 * smooth(0.55, 0.75, noise(middle_x / 15, middle_y / 12, 74));
                if (own < 0.10) continue;
                const double ends = own > 0.90 ? 0 : 1;
                MudCrack crack{{{here.x + a.x, here.y + a.y, wide * open(here.x + a.x, here.y + a.y)}, {middle_x, middle_y, wide * (0.75 + 0.5 * hash(own, 3, 657)) * open(middle_x, middle_y)}, {here.x + b.x, here.y + b.y, ends * wide * open(here.x + b.x, here.y + b.y)}}};
                if (std::max({crack.knots[0].wide, crack.knots[1].wide, crack.knots[2].wide}) < 0.16) continue;
                for (MudCrack::Knot& knot : crack.knots) if (knot.wide > 0.03) knot.wide = std::max(knot.wide, 0.26);  // Thinner than a point of the screen it would be a row of dots.
                cracks.push_back(crack);
            }
        }
    }
    return cracks;
}

void add_mud_crack(const MudCrack& crack, double z, Corners& to) {
    const MudCrack::Knot &a = crack.knots[0], &b = crack.knots[1], &c = crack.knots[2];
    ModelSpace space;
    space.corner = {b.x, b.y, z + 0.06}, space.right = {1, 0, 0}, space.down = {0, 1, 0}, space.out = {0, 0, 1};
    Modeller there(space, true, to);
    const auto across = [](double x, double y) { const double far = std::max(length(x, y), 1e-6); return Dot{-y / far, x / far}; };
    const Dot ways[] = {across(b.x - a.x, b.y - a.y), across(c.x - a.x, c.y - a.y), across(c.x - b.x, c.y - b.y)};
    there.lit_surface(2, 1, painted(PaintBox::kUmber, Matter::kEarth, 1, 1), false, [&](int column, int row) {
        const MudCrack::Knot& knot = crack.knots[column];
        const double out = (row - 0.5) * knot.wide;
        return Modeller::Lit{{knot.x - b.x + ways[column].x * out, knot.y - b.y + ways[column].y * out, 0}, 0.62};
    });
}

}  // namespace reclaim
