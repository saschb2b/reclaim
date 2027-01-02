#include "game/look/prints.h"

#include <cmath>

#include "view/modeller.h"
#include "view/paint_box.h"

namespace reclaim {

using namespace beyond;

namespace {

using Box = PaintBox;

// The ground hides whatever lies lower than it does, and in spots also what lies right on top of it. So all of this lies over it: the floor of the hollow a little, and the edge hardly more, or one sees a small bowl that stands there.
//
// Where the light comes from over this land for most of a day, on the floor
constexpr Point kSun{0.71, -0.71};

// A hollow with an outline around its middle. `edge(a)` is how far that is there, in pixels to the right and ahead of whoever made it. As in real mud its floor has nearly
// the colour of the ground. What one reads is the dark below the wall on the side of the sun, and across from it an edge that catches the light and has broken off in
// places, by `own` each in other ones.
template <typename Edge>
void hollow(const ModelSpace& space, Corners& to, double deep, double rim, double own, Edge&& edge) {
    constexpr int kRound = 24;
    Modeller ground(space, false, to);
    const Point sun{space.right.x * kSun.x + space.right.y * kSun.y, space.down.x * kSun.x + space.down.y * kSun.y};
    // `place(at, far, sunny, row)`: how many times as far out as the outline, and how high in parts of `deep`
    const auto rings = [&](int rows, const Modeller::Paint& paint, auto&& place) {
        ground.lit_surface(kRound, rows, paint, false, [&](int column, int row) {
            const Dot at = edge(-column * kTau / kRound);
            const double far = std::max(std::hypot(at.x, at.y), 0.01), sunny = (at.x * sun.x + at.y * sun.y) / far;
            const Dot here = place(at, far, sunny, row);
            return Modeller::Lit{{at.x * here.x, at.y * here.x, here.y * deep}, 1};
        });
    };
    rings(2, painted(Box::kPlankDark, Matter::kRough, 0.80, 1), [](const Dot&, double, double, int row) { return row == 0 ? Dot{0.02, 0.42} : row == 1 ? Dot{0.80, 0.42} : Dot{1, 0.46}; });
    rings(1, painted(Box::kLampIron, Matter::kRough, 0.60, 1), [&](const Dot&, double far, double sunny, int row) {
        const double wide = std::min(0.75 * smooth(-0.35, 0.8, sunny), 0.75 * far);
        return row == 0 ? Dot{1 - wide / far, 0.47} : Dot{1, 0.52};
    });
    if (rim <= 0) return;
    rings(2, painted(Box::kDaubDark, Matter::kRough, 0.95, 1), [&](const Dot& at, double far, double sunny, int row) {
        const double left = smooth(0.38, 0.62, noise(own * 97 + 4 + 1.5 * at.x, own * 53 + 4 + 1.5 * at.y, 873)) * (0.12 + 0.88 * smooth(0.3, -0.5, sunny));
        return row == 0 ? Dot{1, 0.52} : row == 1 ? Dot{1 + 0.6 * rim * left / far, 0.56} : Dot{1 + rim * left / far, 0.30};
    });
}

// The front of a boot, from the toes to the middle of the foot. It is broad at the ball, and its inner side is straighter than the outer one.
Dot sole(double a, double side) {
    const double along = std::cos(a), outer = std::sin(a) * side > 0 ? 1.08 : 0.92;
    return {std::copysign(std::pow(std::fabs(std::sin(a)), 0.75), std::sin(a)) * lerp(0.78, 1.16, smooth(-0.7, 0.45, along)) * outer, -along * 1.72};
}

// What a heel scratches that slides ahead. It begins narrow and gets broader, up to the boot that stands at its end.
Dot scratch(double a) {
    const double along = std::cos(a);
    return {std::copysign(std::pow(std::fabs(std::sin(a)), 0.6), std::sin(a)) * lerp(0.5, 0.95, 0.5 + 0.5 * along), -along * 5};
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
};
// Mud that is thrown back behind a boot looks like toes and turns the whole way round, so nothing lies there.
// One who walked here young has a right foot that points far out. She runs as well, and then her steps are twice as long and her feet almost on one line.
constexpr Gait kWalks{10, 1.55, 40, 8, 0.75, 1}, kRuns{30, 0.8, 40, 8, 1.0, 1}, kIsOld{5.0, 1.7, 22, 20, 0.6, 0.96};

class Tracks {
public:
    Tracks(const Trail& trail, double beside, std::vector<OldPrint>& to) : trail_(trail), beside_(beside), to_(to) {}
    void put(OldPrint::Kind kind, double along, double right, double turned, bool left, double deep, double size = 1) {
        const Point at = trail_.at(along), next = trail_.at(along + 1), last = trail_.at(along - 1);
        const double way = std::atan2(next.y - last.y, next.x - last.x), far = beside_ + right;
        to_.push_back({kind, at.x - std::sin(way) * far, at.y + std::cos(way) * far, way + turned * kPi / 180, left, deep, size});
    }
    void step(const Gait& gait, double along, bool left, double own) {
        put(OldPrint::kBoot, along + 0.05 * gait.step * own, left ? -gait.aside : gait.aside, (left ? -gait.left : gait.right) + 4 * own, left, gait.deep, gait.size);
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
        if (print.kind == OldPrint::kSlip) return hollow(space, to, print.deep, 0.3, own, scratch);
        // The heel of a boot is a piece of its own. So one sees which way somebody went.
        ModelSpace heel = space;
        heel.corner = space.corner + space.down * 1.92;
        ModelSpace front = space;
        front.corner = space.corner - space.down * 0.80;
        hollow(front, to, print.deep, 0.42, own, [&](double a) { return sole(a, side); });
        hollow(heel, to, print.deep, 0.22, own + 0.5, [&](double a) { return Dot{std::copysign(std::pow(std::fabs(std::sin(a)), 0.75), std::sin(a)) * 0.90, -std::cos(a) * 0.84}; });
        return;
    }
    // The heel of the hand, and five fingers that are spread as far as they go. The thumb is on the inner side.
    const auto dent = [&](double x, double y, double turned, double wide, double high, double rim) {
        ModelSpace place = space;
        const double c = std::cos(turned), s = std::sin(turned);
        place.corner = space.corner + space.right * x + space.down * y;
        place.right = space.right * c + space.down * s, place.down = space.down * c - space.right * s;
        hollow(place, to, print.deep, rim, own + x, [&](double a) { return Dot{std::sin(a) * wide, -std::cos(a) * high}; });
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
            tracks.put(OldPrint::kBoot, along + 7.5, right, turned * 1.5, left, 1.2);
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
