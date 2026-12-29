#include "game/look/low_air.h"

#include <algorithm>
#include <cmath>

namespace reclaim {

using namespace beyond;

void LowAir::begin(const Land& land) {
    constexpr double kReach = 176, kLeast = 5, kMost = 22;
    columns_ = land.width / kStep + 1, rows_ = land.height / kStep + 1;
    low_.assign(static_cast<size_t>(columns_ * rows_), 0);
    is_any_ = false;
    if (land.high.empty()) return;
    std::vector<double> high;
    for (int row = 0; row < rows_; row++) for (int column = 0; column < columns_; column++) high.push_back(land.height_at(column * kStep, row * kStep));
    constexpr int kFar = static_cast<int>(kReach) / kStep;
    for (int row = 0; row < rows_; row++) {
        for (int column = 0; column < columns_; column++) {
            const double here = high[static_cast<size_t>(row * columns_ + column)];
            double above = 0;  // How much higher it is around there. What is further away counts less.
            for (int down = std::max(-kFar, -row); down <= std::min(kFar, rows_ - 1 - row); down++) {
                for (int across = std::max(-kFar, -column); across <= std::min(kFar, columns_ - 1 - column); across++) {
                    const double far = length(across, down) / kFar;
                    if (far < 1) above = std::max(above, (high[static_cast<size_t>((row + down) * columns_ + column + across)] - here) * (1 - far * far));
                }
            }
            const float low = static_cast<float>(smooth(kLeast, kMost, above));
            low_[static_cast<size_t>(row * columns_ + column)] = low, is_any_ = is_any_ || low > 0;
        }
    }
}

void LowAir::draw(Graphics& graphics, const TiltedCamera& camera, const Land& land, const Hour& hour, double much, double time, const Point& hero) const {
    if (!is_any_ || much <= 0) return;
    const auto cell = [](double at, int most) { return std::clamp(static_cast<int>(std::floor(at / kStep)), 0, most); };
    const int first = cell(camera.west() - 40, columns_ - 2), last = cell(camera.east() + 40, columns_ - 2);
    const int top = cell(camera.north() - 40, rows_ - 2), bottom = cell(camera.south() + 60, rows_ - 2);
    const auto byte = [](float part) { return static_cast<uint32_t>(std::lrint(255 * std::clamp(part, 0.0f, 1.0f))); };
    const uint32_t colour = byte(hour.air.blue) << 16 | byte(hour.air.green) << 8 | byte(hour.air.red);
    const auto thick = [&](int column, int row) {
        const double low = low_at(column, row);
        if (low <= 0) return 0.0;
        const double x = column * kStep, y = row * kStep;
        const double drifts = noise((x - time * 5) / 90, (y - time * 1.5) / 60, 141);  // long clouds, that hardly move
        const double clear = 0.35 + 0.65 * smooth(26, 90, length(x - hero.x, (y - hero.y) * 1.3));  // She is always seen.
        return much * low * (0.45 + 0.75 * drifts) * clear;
    };
    const Graphics::Plain plain = graphics.plain();
    for (int row = top; row <= bottom; row++) {
        for (int column = first; column <= last; column++) {
            const int across[4] = {0, 1, 1, 0}, down[4] = {0, 0, 1, 1};
            double part[4];
            for (int i = 0; i < 4; i++) part[i] = thick(column + across[i], row + down[i]);
            if (part[0] + part[1] + part[2] + part[3] <= 0.01) continue;
            Vertex* const corner = graphics.quads(1, plain.texture);
            for (int i = 0; i < 4; i++) {
                const double x = (column + across[i]) * kStep, y = (row + down[i]) * kStep;
                const TiltedCamera::Point at = camera.project(x, y, land.height_at(x, y));
                corner[i] = {static_cast<float>(at.x), static_cast<float>(at.y), byte(static_cast<float>(part[i])) << 24 | colour, plain.u, plain.v};
            }
        }
    }
}

}  // namespace reclaim
