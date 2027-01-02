#include "game/look/mud_plates.h"

#include <algorithm>
#include <cmath>

#include "game/look/things.h"
#include "view/modeller.h"
#include "view/paint_box.h"

namespace reclaim {

using namespace beyond;

namespace {

using Outline_ = void;
constexpr double kWide = 33, kHigh = 28;  // from the middle of one of the first pieces to the next

struct Seed {
    double x, y, strong;  // A strong one takes more of the ground from those around it.
};
Seed seed_of(double column, double row) { return {(column + 0.16 + 0.68 * hash(column, row, 661)) * kWide, (row + 0.16 + 0.68 * hash(column, row, 662)) * kHigh, 190 * hash(column, row, 663)}; }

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
    return {x + 5.0 * (noise(x / 15, y / 15, 664) - 0.5) + 1.5 * (noise(x / 3.1, y / 3.1, 665) - 0.5), y + 5.0 * (noise(x / 15, y / 15, 666) - 0.5) + 1.5 * (noise(x / 3.1, y / 3.1, 667) - 0.5)};
}

// Every corner has crumbled, and a pointed one more than a blunt one. So a crack is widest where others meet it.
Outline worn(const Outline& outline) {
    Outline to;
    for (size_t i = 0; i < outline.size(); i++) {
        const Dot &before = outline[(i + outline.size() - 1) % outline.size()], &here = outline[i], &next = outline[(i + 1) % outline.size()];
        const double back_x = before.x - here.x, back_y = before.y - here.y, on_x = next.x - here.x, on_y = next.y - here.y, back = length(back_x, back_y), on = length(on_x, on_y);
        if (back < 0.2 || on < 0.2) continue;
        const double pointed = (back_x * on_x + back_y * on_y) / back / on;  // 1 for a needle, and less than 0 for what is blunt
        const double off = 0.12 + 0.75 * std::pow(hash(here.x, here.y, 679), 2) + 1.5 * smooth(0.25, 0.95, pointed);
        const double at_back = std::min(off / back, 0.45), at_on = std::min(off / on, 0.45);
        to.push_back({here.x + back_x * at_back, here.y + back_y * at_back}), to.push_back({here.x + on_x * at_on, here.y + on_y * at_on});
    }
    return to;
}

// Breaks a large piece into some of about the same size. Each takes what is nearest to its middle, so never more than three of these cracks meet, and they end at those around the large one.
void part(const Outline& outline, double number, double size, std::vector<std::pair<Outline, double>>& to) {
    const Middle all = middle_of(outline);
    std::vector<Dot> middles(static_cast<size_t>(std::max(std::lround(all.area / size), 1L)));
    for (size_t i = 0; i < middles.size(); i++) {
        const Dot& corner = outline[static_cast<size_t>(hash(number, static_cast<double>(i), 668) * static_cast<double>(outline.size()))];
        const double out = 0.9 * std::sqrt(hash(number, static_cast<double>(i), 669));
        middles[i] = {lerp(all.x, corner.x, out), lerp(all.y, corner.y, out)};
    }
    const auto around = [&](size_t which, bool has_gap) {
        Outline left = outline;
        for (size_t i = 0; i < middles.size() && left.size() > 2; i++) {
            const double x = middles[i].x - middles[which].x, y = middles[i].y - middles[which].y, far = std::max(length(x, y), 0.01);
            if (i == which) continue;
            const double gap = has_gap ? lerp(0.12, 0.45, hash(number, static_cast<double>(i + which) + 0.1 * static_cast<double>(i > which ? i - which : which - i), 672)) : 0;
            left = cut(left, x / far, y / far, far / 2 - gap / 2 + (middles[which].x * x + middles[which].y * y) / far);
        }
        return left;
    };
    // They move apart until they share the ground almost evenly, but not quite: nobody has laid them.
    for (int times = 0; times < 3; times++) {
        std::vector<Dot> next = middles;
        for (size_t i = 0; i < middles.size(); i++) if (const Middle middle = middle_of(around(i, false)); middle.area > 1) next[i] = {middle.x, middle.y};
        middles = std::move(next);
    }
    for (size_t i = 0; i < middles.size(); i++) if (Outline piece = around(i, true); piece.size() > 2) to.push_back({std::move(piece), hash(number, static_cast<double>(i), 670)});
}

}  // namespace

