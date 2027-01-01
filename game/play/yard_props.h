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

    // A heel, a sole and the light edge of a dent. The left foot turns out.
    void print(double x, double y, double a, bool deep) {
        const auto colour = deep ? 0x39211aU : 0x63442eU;
        const double u = 2.3 * std::cos(a), v = 2.3 * std::sin(a);
        oval(x + u, y + v + 1, 2.5, 1.9, 0xf1cd92, 0.6);
        oval(x + u, y + v, 2.5, 1.9, colour, 0.9);
        oval(x - u, y - v + 1, 1.8, 1.4, 0xf1cd92, 0.6);
        oval(x - u, y - v, 1.8, 1.4, colour, 0.85);
    }
    void leaves(const Rules& g) {
        if (!g.broom) {
            line(18, 14, 24, -4, 1.2, 0x6a4621);
            for (int i = -3; i <= 3; i++) line(18, 12, 16 + i, 19, 1.1, 0xdaad5d);
        }
        if (g.indoors.much > 0.6 && !g.knife) line(163, -81, 163, -68, 1.8, 0xc3bdb3);
        if (g.gate < 1) {
            const double a = g.gate * 0.5 * kPi;
            line(498, 12, 498 + 56 * std::sin(a), 12 + 56 * std::cos(a), 3, 0x68422b);
        }
        // A step only shows after the covering heap has scattered.
        const auto open = [&](double x) {
            for (const auto& heap : g.swept) if (heap.gone < 0.18 && std::abs(heap.x - x) <= 12) return false;
            return std::abs(g.hero.x - x) > 8 || g.hero.y < 240 || g.hero.y > 283;
        };
        for (const auto& mark : g.prints) if (open(mark.foot.x))
            print(mark.foot.x - 250, mark.foot.y - 250, kPi + (mark.left ? 0.48 : 0), true);
        for (int i = 0; i < 10; ++i) {
            const double x = 142 - i * Hero::kCycle / 2;
            if (!open(x + 250)) continue;
            const bool alone = std::any_of(g.prints.begin(), g.prints.end(), [&](const State::Print& mark) {
                return std::abs(mark.foot.x - x - 250) < 11;
            });
            if (!alone) print(x, i % 2 ? -3 : 3, kPi + (i % 2 ? 0.48 : 0), false);
            if (i % 2) oval(x, -8, 1.5, 1.4, 0x4a2e20);
            const double y = 18 - 0.16 * x;
            print(x, y + (i % 2 ? 2 : -2), i % 2 ? -0.5 : 0, false);
            print(x, y + (i % 2 ? 12 : 8), -0.16, false);
        }
    }

    void bed(const Rules& g) {
        // Follow the lower brook upstream, past the long stride to the post.
        const auto visible = [&](double x, double y) {
            return std::abs(g.hero.x - x) > 8 || g.hero.y < y - 3 || g.hero.y > y + 26;
        };
        const auto hoof = [&](double x, double y) {
            if (!visible(x, y)) return;
            for (double d : {-1., 1.}) oval(x - 250 + d, y - 250, 0.8, 2.2, 0x452a1e);
        };
        for (int i = 0; i < 16; ++i) {
            const double y = 1154 - i * 18;
            const double x = y > 1060 ? 420 - (y - 1060) * 0.2 : y > 960 ? 420 + (1060 - y) * 0.6 : 480 + (960 - y) * 0.2;
            const double step = x + (i % 2 ? 4 : -4);
            if (visible(step, y)) print(step - 250, y - 250, 1.85 + (i % 2 ? 0.45 : 0), i >= 5 && i < 10);
            if (i < 5) hoof(x + 14, y), hoof(x + 19, y - 5);
        }
        for (int i = 0; i < 12; ++i) hoof(509 + 16 * std::cos(i * 0.46), 935 + 20 * std::sin(i * 0.46));
        if (visible(476, 976)) {
            line(213, 740, 226, 726, 3, 0x65402d);
            oval(226, 726, 8, 6, 0x604232, 0.75);
        }
        for (double x : {478., 486.}) {
            hoof(x, 897), hoof(x, 907);
            line(x - 250, 640, x - 254, 629, 3, 0x56372a);
        }
        line(206, 625, 206, 603, 5, 0x76685a);
        oval(206, 603, 2.7, 1.7, 0xbeb3a4);
        line(206, 610, 218, 617, 1.5, 0xd5be8d);
    }

    void show(const Rules& g, double drift) {
        if (g.opening == State::kRiver) return bed(g);
        ground(g.land, &g.hero);
        if (g.autumn) leaves(g);
        const double wind = std::cos(g.wind.a) * g.wind.strong;
        for (int i = 0; !g.autumn && i < 50; i++) {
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
