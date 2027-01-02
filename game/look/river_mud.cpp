#include "game/look/river_mud.h"

#include <algorithm>

#include "game/look/things.h"
#include "view/modeller.h"

namespace reclaim {

using namespace beyond;

std::vector<MudPlate> river_mud(double left, double top, double right, double bottom, const std::function<double(double x, double y)>& mud_at) {
    constexpr double kLarge = 0.75, kSmall = 0.42, kFrom = 0.50, kAround = 16;  // `kFrom`: with so much mud its pieces are large.
    const auto is_in = [](double x, double y, const MudPlate& plate) {
        x = (x - plate.x) / plate.size, y = (y - plate.y) / plate.size;
        bool is = false;
        for (size_t i = 0, before = plate.out_x.size() - 1; i < plate.out_x.size(); before = i++) {
            const double a = plate.out_y[i], b = plate.out_y[before];
            if ((a > y) != (b > y) && x < lerp(plate.out_x[i], plate.out_x[before], (y - a) / (b - a))) is = !is;
        }
        return is;
    };
    const auto lies_on = [&](const MudPlate& one, const MudPlate& other) {
        if (length(one.x - other.x, one.y - other.y) > 2 * kAround) return false;
        if (is_in(one.x, one.y, other)) return true;
        for (size_t i = 0; i < one.out_x.size(); i++) if (is_in(one.x + one.size * one.out_x[i], one.y + one.size * one.out_y[i], other)) return true;
        for (size_t i = 0; i < other.out_x.size(); i++) if (is_in(other.x + other.size * other.out_x[i], other.y + other.size * other.out_y[i], one)) return true;
        return false;
    };
    const auto ragged = [&](double x, double y) { return mud_at(x, y) + 0.30 * (noise(x / 7, y / 7, 685) - 0.5); };
    // Those just outside count as well: no small one may lie in one of them.
    const std::vector<MudPlate> large = mud_plates(left - kAround, top - kAround, right + kAround, bottom + kAround, kLarge, [&](double x, double y) { return ragged(x, y) < kFrom ? 0 : lerp(0.75, 1, smooth(kFrom, 0.95, mud_at(x, y))); });
    std::vector<MudPlate> plates = mud_plates(left, top, right, bottom, kSmall, [&](double x, double y) { return mud_at(x, y) < 0.06 ? 0 : 0.9; });
    const auto is_lost = [&](const MudPlate& plate) {
        if (hash(plate.own, 1, 686) > smooth(0.02, 0.45, ragged(plate.x, plate.y))) return true;
        return std::any_of(large.begin(), large.end(), [&](const MudPlate& other) { return lies_on(plate, other); });
    };
    plates.erase(std::remove_if(plates.begin(), plates.end(), is_lost), plates.end());
    for (const MudPlate& plate : large) if (plate.x >= left && plate.x < right && plate.y >= top && plate.y < bottom) plates.push_back(plate);
    // Each has shrunk, and the less there was of it the more.
    for (MudPlate& plate : plates) plate.is_river = true, plate.size *= lerp(0.78, 1, smooth(0.10, 0.55, mud_at(plate.x, plate.y)));
    return plates;
}

}  // namespace reclaim
