// The waxed canvas from below. The orange binding and three burns belong to Gran's hat in models/hero/hats.py.
#pragma once

#include <algorithm>
#include <cmath>

#include "game/play/ink.h"

namespace reclaim {

inline void under_hat(Ink& ink, double width, double height, Point boots, double turn_to) {
    constexpr unsigned kDark = 0x160f0c;
    constexpr int kAcross = 144;
    const double r = std::min(width / 6, height / 4);
    const double x = clamp(boots.x, r, width - r), y = clamp(boots.y + 0.24 * r, 0.38 * r, height - 0.38 * r);
    ink.block(0, 0, x - r, height, kDark, 1);
    ink.block(x + r, 0, width - x - r, height, kDark, 1);
    // Her feet, what lies on the ground, and nothing further. The lower edge falls out of sight.
    const auto rim = [&](double part) {
        const double a = kPi * part;
        return Point{x - r * std::cos(a), y - r * 0.38 * std::sin(a)};
    };
    std::vector<Point> edge;
    for (int i = 0; i <= kAcross; i++) {
        const Point here = rim(double(i) / kAcross);
        if (i) {
            const Point last = edge.back();
            const double wide = here.x - last.x, deep = y - (here.y + last.y) / 2;
            ink.block(last.x, 0, wide, y - deep, kDark, 1);
            ink.block(last.x, y + deep, wide, height - y - deep, kDark, 1);
            ink.fade(last.x, y + deep, wide, -deep, kDark, 1, false);
        }
        edge.push_back(here);
    }
    ink.pen(edge, r * 0.042, 0x481e0c, 1);
    ink.pen(edge, r * 0.024, 0xe05814, 0.55);
    for (int i = 0; i < kAcross; i += 3)
        ink.pen({edge[i], edge[i + 2]}, r * 0.006, 0xffc477, 0.6);

    // From inside, the three pinholes are on her right. The middle one lies closer to the crown.
    const auto light = [&](double across, double up, double radius) {
        const double a = x + r * (across + 0.04 * std::sin(turn_to)), b = y - r * (up + 0.02 * std::cos(turn_to));
        const double size = radius * r / 7.7;
        const std::vector<Point> slit{{a - size * 0.6, b + size * 0.2}, {a + size * 0.6, b - size * 0.2}};
        ink.pen(slit, 3 * size, 0x322626, 1);
        ink.pen(slit, 1.6 * size, 0xffbe66, 0.8);
        ink.pen(slit, size, 0xfff0c7, 1);
    };
    light(0.44, 0.56, 0.15);
    light(0.67, 0.74, 0.12);
    light(0.88, 0.51, 0.22);
}

}  // namespace reclaim
