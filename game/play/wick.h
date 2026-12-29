// A draught bends the flame. It grows as the land comes in.
#pragma once

#include <cmath>

#include "draw/drawing.h"

namespace reclaim {

inline void wick(beyond::Drawing& draw, double x, double y, double scale, double seconds, double done) {
    draw.clear(0x261c19);
    draw.set_circle_precision(64);
    const double lean = 0.21 + 0.12 * std::sin(seconds * 3.7) + 0.07 * std::sin(seconds * 6.1);
    const double high = (30 + done * 20 + 2 * std::sin(seconds * 7)) * scale;
    draw.set_colour(0x2466ff);
    draw.set_alpha(0.018);
    for (int i = 1; i <= 42; i++) draw.circle(x, y - high * 0.38, high * (0.25 + 0.072 * i), false);
    draw.set_alpha(1);
    draw.set_colour(0x475db2);
    draw.ellipse(x - 1.6 * scale, y - 5 * scale, x + 1.6 * scale, y + 10 * scale, false);
    const auto flame = [&](double h, double wide, int colour) {
        draw.set_colour(colour);
        for (int i = 0; i < 80; i++) {
            const double t = i / 80.0;
            const double r = wide * std::sqrt(t) * (1 - t);
            const double cx = x + lean * high * t * t * h;
            const double cy = y - high * t * h;
            draw.ellipse(cx - r, cy - scale, cx + r, cy + scale, false);
        }
    };
    flame(1, scale * 22, 0x2359f8);
    flame(0.72, scale * 16, 0x3daeff);
    flame(0.49, scale * 11, 0xbfefff);
}

}  // namespace reclaim