double way_down(double x, double y, double bed, double now) {
    return clamp(bed / std::max(bed - now, 1.0) + 0.22 * (noise(x / 21, y / 15, 65) - 0.5) + 0.10 * (noise(x / 17, y / 17, 32) - 0.5), 0, 1);
}

std::vector<MudPlate> mud_plates(double left, double top, double right, double bottom, double size, const std::function<double(double x, double y)>& dry_there) {
    left /= size, top /= size, right /= size, bottom /= size;
    const auto dry_at = [&](double x, double y) { return dry_there(x * size, y * size); };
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
                const double gap = lerp(0.7, 2.3, hash(here.x + other.x, here.y + other.y, 673));
                outline = cut(outline, way_x, way_y, (far * far + here.strong - other.strong) / (2 * far) - gap / 2 + here.x * way_x + here.y * way_y);
                if (outline.size() < 3) break;
            }
            pieces.clear();
            // Beside each other they are alike. Towards the edge, where the mud is thin, they get smaller.
            if (outline.size() >= 3) part(outline, hash(column, row, 674) * 4096, lerp(38, 112, clamp(dry_at(here.x, here.y), 0, 1)) * lerp(0.7, 1.4, noise(here.x / 90, here.y / 90, 671)), pieces);
            for (const auto& [sharp, own] : pieces) {
                constexpr double kStep = 3.5;
                const Outline piece = worn(sharp);
                const Middle centre = middle_of(piece);
                const Dot heart = bent({centre.x, centre.y});
                Outline around;
                for (size_t i = 0; i < piece.size(); i++) {
                    const Dot &a = piece[i], &b = piece[(i + 1) % piece.size()];
                    const double side = length(b.x - a.x, b.y - a.y);
                    if (side < 0.35) continue;
                    const int parts = std::max(static_cast<int>(std::lround(side / kStep)), 1);
                    for (int step = 0; step < parts; step++) {
                        // Bits have broken out of its edge, so a crack gets wider and narrower on its way.
                        const double x = lerp(a.x, b.x, static_cast<double>(step) / parts), y = lerp(a.y, b.y, static_cast<double>(step) / parts), off = 1.5 * std::pow(noise(x / 2.3 + 40 * own, y / 2.3, 674), 2.5);
                        const Dot at = bent({x, y});
                        const double to_x = heart.x - at.x, to_y = heart.y - at.y, way = std::max(length(to_x, to_y), off + 1);
                        around.push_back({at.x + to_x / way * off, at.y + to_y / way * off});
                    }
                }
                const Middle middle = middle_of(around);
                if (around.size() < 4 || middle.area < 5 || middle.x < left || middle.x >= right || middle.y < top || middle.y >= bottom) continue;
                MudPlate plate;
                plate.x = middle.x, plate.y = middle.y, plate.own = own, plate.dry = dry_at(middle.x, middle.y);
                if (plate.dry <= 0.02 || hash(own, 1, 675) < 0.03 + 0.75 * std::pow(1 - plate.dry, 2)) continue;  // Here and there one has crumbled, or the wind has taken it.
                for (const Dot& dot : around) plate.out_x.push_back(dot.x - middle.x), plate.out_y.push_back(dot.y - middle.y);
                plate.x *= size, plate.y *= size, plate.size = size;
                plates.push_back(std::move(plate));
            }
        }
    }
    return plates;
}

