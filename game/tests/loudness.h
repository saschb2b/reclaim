// How loud a recording is to an ear, for the tests of what one hears.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#include "game/sound/tape.h"

namespace reclaim {

// As loud as it is to an ear, in LUFS, every hundredth of a second and over the time before it, usually 0.4 s (ITU-R BS.1770, the numbers for 48 kHz).
inline std::vector<double> loudness(const Tape& tape, size_t from, double over = 0.4) {
    struct Pass { double b0, b1, b2, a1, a2, x1 = 0, x2 = 0, y1 = 0, y2 = 0;
        double step(double x) { const double y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2; x2 = x1, x1 = x, y2 = y1, y1 = y; return y; } };
    std::array<std::array<Pass, 2>, 2> ears;
    for (auto& ear : ears) ear = {Pass{1.53512485958697, -2.69169619938640, 1.19839281085285, -1.69065929318241, 0.73248077421585}, Pass{1, -2, 1, -1.99004745483398, 0.99007225036621}};
    constexpr size_t kPart = Tape::kSpeed / 100;
    const size_t kParts = static_cast<size_t>(over * 100 + 0.5);
    std::vector<double> parts, to;
    const auto& all = tape.samples();
    for (size_t i = 0; i + 1 < all.size(); i += 2) {
        if (i / 2 % kPart == 0) parts.push_back(0);
        for (const size_t side : {size_t{0}, size_t{1}}) parts.back() += std::pow(ears[side][1].step(ears[side][0].step(all[i + side] / 32768.0)), 2) / kPart;
    }
    for (size_t p = std::max(from / kPart, kParts); p <= parts.size(); p++) {
        double sum = 0;
        for (size_t k = p - kParts; k < p; k++) sum += parts[k] / static_cast<double>(kParts);
        to.push_back(-0.691 + 10 * std::log10(sum + 1e-12));
    }
    return to;
}
inline double most(const std::vector<double>& of) { return *std::max_element(of.begin(), of.end()); }

}  // namespace reclaim
