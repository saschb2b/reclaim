#include "game/look/prints.h"

#include <cmath>

namespace reclaim {

using namespace beyond;

namespace {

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
// One who walked here young has a right foot that points far out. She runs as well, and then her steps are almost four times as long and her feet almost on one line.
constexpr Gait kWalks{10.5, 1.5, 32, 8, 0.85, kBootSize}, kRuns{41, 1.0, 18, 8, 1.0, kBootSize}, kIsOld{6.2, 1.9, 20, 18, 0.75, 0.92 * kBootSize};

class Tracks {
public:
    Tracks(const Trail& trail, double beside, std::vector<OldPrint>& to) : trail_(trail), beside_(beside), to_(to) {}
    void put(OldPrint::Kind kind, double along, double right, double turned, bool left, double deep, double size = kBootSize) {
        const Point at = trail_.at(along), next = trail_.at(along + 1), last = trail_.at(along - 1);
        const double way = std::atan2(next.y - last.y, next.x - last.x), far = beside_ + right;
        const Point there{at.x - std::sin(way) * far, at.y + std::cos(way) * far};
        const double points = way + turned * kPi / 180;
        if (kind == OldPrint::kBoot) leave_print(to_, there, points, left, nullptr, size, deep);
        else to_.push_back({kind, there.x, there.y, points, left, deep, size});
    }
    void step(const Gait& gait, double along, bool left, double own) {
        put(OldPrint::kBoot, along + 0.08 * gait.step * own, (left ? -gait.aside : gait.aside) + 0.4 * own, (left ? -gait.left : gait.right) + 6 * own, left, gait.deep, gait.size);
    }

private:
    const Trail& trail_;
    double beside_;
    std::vector<OldPrint>& to_;
};

}  // namespace

void leave_print(std::vector<OldPrint>& to, const Point& foot, double way, bool left, const Point* stick, double size, double deep) {
    to.push_back({OldPrint::kBoot, foot.x, foot.y, way, left, deep, size});
    if (stick) to.push_back({OldPrint::kStick, stick->x, stick->y, way, left, 1, size});
}

void press(const std::vector<OldPrint>& prints, std::vector<Dent>& to) {
    to.clear();
    for (const OldPrint& print : prints) {
        const double side = print.left ? -1 : 1;
        // A place beside the middle of it and ahead of it, and how far it is turned there
        const auto dent = [&](double beside, double ahead, double turned, double wide, double far) {
            const double across = std::cos(print.way), down = std::sin(print.way);
            to.push_back({print.x + across * ahead - down * beside, print.y + down * ahead + across * beside, std::cos(print.way + turned), std::sin(print.way + turned), print.deep, wide, far, false});
        };
        switch (print.kind) {
        case OldPrint::kBoot: to.push_back({print.x, print.y, std::cos(print.way), std::sin(print.way), print.deep, print.size, print.size, true}); break;
        case OldPrint::kStick: dent(0, 0, 0, 0.85, 0.85); break;
        case OldPrint::kSlip: dent(0, 0, 0, 1.15, 5.0); break;
        case OldPrint::kHand:
            // The heel of the hand, and five fingers that are spread as far as they go. The thumb is on the inner side.
            dent(0, -1.0, 0, 1.6, 1.5);
            for (int finger = 0; finger < 5; finger++) {
                constexpr double kTurned[] = {-1.25, -0.52, -0.16, 0.20, 0.60}, kLong[] = {1.15, 1.40, 1.60, 1.45, 1.15};
                const double turned = side * kTurned[finger], far = 1.95 + kLong[finger];
                dent(std::sin(turned) * far, std::cos(turned) * far - 1.0, turned, 0.66, kLong[finger]);
            }
            break;
        }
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
            tracks.put(OldPrint::kBoot, along + 7.5, right, turned * 1.5, left, 1.0);
            tracks.put(OldPrint::kHand, along + 1, left ? 9 : -9, left ? 24 : -24, !left, 0.9);
            along += 21;
            continue;
        }
        tracks.step(kRuns, along, left, own);
        along += i == slips + 1 ? 34 : kRuns.step;
    }
    return all;
}

std::vector<OldPrint> prints_of_two(const std::vector<Point>& there, const std::vector<Point>& away) {
    std::vector<OldPrint> all;
    const Trail trail{there};
    const double far = trail.whole();
    for (const bool is_old : {false, true}) {
        const Gait& gait = is_old ? kIsOld : kWalks;
        Tracks tracks(trail, is_old ? -9 : 5, all);
        const int steps = static_cast<int>(far / gait.step);
        for (int i = 0; i < steps; i++) tracks.step(gait, far - (steps - i) * gait.step, i % 2, hash(i, is_old ? 5 : 7, 871) * 2 - 1);
        for (const bool left : {false, true}) tracks.step(gait, far, left, 0);  // There they have stood.
    }
    const std::vector<OldPrint> run = prints_of_a_run(away, -9);
    all.insert(all.end(), run.begin(), run.end());
    return all;
}

}  // namespace reclaim
