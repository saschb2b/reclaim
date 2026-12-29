#include "game/play/loading.h"

#include <algorithm>
#include <cmath>

namespace reclaim {
namespace {

struct Tip {
    double x, y, radius;
};

// The distance to a short stroke gives a soft edge without a graphics device.
void stroke(beyond::Pixels& patch, Tip a, Tip b, unsigned colour, double opacity) {
    const double dx = b.x - a.x, dy = b.y - a.y, square = dx * dx + dy * dy;
    const double margin = 1 + std::max(a.radius, b.radius);
    const int left = std::max(0, int(std::min(a.x, b.x) - margin)), right = std::min(patch.width - 1, int(std::max(a.x, b.x) + margin));
    const int top = std::max(0, int(std::min(a.y, b.y) - margin)), bottom = std::min(patch.height - 1, int(std::max(a.y, b.y) + margin));
    for (int y = top; y <= bottom; y++) for (int x = left; x <= right; x++) {
        const double t = std::clamp(((x - a.x) * dx + (y - a.y) * dy) / std::max(0.001, square), 0., 1.);
        const double u = x - a.x - t * dx, v = y - a.y - t * dy;
        const double cover = std::clamp(a.radius + t * (b.radius - a.radius) + 0.5 - std::sqrt(u * u + v * v), 0., 1.);
        if (cover <= 0) continue;
        auto* pixel = patch.rgba.data() + 4 * (y * patch.width + x);
        for (int c = 0; c < 3; c++) {
            const double ink = (colour >> (16 - 8 * c)) & 255;
            pixel[c] = static_cast<uint8_t>(std::round(pixel[c] + (ink - pixel[c]) * opacity * cover));
        }
    }
}

}  // namespace

void grass(beyond::Pixels& patch, double seconds) {
    // One long breath passes from left to right. Short blades yield less than loaded stems.
    const auto breeze = [&](double x) {
        const double t = seconds - x * 0.006;
        const double wave = 0.5 + 0.5 * std::sin(t * 2.15);
        return 0.12 + 0.75 * wave * wave + 0.07 * std::sin(5.1 * t + 0.3) + 0.05 * std::sin(8 * t);
    };
    const auto blade = [&](double x, double height, double lean, unsigned colour, bool head) {
        const double push = breeze(x) * height * 0.53, foot = 97 - std::abs(x - 124) * 0.07;
        const auto tip = [&](double t) {
            const double bend = push * t * t;
            return Tip{x + t * lean + bend, foot - height * t + 0.35 * bend * t,
                       head ? 0.72 - t * 0.33 : 1.65 * (1 - t * t)};
        };
        Tip last = tip(0);
        for (int i = 1; i <= 16; i++) {
            const Tip to = tip(i / 16.);
            stroke(patch, last, to, colour, std::min(1., i / 5.));
            last = to;
        }
        if (!head) return;
        // The seeds grow in pairs on either side of the bending tip.
        for (int i = 0; i < 9; i++) {
            const double t = 0.73 + i * 0.031;
            Tip a = tip(t), b = tip(t + 0.105);
            const double side = i % 2 ? 1 : -1;
            const double spread = 3.2 - 0.22 * i;
            b.x += side * spread;
            b.y += side * spread * push / height;
            a.radius = 1.3 - i * 0.055;
            b.radius = 0.12;
            stroke(patch, a, b, i % 2 ? 0xffda88 : 0xe9a755, 0.98);
        }
    };
    for (int i = 0; i < 26; i++) {
        const double x = 81 + i * 3.3;
        const double height = (14 + (i * 13 % 25)) * (1 - std::abs(x - 123) / 78);
        blade(x, height, std::sin(i * 5.) * 10, i % 2 ? 0x80552f : 0xb28347, false);
    }
    blade(103, 53, -12, 0xcd9e56, true);
    blade(121, 71, -4, 0xf0c579, true);
    blade(141, 54, 7, 0xe4b662, true);
    for (int i = 0; i < 15; i++)
        blade(86 + 5.2 * i, 9 + (i * 19 % 20), std::sin(i * 3.9) * 12, i % 3 ? 0xbc8546 : 0xd7ac61, false);
}

}  // namespace reclaim
