#include "game/look/river_mud.h"

#include <algorithm>

#include "game/look/things.h"
#include "view/modeller.h"

namespace reclaim {

using namespace beyond;

std::vector<MudPlate> river_mud(double left, double top, double right, double bottom, const std::function<double(double x, double y)>& mud_at) {
    constexpr double kLarge = 0.40, kSmall = 0.21, kFrom = 0.58, kAround = 12;  // `kFrom`: with so much mud its pieces are large.
    const auto wide = [](const MudPlate& plate) {
        double most = 0;
        for (size_t i = 0; i < plate.out_x.size(); i++) most = std::max(most, length(plate.out_x[i], plate.out_y[i]));
        return most * plate.size;
    };
    const auto ragged = [&](double x, double y) { return mud_at(x, y) + 0.30 * (noise(x / 7, y / 7, 685) - 0.5); };
    // Those just outside count as well: no small one may lie in one of them.
    const std::vector<MudPlate> large = mud_plates(left - kAround, top - kAround, right + kAround, bottom + kAround, kLarge, [&](double x, double y) { return ragged(x, y) < kFrom ? 0 : lerp(0.75, 1, smooth(kFrom, 0.95, mud_at(x, y))); });
    std::vector<MudPlate> plates = mud_plates(left, top, right, bottom, kSmall, [&](double x, double y) { return mud_at(x, y) < 0.06 ? 0 : 0.9; });
    const auto is_lost = [&](const MudPlate& plate) {
        if (hash(plate.own, 1, 686) > smooth(0.02, 0.45, ragged(plate.x, plate.y))) return true;
        return std::any_of(large.begin(), large.end(), [&](const MudPlate& other) { return length(plate.x - other.x, plate.y - other.y) < 0.80 * wide(other) + 0.55 * wide(plate); });
    };
    plates.erase(std::remove_if(plates.begin(), plates.end(), is_lost), plates.end());
    for (const MudPlate& plate : large) if (plate.x >= left && plate.x < right && plate.y >= top && plate.y < bottom) plates.push_back(plate);
    // Each has shrunk, and the less there was of it the more.
    for (MudPlate& plate : plates) plate.is_river = true, plate.size *= lerp(0.66, 1, smooth(0.10, 0.75, mud_at(plate.x, plate.y)));
    return plates;
}

}  // namespace reclaim
