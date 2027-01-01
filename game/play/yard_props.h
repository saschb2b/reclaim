// Stand-ins for the props in the first two games. The painted straw follows the ground a broom can clear.
#pragma once
#include "game/rules/bench.h"
#include "game/look/land_view.h"
#include "draw/drawing.h"

namespace reclaim {
struct YardProps {
    beyond::Drawing& draw;
    LandView& view;
    int width, height;
    double scale;

    Point project(double x, double y) const {
        const auto p = view.seen(x + Bench::kSeat.x, y + Bench::kSeat.y);
        return {p.x * width, p.y * height};
    }
    void oval(double x, double y, double a, double b, unsigned c, double alpha = 1) {
        draw.set_colour(static_cast<int>(((c & 255) << 16) | (c & 0xff00) | (c >> 16)));
        draw.set_alpha(alpha);
        const Point p = project(x, y);
        draw.ellipse(p.x - scale * a, p.y - scale * b, p.x + scale * a, p.y + scale * b, false);
        draw.set_alpha(1);
    }
    void line(double x, double y, double u, double v, double thick, unsigned colour) {
        draw.set_colour(static_cast<int>(((colour & 255) << 16) | (colour & 0xff00) | (colour >> 16)));
        const Point a = project(x, y), b = project(u, v);
        draw.pen({float(a.x), float(a.y), float(b.x), float(b.y)}, 0, 0, 1, 1, thick * scale);
    }
    void ground(const Land& land, const Hero* girl = nullptr) {
        draw.set_alpha(0.65);
        for (size_t i = 0; i < land.cells(); i++) {
            if (land.ground[i] != Ground::kStraw) continue;
            const Point p = land.middle(static_cast<int>(i));
            for (int s = 0; s < 6; s++) {
                const double u = p.x - Bench::kSeat.x - 4 + hash(p.x, p.y, s) * 8;
                const double v = p.y - Bench::kSeat.y - 4 + hash(p.y, p.x, s) * 8;
                if (std::abs(u) < 20 && v > -20 && v < 1) continue;  // the top of the bench
                if (girl && std::abs(u + Bench::kSeat.x - girl->x) < 10 && v + Bench::kSeat.y < girl->y && v + Bench::kSeat.y > girl->y - 21) continue;
                if (u > -6 && u < 185 && v < -24) continue;
                line(u - 2, v, u + 2, v + 3 - 6 * hash(s, p.x), 0.7, s % 2 ? 0xffdd85 : 0xe7b344);
            }
        }
        draw.set_alpha(1);
        // Split logs beside the way home, and two posts where the path enters the yard.
        for (int j = 0; j < 5; j++) for (int n = 0; n < 2; n++) {
            const double x = Bench::kWood.x - Bench::kSeat.x - 16 + j * 8;
            const double y = Bench::kWood.y - Bench::kSeat.y - n * 6;
            line(x, y - 10, x, y + 9, 8, 0x502e20);
            line(x, y - 10, x, y + 9, 6, 0x91603c);
            oval(x, y + 9, 3.5, 3, 0xd79c5d);
            oval(x, y + 9, 2, 1.7, 0xae6d3e);
        }
        for (double y : {18., 74.}) {
            line(498, y, 498, y - 22, 6, 0x543d2f);
            oval(498, y - 22, 3, 2, 0xd5a060);
        }
    }
    void draw_hat(double x, double y) {
        oval(x, y - 13, 10, 5, 0x724422);
        oval(x, y - 14, 10, 4.5, 0xe6a24c);
        oval(x, y - 16, 6, 4, 0x91482d);
        oval(x, y - 18, 5.7, 4.2, 0xffc56b);
    }

    void show(const Rules& g, double drift) {
        ground(g.land, &g.hero);
        const double wind = std::cos(g.wind.a) * g.wind.strong;
        for (int i = 0; i < 50; i++) {
            const double t = std::fmod(drift + 13. * i + 64000., 560.);
            const double y = 18 + hash(i, 7) * 70 + 3 * std::abs(wind) * std::sin(t / 7);
            line(t - 62, y, t - 59, y + std::sin(t / 4), 0.55, 0xffdf8a);
        }
        const auto& hat = g.hat;
        auto at = view.seen(hat.at.x, hat.at.y, hat.height);
        const double x = at.x * width + (hat.wearer == State::Hat::kGran ? 6 * scale : 0), y = at.y * height;
        const auto ring = [&](double above, double a, double b, int colour) {
            draw.set_colour(colour);
            const double centre = y - above * scale;
            draw.ellipse(x - a * scale, centre - b * scale, x + a * scale, centre + b * scale, false);
        };
        ring(0, 12, 6, 0x224472);
        ring(1, 12, 6, 0x4ca2e6);
        ring(3, 7, 5, 0x2d4891);
        ring(5, 7, 5, 0x6bc5ff);
    }
};
}  // namespace reclaim
