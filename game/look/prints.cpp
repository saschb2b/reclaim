#include "game/look/prints.h"

#include <cmath>

#include "view/modeller.h"
#include "view/paint_box.h"

namespace reclaim {

using namespace beyond;

namespace {

using Box = PaintBox;

// The ground hides whatever lies lower than it does, and in spots also what lies right on top of it. So all of this lies over it: the floor of the hollow a little, and the edge as high as it should be deep.
//
// A hollow with an outline around its middle. `edge(a)` is how far that is there, in pixels to the right and ahead of whoever made it.
template <typename Edge>
void hollow(Modeller& ground, double deep, double rim, Edge&& edge) {
    struct Ring {
        double far, out, z;  // part of the outline, pixels further out than that, and how high in parts of `deep`
    };
    constexpr int kRound = 18;
    const auto rings = [&](const Ring* ring, int count, const Modeller::Paint& paint) {
        ground.lit_surface(kRound, count - 1, paint, false, [&](int column, int row) {
            const Ring& here = ring[row];
            const Dot at = edge(-column * kTau / kRound);
            const double more = here.far + here.out / std::max(std::hypot(at.x, at.y), 0.01);
            return Modeller::Lit{{at.x * more, at.y * more, here.z * deep}, 1};
        });
    };
    // Its floor is darker than any mud, in a colour of its own: less light on the same one hardly shows on the land.
    const Ring floor[] = {{0.02, 0, 0.5}, {0.80, 0, 0.5}, {1, 0.02, 0.9}}, brim[] = {{1, 0, 0.9}, {1, rim * 0.45, 1}, {1, rim, 0.04}};
    rings(floor, 3, painted(Box::kUmber, Matter::kRough, 0.60, 1)), rings(brim, 3, painted(Box::kDrift, Matter::kRough, 0.95, 1));
}

}  // namespace

void add_print(const OldPrint& print, Corners& to) {
    ModelSpace space;
    const double ahead_x = std::cos(print.way), ahead_y = std::sin(print.way);
    space.corner = {print.x, print.y, 0}, space.right = {-ahead_y, ahead_x, 0}, space.down = {-ahead_x, -ahead_y, 0}, space.out = {0, 0, 1};
    space.whole = true;
    const double side = print.left ? -1 : 1;
    if (print.kind == OldPrint::kBoot) {
        Modeller ground(space, false, to);
        hollow(ground, print.deep, 0.55, [&](double a) {
            // Broad at the ball, narrow in the middle, round at the heel. Its inner side is straighter than the outer one.
            const double down = -std::cos(a), along = -down, waist = 1 - 0.34 * std::exp(-std::pow((along + 0.22) / 0.30, 2)), ball = along > 0 ? 1.20 : 0.90, outer = std::sin(a) * side > 0 ? 1.06 : 0.90;
            const double wide = std::copysign(std::pow(std::fabs(std::sin(a)), 0.72), std::sin(a));
            return Dot{wide * waist * ball * outer, down * 2.15};
        });
    } else {
        for (const double half : {-1.0, 1.0}) {
            ModelSpace own = space;
            own.corner = space.corner + space.right * (half * 0.52);
            Modeller ground(own, false, to);
            hollow(ground, print.deep, 0.34, [&](double a) {
                // Round behind, and in front a point that leans towards the other half
                const double along = std::cos(a), narrow = along > 0 ? 1 - 0.55 * along * along : 1;
                return Dot{std::sin(a) * 0.46 * narrow - half * 0.16 * std::max(along, 0.0), -along * 1.05};
            });
        }
    }
}

std::vector<OldPrint> walk_with_goat(Point from, Point to) {
    constexpr double kStep = 9.5, kAside = 1.55, kOut = 40, kIn = 8, kGoat = 8.5, kNarrow = 1.25, kHind = 2.9;  // pixels and degrees
    std::vector<OldPrint> all;
    const double far = length(to.x - from.x, to.y - from.y), way = std::atan2(to.y - from.y, to.x - from.x);
    const auto put = [&](OldPrint::Kind kind, double along, double right, double turned, bool left, double deep) {
        const double bend = 5 * std::sin(along / far * kPi);  // Nobody walks along a ruler.
        all.push_back({kind, from.x + std::cos(way) * along - std::sin(way) * (right + bend), from.y + std::sin(way) * along + std::cos(way) * (right + bend), way + turned * kPi / 180, left, deep});
    };
    for (int i = 0; i * kStep < far; i++) {
        const bool left = i % 2;
        const double own = hash(i, 3, 871) - 0.5, other = hash(i, 9, 872) - 0.5;
        put(OldPrint::kBoot, i * kStep + 0.5 * own, left ? -kAside : kAside, left ? -kIn : kOut, left, 0.75);
        // Its steps are as long as those of a foot, and its hind hoofs come down a little behind the front ones.
        put(OldPrint::kHoof, i * kStep + 3.5 + own, kGoat + (left ? -kNarrow : kNarrow), 5 * other, left, 0.5);
        put(OldPrint::kHoof, i * kStep + 3.5 - kHind + other, kGoat + (left ? -kNarrow : kNarrow) * 0.8, 6 * own, left, 0.5);
    }
    return all;
}

}  // namespace reclaim
