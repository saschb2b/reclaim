#include "game/look/staged.h"

#include <cmath>
#include <vector>

#include "view/paint_box.h"
#include "view/prints.h"
#include "view/solids.h"

namespace reclaim {

using namespace beyond;

namespace {

using Box = PaintBox;

// Steps along a line of places, one foot after the other
void walk(const std::vector<Dot>& way, double stride, double aside, double size, double turned_out, double deep) {
    std::vector<double> far{0};
    for (size_t i = 1; i < way.size(); i++) far.push_back(far.back() + std::hypot(way[i].x - way[i - 1].x, way[i].y - way[i - 1].y));
    const auto at = [&](double along) {
        size_t i = 1;
        while (i + 1 < way.size() && far[i] < along) i++;
        const double part = clamp((along - far[i - 1]) / std::max(far[i] - far[i - 1], 0.01), 0, 1);
        return Dot{lerp(way[i - 1].x, way[i].x, part), lerp(way[i - 1].y, way[i].y, part)};
    };
    int number = 0;
    for (double along = 0; along <= far.back(); along += stride, number++) {
        // Round a corner nobody walks as with a ruler.
        const Dot before = at(along - 7), after = at(along + 7), here = at(along);
        const double way_there = std::atan2(after.y - before.y, after.x - before.x), side = number % 2 ? 1 : -1, own = hash(number, size * 10, 611) - 0.5;
        const double points = way_there + side * turned_out + 0.12 * own, out = side * aside;
        Prints::Print one;
        one.x = here.x - std::sin(way_there) * out + 0.7 * own, one.y = here.y + std::cos(way_there) * out + 0.5 * (hash(number, size * 10, 612) - 0.5);
        one.across = std::cos(points), one.down = std::sin(points);
        one.deep = deep * (0.88 + 0.12 * hash(number, size * 10, 613)), one.size = size;
        Prints::old.push_back(one);
    }
}

void stand(double x, double y, double apart, double size, double deep) {
    for (const double side : {-1.0, 1.0}) {
        Prints::Print one;
        const double points = kPi / 2 - side * 0.16;
        one.x = x + side * apart, one.y = y + 0.5 * side, one.across = std::cos(points), one.down = std::sin(points), one.deep = deep, one.size = size;
        Prints::old.push_back(one);
    }
}

}  // namespace

void Staged::choose(const std::string& names) {
    const auto has = [&](const char* name) { return ("," + names + ",").find("," + std::string(name) + ",") != std::string::npos; };
    prints = has("prints"), jar = has("jar");
    Prints::old.clear();
    if (prints) {
        constexpr double kHers = 1.34, kTapers = 1.0;
        // From the door that was open on that day. She walks as she always does, short steps on the outer side, and the other one keeps to her pace.
        walk({{366, 210}, {350, 232}, {322, 251}, {290, 264}, {262, 268}, {245, 266}}, 8.2, 2.9, kHers, 0.30, 1);
        walk({{375, 207}, {362, 223}, {330, 238}, {296, 252}, {272, 257}}, 8.2, 2.3, kTapers, 0.10, 1);
        stand(242, 257, 2.9, kHers, 1), stand(259, 256, 2.4, kTapers, 1);
        // Back alone, and faster
        walk({{270, 250}, {300, 238}, {336, 224}, {368, 206}}, 11.5, 2.2, kTapers, 0.06, 0.95);
    }
}

void add_jar(double x, double y, double z, Modeller& to) {
    const auto clay = [](Box::Colour colour, double light = 1) { return painted(colour, Matter::kRough, light, 0.62); };
    const auto cloth = [](double light = 1) { return painted(Box::kRust, Matter::kSand, light, 0.8); };
    to.turned(x, y, {{2.9, z}, {3.3, z + 0.3}, {4.5, z + 2.2}, {4.9, z + 4.4}, {4.5, z + 6.6}, {3.3, z + 8.2}, {2.7, z + 8.9}, {2.9, z + 9.4}, {0.1, z + 9.6}}, clay(Box::kCreamStone));
    to.turned(x, y, {{4.86, z + 3.9}, {5.02, z + 4.3}, {5.02, z + 5.0}, {4.84, z + 5.4}}, clay(Box::kSlate, 0.9));
    // A piece of the lining of her wrap is tied over it.
    constexpr int kFolds = 9;
    to.surface(4 * kFolds, 3, cloth(0.92), [&](double across, double down) {
        const double angle = kTau * across, wave = 1 + 0.16 * down * std::sin(angle * kFolds), far = lerp(2.75, 3.9, down) * wave;
        return Vector{x + std::cos(angle) * far, y + std::sin(angle) * far * 0.92, z + lerp(8.8, 6.7, down) + 0.3 * std::cos(angle * kFolds) * down};
    });
    to.ball({x, y, z + 9.5}, {3.05, 2.85, 1.15}, cloth(1.05));
    to.turned(x, y, {{2.95, z + 8.5}, {3.15, z + 8.75}, {2.95, z + 9.0}}, painted(Box::kLinen, Matter::kSand, 0.95));
}

}  // namespace reclaim
