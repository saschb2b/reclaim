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
// A hollow with an outline around its middle. `edge(a)` is how far that is there, in pixels to the right and ahead of whoever made it. Its rim has broken off in places,
// and by `own` each in other ones.
template <typename Edge>
void hollow(Modeller& ground, double deep, double rim, double own, Edge&& edge) {
    struct Ring {
        double far, out, z;  // part of the outline, rims further out than that, and how high in parts of `deep`
    };
    constexpr int kRound = 24;
    const auto rings = [&](const Ring* ring, int count, const Modeller::Paint& paint) {
        ground.lit_surface(kRound, count - 1, paint, false, [&](int column, int row) {
            const Ring& here = ring[row];
            const Dot at = edge(-column * kTau / kRound);
            const double left = 0.05 + 0.95 * smooth(0.40, 0.62, noise(own * 97 + 4 + 1.5 * at.x, own * 53 + 4 + 1.5 * at.y, 873)), more = here.far + here.out * rim * left / std::max(std::hypot(at.x, at.y), 0.01);
            return Modeller::Lit{{at.x * more, at.y * more, here.z * deep}, 1};
        });
    };
    // Its floor is darker than any mud, in a colour of its own: less light on the same one hardly shows on the land.
    const Ring floor[] = {{0.02, 0, 0.5}, {0.80, 0, 0.5}, {1, 0, 0.9}}, brim[] = {{1, 0, 0.9}, {1, 0.45, 1}, {1, 1, 0.04}};
    rings(floor, 3, painted(Box::kUmber, Matter::kRough, 0.60, 1));
    if (rim > 0) rings(brim, 3, painted(Box::kDrift, Matter::kRough, 0.85, 1));
}

// The front of a boot, from the toes to the middle of the foot. It is broad at the ball, and its inner side is straighter than the outer one.
Dot sole(double a, double side) {
    const double along = std::cos(a), outer = std::sin(a) * side > 0 ? 1.08 : 0.92;
    return {std::copysign(std::pow(std::fabs(std::sin(a)), 0.75), std::sin(a)) * lerp(0.78, 1.16, smooth(-0.7, 0.45, along)) * outer, -along * 1.72};
}

// What a heel scratches that slides ahead. It begins as nothing and gets broader, up to the boot that stands at its end.
Dot scratch(double a) {
    const double along = std::cos(a);
    return {std::copysign(std::pow(std::fabs(std::sin(a)), 0.6), std::sin(a)) * lerp(0.15, 0.95, 0.5 + 0.5 * along), -along * 6.5};
}

// A line on the ground. Whoever goes along it does not turn at its corners from one step to the next.
struct Trail {
    std::vector<Point> line;

    double whole() const {
        double sum = 0;
        for (size_t i = 1; i < line.size(); i++) sum += length(line[i].x - line[i - 1].x, line[i].y - line[i - 1].y);
        return sum;
    }
    Point on(double far) const {
        for (size_t i = 1;; i++) {
            const double piece = length(line[i].x - line[i - 1].x, line[i].y - line[i - 1].y);
            if (far <= piece || i + 1 == line.size()) return {lerp(line[i - 1].x, line[i].x, far / piece), lerp(line[i - 1].y, line[i].y, far / piece)};
            far -= piece;
        }
    }
    Point at(double far) const {
        const Point a = on(far - 9), b = on(far), c = on(far + 9);
        return {(a.x + b.x + c.x) / 3, (a.y + b.y + c.y) / 3};
    }
};

// How somebody goes, in pixels and degrees: from step to step, how far each foot is from the line, how far the right one and the left one point out, and how deep.
struct Gait {
    double step, aside, right, left, deep, size;
    OldPrint::Kind kind;
};
// One who walked here young has a right foot that points far out. She runs as well, and then her steps are twice as long and her feet almost on one line.
constexpr Gait kWalks{10, 1.55, 40, 8, 0.75, 1, OldPrint::kBoot}, kRuns{30, 0.8, 40, 8, 1.0, 1, OldPrint::kRun}, kIsOld{5.0, 1.7, 22, 20, 0.6, 0.96, OldPrint::kBoot};

class Tracks {
public:
    Tracks(const Trail& trail, double beside, std::vector<OldPrint>& to) : trail_(trail), beside_(beside), to_(to) {}
    void put(OldPrint::Kind kind, double along, double right, double turned, bool left, double deep, double size = 1) {
        const Point at = trail_.at(along), next = trail_.at(along + 1), last = trail_.at(along - 1);
        const double way = std::atan2(next.y - last.y, next.x - last.x), far = beside_ + right;
        to_.push_back({kind, at.x - std::sin(way) * far, at.y + std::cos(way) * far, way + turned * kPi / 180, left, deep, size});
    }
    void step(const Gait& gait, double along, bool left, double own) {
        put(gait.kind, along + 0.05 * gait.step * own, left ? -gait.aside : gait.aside, (left ? -gait.left : gait.right) + 4 * own, left, gait.deep, gait.size);
    }

private:
    const Trail& trail_;
    double beside_;
    std::vector<OldPrint>& to_;
};

}  // namespace

