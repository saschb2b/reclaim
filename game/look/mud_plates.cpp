#include "game/look/mud_plates.h"

#include <algorithm>
#include <cmath>

#include "game/look/things.h"
#include "view/modeller.h"
#include "view/paint_box.h"

namespace reclaim {

using namespace beyond;

namespace {

constexpr double kWide = 4.7;  // from the middle of one plate to the next

struct Seed {
    double x, y, strong;  // A strong one takes more of the ground from those around it.
};
Seed seed_of(double column, double row) { return {(column + 0.08 + 0.84 * hash(column, row, 651)) * kWide, (row + 0.08 + 0.84 * hash(column, row, 652)) * kWide * 0.9, 20 * std::pow(hash(column, row, 653), 2.5)}; }

// What is left of an outline on the near side of a line
void cut(Outline& outline, double way_x, double way_y, double far) {
    Outline left;
    for (size_t i = 0; i < outline.size(); i++) {
        const Dot &a = outline[i], &b = outline[(i + 1) % outline.size()];
        const double out_a = a.x * way_x + a.y * way_y - far, out_b = b.x * way_x + b.y * way_y - far;
        if (out_a <= 0) left.push_back(a);
        if ((out_a < 0 && out_b > 0) || (out_a > 0 && out_b < 0)) left.push_back({lerp(a.x, b.x, out_a / (out_a - out_b)), lerp(a.y, b.y, out_a / (out_a - out_b))});
    }
    outline = left;
}

}  // namespace

double way_down(double x, double y, double bed, double now) {
    return clamp(bed / std::max(bed - now, 1.0) + 0.22 * (noise(x / 21, y / 15, 65) - 0.5) + 0.10 * (noise(x / 17, y / 17, 32) - 0.5), 0, 1);
}

std::vector<MudPlate> mud_plates(const Land& land, double left, double top, double right, double bottom) {
    std::vector<MudPlate> plates;
    if (!land.shores_lost) return plates;
    for (double row = std::floor(top / kWide / 0.9) - 1; row * kWide * 0.9 < bottom; row++) {
        for (double column = std::floor(left / kWide) - 1; column * kWide < right; column++) {
            const Seed here = seed_of(column, row);
            if (here.x < left || here.x >= right || here.y < top || here.y >= bottom) continue;
            const double bed = water_at(here.x, here.y).inside, now = inside_now(here.x, here.y, land.shores_lost);
            if (bed < 1 || now > -2 || now > bed - 1 || land.boards.lift(here.x, here.y) > 0) continue;
            MudPlate plate;
            plate.x = here.x, plate.y = here.y, plate.own = hash(column, row, 654);
            const double down = way_down(here.x, here.y, bed, now);
            plate.damp = smooth(0.30, 0.62, down);
            if (down > 0.70 || hash(column, row, 655) < 0.05 + 0.5 * smooth(0.50, 0.70, down)) continue;
            Outline outline;
            for (int i = 0; i < 12; i++) outline.push_back({1.3 * kWide * std::cos(i * kTau / 12), 1.3 * kWide * std::sin(i * kTau / 12)});
            for (int i = 0; i < 25; i++) {
                const double c = column + i % 5 - 2, r = row + i / 5 - 2;
                if (c == column && r == row) continue;
                const Seed other = seed_of(c, r);
                const double x = other.x - here.x, y = other.y - here.y, far = length(x, y);
                // Both sides of a crack agree on how wide it is. Here and there one goes through that is much wider than the others.
                const double between = hash(column + c, row + r, 656), gap = lerp(0.16, 0.34, between) + (between > 0.85 ? 0.30 : 0);
                cut(outline, x / far, y / far, (far * far + here.strong - other.strong) / (2 * far) - gap * lerp(1, 0.35, plate.damp));
            }
            if (outline.size() < 3) continue;
            double around = 0;
            for (size_t i = 0; i < outline.size(); i++) {
                const Dot &a = outline[i], &b = outline[(i + 1) % outline.size()];
                const double side = length(b.x - a.x, b.y - a.y);
                around += a.x * b.y - b.x * a.y;
                if (side < 0.4) continue;
                plate.out_x.push_back(a.x), plate.out_y.push_back(a.y);
                // Mud does not break straight.
                if (side > 2.8) {
                    const double at = 0.35 + 0.3 * hash(a.x, a.y, 657), in = 1 - 0.13 * hash(a.y, a.x, 658);
                    plate.out_x.push_back(lerp(a.x, b.x, at) * in), plate.out_y.push_back(lerp(a.y, b.y, at) * in);
                }
            }
            if (around < 3 || plate.out_x.size() < 3) continue;
            plates.push_back(std::move(plate));
        }
    }
    return plates;
}

void add_mud_plate(const MudPlate& plate, double z, Corners& to) {
    ModelSpace space;
    space.corner = {plate.x, plate.y, z}, space.right = {1, 0, 0}, space.down = {0, 1, 0}, space.out = {0, 0, 1};
    Modeller there(space, true, to);
    const auto own = [&](int which) { return hash(plate.x, plate.y, 660 + which); };
    const bool is_green = own(0) < 0.10 && plate.damp > 0.1;
    const bool is_dark = plate.damp + 0.4 * (own(1) - 0.5) > 0.6;
    const Modeller::Paint paint = painted(is_green ? PaintBox::kLichen : is_dark ? PaintBox::kDaubDark : PaintBox::kDaub, Matter::kEarth, 1, 1);
    const double high = lerp(0.45 + 0.45 * own(2), 0.15, plate.damp), hollow = lerp(0.20 + 0.20 * own(3), 0, plate.damp);
    const double light = (is_dark ? lerp(1.12, 0.80, plate.damp) : lerp(1, 0.76, plate.damp)) * (0.91 + 0.14 * plate.own);
    const double tilt_x = 0.07 * (own(4) - 0.5) * (1 - plate.damp), tilt_y = 0.07 * (own(5) - 0.5) * (1 - plate.damp);
    const int corners = static_cast<int>(plate.out_x.size());
    // From its foot in the crack over the rim, which has dried first and stands highest, into the hollow in its middle
    there.lit_surface(corners, 2, paint, false, [&](int column, int row) {
        constexpr double kFar[] = {1, 0.94, 0}, kLight[] = {0.38, 1.06, 0.96};
        const size_t at = static_cast<size_t>(column % corners);
        const double x = plate.out_x[at] * kFar[row], y = plate.out_y[at] * kFar[row];
        const double up = row == 0 ? -0.3 : high - (row == 1 ? 0 : hollow) + x * tilt_x + y * tilt_y;
        return Modeller::Lit{{x, y, up}, kLight[row] * light};
    });
}

}  // namespace reclaim
