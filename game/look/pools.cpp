#include "game/look/pools.h"

#include <algorithm>
#include <cmath>

namespace reclaim {

namespace {
constexpr double kDeepest = 4, kHighest = 1, kAll = kDeepest + kHighest;  // as in view/free_pools.h
constexpr uint32_t kIsThere = 0xff00ff00;                                 // the engine takes the green for that
}  // namespace

void Pool::open(double left, double top, int columns, int rows, const std::vector<float>& inside, const std::vector<float>& when, double rises, bool slowly) {
    left_ = left, top_ = top, columns_ = columns, rows_ = rows, wake_ = -1, rises_ = rises;
    if (std::none_of(inside.begin(), inside.end(), [](float one) { return one > -4; })) return;
    const int across = columns * kCell, down = rows * kCell, corners = columns + 1;
    deep_.assign(static_cast<size_t>(across * down), 0);
    when_.reserve(static_cast<size_t>(columns * rows));
    if (slowly) fine_.assign(deep_.size(), 1e6f), last_.reserve(static_cast<size_t>(columns * rows));
    for (int row = 0; row < rows; row++) {
        for (int column = 0; column < columns; column++) {
            const size_t first = static_cast<size_t>(row * corners + column);
            when_.push_back(std::min({when[first], when[first + 1], when[first + static_cast<size_t>(corners)], when[first + static_cast<size_t>(corners) + 1]}));
            if (slowly) last_.push_back(-1e6f);
            const float* const in = &inside[first];
            if (std::max({in[0], in[1], in[corners], in[corners + 1]}) < -7) continue;
            for (int py = 0; py < kCell; py++) {
                for (int px = 0; px < kCell; px++) {
                    const double x = left + column * kCell + px + 0.5, y = top + row * kCell + py + 0.5, u = (px + 0.5) / kCell, v = (py + 0.5) / kCell;
                    const double far = lerp(lerp(static_cast<double>(in[0]), static_cast<double>(in[1]), u), lerp(static_cast<double>(in[corners]), static_cast<double>(in[corners + 1]), u), v);
                    // The ground goes down softly, in lumps, and here and there a tongue of it reaches far out.
                    const double lumps = (noise(x / 13, y / 10, 91) - 0.5) * 1.5 + (noise(x / 5.5, y / 4.5, 92) - 0.5) * 0.7, tongue = (noise(x / 34, y / 26, 93) - 0.5) * 9;
                    const double reach = far + tongue, deep = reach * 0.17 + lumps * (1 - smooth(6, 22, reach));
                    deep_[static_cast<size_t>((row * kCell + py) * across + column * kCell + px)] = static_cast<uint8_t>(clamp((deep + kHighest) / kAll, 0, 1) * 255);
                }
            }
            if (slowly) {
                const float* const at = &when[first];
                float last = -1e6f;  // Where there is never any water nobody has to look again. Beside a bank that would be for days.
                for (int py = 0; py < kCell; py++) {
                    for (int px = 0; px < kCell; px++) {
                        const double x = left + column * kCell + px + 0.5, y = top + row * kCell + py + 0.5, u = (px + 0.5) / kCell, v = (py + 0.5) / kCell;
                        const double here = lerp(lerp(static_cast<double>(at[0]), static_cast<double>(at[1]), u), lerp(static_cast<double>(at[corners]), static_cast<double>(at[corners + 1]), u), v);
                        const float own = static_cast<float>(here + rises * (0.55 * (noise(x / 11, y / 8, 94) - 0.5) + 0.25 * (noise(x / 4, y / 3.4, 95) - 0.5)));
                        const size_t place = static_cast<size_t>((row * kCell + py) * across + column * kCell + px);
                        fine_[place] = own;
                        if (deep_[place] > 0) last = std::max(last, own);
                    }
                }
                when_.back() -= static_cast<float>(0.4 * rises), last_.back() = last;
            }
        }
    }
    if (slowly) {
        first_ = static_cast<double>(*std::min_element(when_.begin(), when_.end()));
        still_ = static_cast<double>(*std::max_element(last_.begin(), last_.end())) + rises;
    }
    shown_.assign(deep_.size(), kIsThere);
    texture_ = graphics_.add_empty_texture(across, down, false);
    graphics_.fill_texture(texture_, 0, down, shown_.data());
}


bool Pool::follow(double wake) {
    if (!texture_ || wake == wake_) return false;
    if (std::max(wake, wake_) < first_ || std::min(wake, wake_) > still_) return wake_ = wake, false;
    const int across = wide();
    int first = rows_ * kCell, last_row = 0;
    for (int row = 0; row < rows_; row++) {
        for (int column = 0; column < columns_; column++) {
            const double when = static_cast<double>(when_[static_cast<size_t>(row * columns_ + column)]);
            const double before = clamp((wake_ - when) / rises_, 0, 1), now = clamp((wake - when) / rises_, 0, 1);
            if (!fine_.empty()) {
                const double last = static_cast<double>(last_[static_cast<size_t>(row * columns_ + column)]);
                if (wake < when || wake_ > last + rises_) continue;
                bool is_other = false;
                for (int py = 0; py < kCell; py++) {
                    const size_t at = static_cast<size_t>((row * kCell + py) * across + column * kCell);
                    for (size_t px = at; px < at + static_cast<size_t>(kCell); px++) {
                        const double part = clamp((wake - static_cast<double>(fine_[px])) / rises_, 0, 1);
                        const uint32_t deep = kIsThere | static_cast<uint32_t>(std::max(deep_[px] - static_cast<int>(std::lround(255 * (1 - part) * (1 - 0.6 * part))), 0));
                        is_other = is_other || deep != shown_[px], shown_[px] = deep;
                    }
                }
                if (is_other) first = std::min(first, row * kCell), last_row = std::max(last_row, (row + 1) * kCell);
                continue;
            }
            if (before == now) continue;
            // What will be deepest has some first.
            const int lacks = static_cast<int>(std::lround(255 * (1 - now) * (1 - 0.35 * now)));
            for (int py = 0; py < kCell; py++) {
                const size_t at = static_cast<size_t>((row * kCell + py) * across + column * kCell);
                for (size_t px = 0; px < static_cast<size_t>(kCell); px++) shown_[at + px] = kIsThere | static_cast<uint32_t>(std::max(deep_[at + px] - lacks, 0));
            }
            first = std::min(first, row * kCell), last_row = std::max(last_row, (row + 1) * kCell);
        }
    }
    wake_ = wake;
    if (first >= last_row) return false;
    graphics_.fill_texture(texture_, first, last_row - first, &shown_[static_cast<size_t>(first * across)]);
    return true;
}

double Pool::deep_at(double x, double y) const {
    const int px = static_cast<int>(std::floor(x - left_)), py = static_cast<int>(std::floor(y - top_));
    if (!texture_ || px < 0 || py < 0 || px >= wide() || py >= rows_ * kCell) return -kHighest;
    return (shown_[static_cast<size_t>(py * wide() + px)] & 255) / 255.0 * kAll - kHighest;
}

}  // namespace reclaim
