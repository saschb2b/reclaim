#include "view/meadow.h"

#include <algorithm>
#include <cmath>

#include "view/meadow_pictures.h"

namespace beyond {

namespace {
uint32_t whole(double value, int most) { return static_cast<uint32_t>(std::clamp<long>(std::lround(value), 0, most)); }
}  // namespace

// The shader takes them apart in the same order (kMeadowCorner).
void MeadowCard::add_to(std::vector<Corner>& corners) const {
    const uint32_t size = whole(wide * 8, 63) | whole(high * 8, 127) << 6 | whole(number * 63, 63) << 13;
    const uint32_t colour = whole(hue * 255, 255) | whole(light * 255, 255) << 8 | whole(lean * 16 + 128, 255) << 16;
    const int picture = MeadowPictures::find(*this);
    for (uint32_t i = 0; i < 4; i++) {
        const uint32_t shape = static_cast<uint32_t>(kind) | i << 3 | static_cast<uint32_t>(std::clamp(count, 1, 8) - 1) << 5;
        corners.push_back({static_cast<float>(x), static_cast<float>(y), static_cast<float>(z), colour | shape << 24, static_cast<float>(size),
                           static_cast<float>(-1 - 2 * picture - (mirrored ? 1 : 0))});
    }
}

Meadow::Growing Meadow::growing_of(float v, float& when) {
    const float from = v < 0 ? -1 - v : v;
    when = (from - std::floor(from)) * 4;
    return static_cast<Growing>(static_cast<int>(v < 0 ? std::floor(std::fmod(from, kOnRock) / 256) * 2 : std::floor(from / 2)));
}

float Meadow::changed(Growing how, double when, float v) {
    if (v >= 0) return growing(how, when, std::fmod(std::floor(v), 2.0f) < 1);
    return growing(how, when, -1 - std::floor(std::fmod(-1 - v, 256.0f))) - (-1 - v >= kOnRock ? kOnRock : 0);
}

Props::Range Meadow::between(Layer layer, double from, double to) const {
    if (starts.empty()) return {};
    const auto row_of = [&](double at) { return static_cast<int>(std::clamp(std::ceil((at - top) / kRow), 0.0, static_cast<double>(rows))); };
    const int start = row_of(from), stop = std::max(row_of(to), start);
    const uint32_t* const first = starts.data() + layer * rows;
    return {first[start], first[stop] - first[start]};
}

Props::Range Meadow::in_row(Layer layer, int row) const {
    if (starts.empty() || row < 0 || row >= rows) return {};
    const uint32_t* const first = starts.data() + layer * rows + row;
    return {first[0], first[1] - first[0]};
}

void Meadow::take_out(const std::function<bool(const Corner&)>& is_gone) {
    uint32_t kept = 0, next = 0;
    const uint32_t cards = static_cast<uint32_t>(corners.size() / 4);
    for (uint32_t card = 0; card <= cards; card++) {
        for (; next < starts.size() && starts[next] == card; next++) starts[next] = kept;
        if (card == cards || is_gone(corners[card * 4])) continue;
        if (kept != card) std::copy_n(corners.begin() + card * 4, 4, corners.begin() + kept * 4);
        kept++;
    }
    corners.resize(kept * 4);
}

}  // namespace beyond
