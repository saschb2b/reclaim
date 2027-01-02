#include "game/look/mud_plates.h"

#include <algorithm>
#include <cmath>

#include "game/look/things.h"
#include "view/modeller.h"
#include "view/paint_box.h"

namespace reclaim {

using namespace beyond;

namespace {

constexpr double kWide = 27, kHigh = 23;  // from the middle of one of the first pieces to the next

struct Seed {
    double x, y, strong;  // A strong one takes more of the ground from those around it.
};
Seed seed_of(double column, double row) { return {(column + 0.08 + 0.84 * hash(column, row, 661)) * kWide, (row + 0.08 + 0.84 * hash(column, row, 662)) * kHigh, 190 * hash(column, row, 663)}; }

// What is left of an outline on the near side of a line
Outline cut(const Outline& outline, double way_x, double way_y, double far) {
    Outline left;
    for (size_t i = 0; i < outline.size(); i++) {
        const Dot &a = outline[i], &b = outline[(i + 1) % outline.size()];
        const double out_a = a.x * way_x + a.y * way_y - far, out_b = b.x * way_x + b.y * way_y - far;
        if (out_a <= 0) left.push_back(a);
        if ((out_a < 0 && out_b > 0) || (out_a > 0 && out_b < 0)) left.push_back({lerp(a.x, b.x, out_a / (out_a - out_b)), lerp(a.y, b.y, out_a / (out_a - out_b))});
    }
    return left;
}

struct Middle {
    double x = 0, y = 0, area = 0;
};
Middle middle_of(const Outline& outline) {
    Middle middle;
    for (size_t i = 0; i < outline.size(); i++) {
        const Dot &a = outline[i], &b = outline[(i + 1) % outline.size()];
        const double part = a.x * b.y - b.x * a.y;
        middle.area += part / 2, middle.x += (a.x + b.x) * part / 6, middle.y += (a.y + b.y) * part / 6;
    }
    if (middle.area > 1e-6) middle.x /= middle.area, middle.y /= middle.area;
    return middle;
}

// No crack runs straight. All of them bend with the place where they are, so both sides of one still fit together.
Dot bent(const Dot& at) {
    const double x = at.x, y = at.y;
    return {x + 7.0 * (noise(x / 15, y / 15, 664) - 0.5) + 1.5 * (noise(x / 3.1, y / 3.1, 665) - 0.5), y + 7.0 * (noise(x / 15, y / 15, 666) - 0.5) + 1.5 * (noise(x / 3.1, y / 3.1, 667) - 0.5)};
}

// Breaks a piece across its longest way until it is small enough. How small that is differs from one to the next.
void split(const Outline& outline, double number, int depth, std::vector<std::pair<Outline, double>>& to) {
    const Middle middle = middle_of(outline);
    const double small = 22 + 230 * std::pow(hash(number, depth, 668), 2.2);
    if (middle.area < 11) return;
    if (middle.area < small || depth > 6) {
        to.push_back({outline, hash(number, depth, 669)});
        return;
    }
    double xx = 0, xy = 0, yy = 0;
    for (const Dot& dot : outline) xx += (dot.x - middle.x) * (dot.x - middle.x), xy += (dot.x - middle.x) * (dot.y - middle.y), yy += (dot.y - middle.y) * (dot.y - middle.y);
    const double way = 0.5 * std::atan2(2 * xy, xx - yy) + 0.9 * (hash(number, depth, 670) - 0.5), way_x = std::cos(way), way_y = std::sin(way);
    const double far = middle.x * way_x + middle.y * way_y + 0.26 * std::sqrt(middle.area) * (hash(number, depth, 671) - 0.5);
    const double gap = lerp(0.30, 0.95, hash(number, depth, 672)) * std::pow(0.78, depth);
    split(cut(outline, way_x, way_y, far - gap / 2), number * 2 + 1, depth + 1, to);
    split(cut(outline, -way_x, -way_y, -far - gap / 2), number * 2 + 2, depth + 1, to);
}

}  // namespace

double way_down(double x, double y, double bed, double now) {
    return clamp(bed / std::max(bed - now, 1.0) + 0.22 * (noise(x / 21, y / 15, 65) - 0.5) + 0.10 * (noise(x / 17, y / 17, 32) - 0.5), 0, 1);
}

std::vector<MudPlate> mud_plates(double left, double top, double right, double bottom, const std::function<double(double x, double y)>& dry_at) {
    std::vector<MudPlate> plates;
    std::vector<std::pair<Outline, double>> pieces;
    for (double row = std::floor(top / kHigh) - 2; (row - 1) * kHigh < bottom; row++) {
        for (double column = std::floor(left / kWide) - 2; (column - 1) * kWide < right; column++) {
            const Seed here = seed_of(column, row);
            if (dry_at(here.x, here.y) <= 0 && dry_at(here.x - 12, here.y) <= 0 && dry_at(here.x + 12, here.y) <= 0 && dry_at(here.x, here.y - 12) <= 0 && dry_at(here.x, here.y + 12) <= 0) continue;
            constexpr double kFar = 2.2 * kWide;
            Outline outline{{here.x - kFar, here.y - kFar}, {here.x + kFar, here.y - kFar}, {here.x + kFar, here.y + kFar}, {here.x - kFar, here.y + kFar}};
            for (int i = 0; i < 25; i++) {
                if (i == 12) continue;
                const Seed other = seed_of(column + i % 5 - 2, row + i / 5 - 2);
                const double x = other.x - here.x, y = other.y - here.y, far = length(x, y), way_x = x / far, way_y = y / far;
                const double gap = lerp(0.6, 1.9, hash(here.x + other.x, here.y + other.y, 673));
                outline = cut(outline, way_x, way_y, (far * far + here.strong - other.strong) / (2 * far) - gap / 2 + here.x * way_x + here.y * way_y);
                if (outline.size() < 3) break;
            }
            pieces.clear();
            if (outline.size() >= 3) split(outline, std::floor(hash(column, row, 674) * 4096), 0, pieces);
            for (const auto& [piece, own] : pieces) {
                constexpr double kStep = 2.9;
                Outline around;
                for (size_t i = 0; i < piece.size(); i++) {
                    const Dot &a = piece[i], &b = piece[(i + 1) % piece.size()];
                    const double side = length(b.x - a.x, b.y - a.y);
                    if (side < 0.35) continue;
                    const int parts = std::max(static_cast<int>(std::lround(side / kStep)), 1);
                    for (int part = 0; part < parts; part++) around.push_back(bent({lerp(a.x, b.x, static_cast<double>(part) / parts), lerp(a.y, b.y, static_cast<double>(part) / parts)}));
                }
                const Middle middle = middle_of(around);
                if (around.size() < 4 || middle.area < 5 || middle.x < left || middle.x >= right || middle.y < top || middle.y >= bottom) continue;
                MudPlate plate;
                plate.x = middle.x, plate.y = middle.y, plate.own = own, plate.dry = dry_at(middle.x, middle.y);
                if (plate.dry <= 0.02 || hash(own, 1, 675) < 0.035) continue;  // Here and there one has crumbled, or the wind has taken it.
                for (const Dot& dot : around) plate.out_x.push_back(dot.x - middle.x), plate.out_y.push_back(dot.y - middle.y);
                plates.push_back(std::move(plate));
            }
        }
    }
    return plates;
}

void add_mud_plate(const MudPlate& plate, double z, Corners& to) {
    ModelSpace space;
    space.corner = {plate.x, plate.y, z}, space.right = {1, 0, 0}, space.down = {0, 1, 0}, space.out = {0, 0, 1};
    Modeller there(space, true, to);
    const auto own = [&](int which) { return hash(plate.own, which, 676); };
    // They are all of one mud. Some have a little more sand in them, and some lie in the dust.
    const Modeller::Paint paint = painted(own(0) < 0.30 ? PaintBox::kDaubDark : PaintBox::kDrift, Matter::kEarth, 1, 1);
    const double high = lerp(0.25, 1.15 + 0.75 * own(1), plate.dry), curl = plate.dry * (0.10 + 0.45 * own(2) * own(2)), dent = plate.dry * (0.10 + 0.35 * own(3)), light = 0.90 + 0.16 * own(4);
    const double tilt_x = 0.09 * (own(5) - 0.5) * plate.dry, tilt_y = 0.09 * (own(6) - 0.5) * plate.dry;
    const int corners = static_cast<int>(plate.out_x.size());
    // From its foot, which lies under the edge, over that into the dent
    there.lit_surface(corners, 4, paint, false, [&](int column, int row) {
        constexpr double kIn[] = {0.45, 0, 0.22, 1.5}, kLight[] = {0.22, 0.60, 1, 1, 0.97};
        const size_t at = static_cast<size_t>(column % corners);
        const double far = std::max(length(plate.out_x[at], plate.out_y[at]), 0.01), part = row == 4 ? 0 : std::max(1 - kIn[row] / far, 0.35);
        const double x = plate.out_x[at] * part, y = plate.out_y[at] * part, lifts = curl * (0.5 + noise((plate.x + x) / 4, (plate.y + y) / 4, 677));
        const double up = row == 0 ? -0.2 : high + x * tilt_x + y * tilt_y + (row == 1 ? lifts - 0.40 * std::min(high, 1.0) : row == 2 ? lifts : row == 3 ? 0.2 * lifts - 0.3 * dent : -dent);
        return Modeller::Lit{{x, y, up}, kLight[row] * light};
    });
}

}  // namespace reclaim