void add_print(const OldPrint& print, Corners& to) {
    ModelSpace space;
    const double ahead_x = std::cos(print.way), ahead_y = std::sin(print.way);
    space.corner = {print.x, print.y, 0}, space.right = {-ahead_y, ahead_x, 0}, space.down = {-ahead_x, -ahead_y, 0}, space.out = {0, 0, 1};
    space.whole = true;
    space.right = space.right * print.size, space.down = space.down * print.size;
    const double side = print.left ? -1 : 1, own = hash(print.x, print.y, 874);
    if (print.kind != OldPrint::kHand) {
        Modeller ground(space, false, to);
        if (print.kind == OldPrint::kSlip) return hollow(ground, print.deep, 0.5, own, scratch);
        // The heel of a boot is a piece of its own. So one sees which way somebody went.
        ModelSpace heel = space;
        heel.corner = space.corner + space.down * 1.92;
        Modeller behind(heel, false, to);
        ModelSpace front = space;
        front.corner = space.corner - space.down * 0.80;
        Modeller ahead(front, false, to);
        hollow(ahead, print.deep, 0.42, own, [&](double a) { return sole(a, side); });
        hollow(behind, print.deep, 0.22, own + 0.5, [&](double a) { return Dot{std::copysign(std::pow(std::fabs(std::sin(a)), 0.75), std::sin(a)) * 0.90, -std::cos(a) * 0.84}; });
        if (print.kind == OldPrint::kBoot) return;
        // Whoever runs throws the mud back.
        for (int lump = 0; lump < 6; lump++) {
            const double r = 0.34 + 0.40 * hash(own * 99, lump, 875), far = 3.4 + 5.0 * hash(own * 99, lump, 876);
            ground.ball({(hash(own * 99, lump, 877) - 0.5) * (0.8 + 0.5 * far), far, r * 0.5}, {r, r * 0.9, r * 0.8}, painted(Box::kUmber, Matter::kRough, 1, 0.9));
        }
        return;
    }
    // The heel of the hand, and five fingers that are spread as far as they go. The thumb is on the inner side.
    const auto dent = [&](double x, double y, double turned, double wide, double high, double rim) {
        ModelSpace place = space;
        const double c = std::cos(turned), s = std::sin(turned);
        place.corner = space.corner + space.right * x + space.down * y;
        place.right = space.right * c + space.down * s, place.down = space.down * c - space.right * s;
        Modeller ground(place, false, to);
        hollow(ground, print.deep, rim, own + x, [&](double a) { return Dot{std::sin(a) * wide, -std::cos(a) * high}; });
    };
    dent(0, 0.9, 0, 1.45, 1.45, 0.45);
    for (int finger = 0; finger < 5; finger++) {
        constexpr double kTurned[] = {-1.20, -0.48, -0.14, 0.20, 0.58}, kLong[] = {1.05, 1.30, 1.45, 1.32, 1.05};
        const double turned = side * kTurned[finger], far = 1.25 + kLong[finger];
        dent(std::sin(turned) * far, 0.9 - std::cos(turned) * far, turned, 0.44, kLong[finger], 0);
    }
}

std::vector<OldPrint> prints_of_a_run(const std::vector<Point>& line, int slips) {
    std::vector<OldPrint> all;
    const Trail trail{line};
    Tracks tracks(trail, 0, all);
    const double far = trail.whole();
    double along = 2;
    for (int i = 0; along < far; i++) {
        const bool left = i % 2;
        const double own = hash(i, 3, 871) * 2 - 1;
        if (i == slips) {  // The heel shoots ahead, one hand comes down beside it, and the other foot catches her close by.
            const double right = left ? -2.2 : 2.2, turned = left ? -14 : 14;
            tracks.put(OldPrint::kSlip, along - 2, right * 0.3, turned, left, 0.7);
            tracks.put(OldPrint::kRun, along + 7.5, right, turned * 1.5, left, 1.2);
            tracks.put(OldPrint::kHand, along + 1, left ? 9 : -9, left ? 24 : -24, !left, 0.9);
            along += 21;
            continue;
        }
        tracks.step(kRuns, along, left, own);
        along += i == slips + 1 ? 20 : kRuns.step;
    }
    return all;
}

std::vector<OldPrint> prints_of_two(const std::vector<Point>& there, const std::vector<Point>& away) {
    std::vector<OldPrint> all;
    const Trail trail{there};
    const double far = trail.whole();
    for (const bool is_old : {false, true}) {
        const Gait& gait = is_old ? kIsOld : kWalks;
        Tracks tracks(trail, is_old ? -5.5 : 5.5, all);
        const int steps = static_cast<int>(far / gait.step);
        for (int i = 0; i < steps; i++) tracks.step(gait, far - (steps - i) * gait.step, i % 2, hash(i, is_old ? 5 : 7, 871) * 2 - 1);
        for (const bool left : {false, true}) tracks.step(gait, far, left, 0);  // There they have stood.
    }
    const std::vector<OldPrint> run = prints_of_a_run(away, -9);
    all.insert(all.end(), run.begin(), run.end());
    return all;
}

}  // namespace reclaim