void add_mud_plate(const MudPlate& plate, double z, Corners& to) {
    ModelSpace space;
    space.corner = {plate.x, plate.y, z}, space.right = {plate.size, 0, 0}, space.down = {0, plate.size, 0}, space.out = {0, 0, plate.size};
    Modeller there(space, true, to);
    const auto own = [&](int which) { return hash(plate.own, which, 676); };
    // They are all of one mud. Some have a little more sand in them, and some lie in the dust.
    const Modeller::Paint paint = plate.is_river ? painted(own(0) < 0.75 ? PaintBox::kBoulder : PaintBox::kDrift, Matter::kEarth, 0.80, 1) : painted(own(0) < 0.35 ? PaintBox::kDaubDark : own(0) < 0.55 ? PaintBox::kBoulder : PaintBox::kDrift, Matter::kEarth, 1, 1);
    double most = 1;
    for (size_t i = 0; i < plate.out_x.size(); i++) most = std::max(most, length(plate.out_x[i], plate.out_y[i]));
    const double thin = plate.is_river ? 0.6 : 1, high = thin * lerp(0.15, 1.0 + 0.7 * own(1), plate.dry), curl = (plate.is_river ? 1.5 : 1) * plate.dry * (0.10 + 0.35 * own(2) * own(2)), dent = plate.dry * (0.10 + 0.30 * own(3)), light = 0.86 + 0.20 * own(4);
    const double tilt_x = 0.7 * thin * thin * (own(5) - 0.5) * plate.dry / most, tilt_y = 0.7 * thin * thin * (own(6) - 0.5) * plate.dry / most;
    const int corners = static_cast<int>(plate.out_x.size());
    const auto at_ring = [&](int column, int row) {
        constexpr double kIn[] = {0.45, 0, 0.22, 1.5}, kLight[] = {0.22, 0.60, 1, 1};
        const size_t at = static_cast<size_t>(column % corners);
        const double far = std::max(length(plate.out_x[at], plate.out_y[at]), 0.01), part = std::max(1 - kIn[row] / far, 0.35);
        const double x = plate.out_x[at] * part, y = plate.out_y[at] * part, lifts = curl * (0.5 + noise((plate.x + x) / 4, (plate.y + y) / 4, 677));
        const double up = row == 0 ? -0.2 : high + x * tilt_x + y * tilt_y + (row == 1 ? lifts - 0.40 * std::min(high, 1.0) : row == 2 ? lifts : 0.2 * lifts - dent);
        return Modeller::Lit{{x, y, up}, kLight[row] * light};
    };
    // From its foot, which lies under the edge, over that down into the dent. What faces away from us is left out, nobody sees it in a crack.
    there.lit_surface(corners, 3, paint, true, at_ring);
    // The dent itself, in strips from one side to the other
    there.lit_surface((corners - 1) / 2, 1, paint, false, [&](int column, int row) { return at_ring(row ? column : corners - 1 - column, 3); });
    // Crumbs of it lie in the cracks beside it.
    const int crumbs = plate.dry < 0.3 ? 0 : static_cast<int>(1.9 * own(8));
    for (int i = 0; i < crumbs; i++) {
        const size_t at = static_cast<size_t>(own(40 + i) * corners) % plate.out_x.size();
        const double far = length(plate.out_x[at], plate.out_y[at]), out = 1 + (0.5 * own(50 + i) - (own(60 + i) < 0.3 ? 2.0 : 0)) / far, r = 0.25 + 0.5 * own(70 + i) * own(70 + i), x = plate.out_x[at] * out, y = plate.out_y[at] * out, up = out < 1 ? high - 0.05 : 0;
        there.lit_surface(4, 2, paint, false, [&](int column, int row) {
            const double turn = kTau * (column % 4 + 0.6 * hash(own(80 + i), column % 4, 681)) / 4, wide = row == 0 ? r : row == 1 ? 0.7 * r : 0;
            return Modeller::Lit{{x + std::cos(turn) * wide, y + std::sin(turn) * wide, up + (row == 0 ? 0 : 0.9 * r)}, (row == 0 ? 0.5 : 1.04) * light};
        });
    }
}

}  // namespace reclaim
