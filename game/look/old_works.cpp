#include "game/look/old_works.h"

#include <algorithm>
#include <cmath>

#include "view/paint_box.h"

namespace reclaim {

using namespace beyond;

namespace {

using Box = PaintBox;
using Corners = std::vector<Corner>;
using Paint = Modeller::Paint;

constexpr double kBridgeFrom = 113, kBridgeTo = 147;

Paint stone(double own, double light = 1) {
    constexpr Box::Colour kTones[] = {Box::kHerStone, Box::kBoulderLight, Box::kBoulderLight, Box::kBoulder, Box::kHerStoneDark};
    return painted(kTones[static_cast<size_t>(own * 4.99)], Matter::kRough, light, 0.70);
}

// Its x goes along the channel, its y across it, towards the viewer.
ModelSpace space_at(const Point& at, const Point& way, double z = 0) {
    ModelSpace space;
    space.corner = {at.x, at.y, z}, space.right = {way.x, way.y, 0}, space.down = {-way.y, way.x, 0}, space.out = {0, 0, 1};
    return space;
}

}  // namespace

OldWorks::OldWorks(const Land& land) : land_(land), line_(land.channel.line) {
    double along = 0;
    for (size_t i = 0; i < line_.size(); i++) {
        if (i) along += length(line_[i].x - line_[i - 1].x, line_[i].y - line_[i - 1].y);
        begins_.push_back(along);
    }
}

OldWorks::Place OldWorks::place(double along) const {
    size_t i = 0;
    while (i + 2 < begins_.size() && begins_[i + 1] <= along) i++;
    const Channel::Section &a = line_[i], &b = line_[i + 1];
    const double long_ = begins_[i + 1] - begins_[i], part = clamp((along - begins_[i]) / long_, 0, 1);
    return {{lerp(a.x, b.x, part), lerp(a.y, b.y, part)}, {(b.x - a.x) / long_, (b.y - a.y) / long_}, lerp(a.wide, b.wide, part) / 2, lerp(a.deep, b.deep, part), along > kBridgeFrom && along < kBridgeTo};
}

OldWorks::Beside OldWorks::beside(double x, double y) const {
    Beside best;
    for (size_t i = 0; i + 1 < line_.size(); i++) {
        const Channel::Section &a = line_[i], &b = line_[i + 1];
        const double long_ = begins_[i + 1] - begins_[i], dx = (b.x - a.x) / long_, dy = (b.y - a.y) / long_, along = clamp((x - a.x) * dx + (y - a.y) * dy, 0, long_);
        const double far = length(x - a.x - dx * along, y - a.y - dy * along);
        if (far >= std::fabs(best.across)) continue;
        const double side = (y - a.y) * dx - (x - a.x) * dy;
        best = {begins_[i] + along, side < 0 ? -far : far, lerp(a.wide, b.wide, along / long_) / 2, lerp(a.deep, b.deep, along / long_)};
    }
    return best;
}

void OldWorks::pave(GroundPlan& plan) const {
    const double all = begins_.back();
    const auto put = [&](double along, double across, double long_, double deep, double own) {
        const Place here = place(along);
        const Point side{-here.way.y, here.way.x};
        GroundPlan::Stone one;
        one.ground = GroundStyle::kSunken;
        one.corners = 8;
        one.x = static_cast<float>(here.at.x + side.x * across - plan.left), one.y = static_cast<float>(here.at.y + side.y * across - plan.top);
        if (one.x < -20 || one.y < -20 || one.x > static_cast<float>(plan.width() + 20) || one.y > static_cast<float>(plan.height() + 20)) return;
        constexpr double kCorners[8][2] = {{-1, -0.55}, {-0.72, -1}, {0.72, -1}, {1, -0.55}, {1, 0.55}, {0.72, 1}, {-0.72, 1}, {-1, 0.55}};
        const double turn = 0.10 * (own - 0.5);
        for (int i = 0; i < 8; i++) {
            const double a = kCorners[i][0] * long_ / 2 * (0.92 + 0.12 * hash(own * 77, i, 501)), b = kCorners[i][1] * deep / 2 * (0.92 + 0.12 * hash(own * 77, i, 502)), c = a - b * turn, d = b + a * turn;
            one.corner_x[i] = one.x + static_cast<float>(here.way.x * c + side.x * d), one.corner_y[i] = one.y + static_cast<float>(here.way.y * c + side.y * d);
        }
        plan.stones.push_back(one);
    };
    // The floor of it, and a strip beside it where somebody once walked along to look after it
    for (int row = 0; row < 7; row++) {
        const bool is_floor = row < 4;
        const double across = is_floor ? -18 + 12.0 * row : row == 4 ? 39 : row == 5 ? 49 : -40;
        for (double along = 8 * hash(row, 3, 503); along < all;) {
            const double own = hash(along, row, 504), long_ = 11 + 8 * own;
            const Place here = place(along + long_ / 2);
            const double there = is_floor ? smooth(12, 22, here.deep) : 0.75;
            const double left = noise((along + 31 * row) / 26, row * 0.7, 505);
            if (!here.is_bridge && left < 0.24 + 0.42 * there) put(along + long_ / 2, across + 2 * (own - 0.5), long_ - 1.2, 10.4, own);
            along += long_;
        }
    }
    // The bridge: five rows from one bank to the other
    for (int row = 0; row < 3; row++) {
        for (double across = -34; across < 34;) {
            const double own = hash(across, row, 506), deep = 10 + 5 * own;
            if (own < 0.80) put(kBridgeFrom + 7 + 10.5 * row, across + deep / 2, 9.8, deep - 1.2, own);
            across += deep;
        }
    }
}

void OldWorks::build(PropBuilder& builder, const Rectangle& area, bool fine) const {
    const double all = begins_.back();
    // Everything knows its own place in the order, because it runs aslant.
    const auto add = [&](const Point& at, const Point& way, double z, double foot, auto&& make) {
        if (at.x < static_cast<double>(area.left) || at.x >= static_cast<double>(area.right) || at.y < static_cast<double>(area.top) || at.y >= static_cast<double>(area.bottom)) return;
        Corners corners;
        Modeller to(space_at(at, way, z), fine, corners);
        make(to);
        PropBuilder::Order order;
        order.group = Props::kOnUpper, order.row = builder.row_of(foot), order.y = foot, order.x = at.x;
        builder.add_body(order, corners);
    };
    const auto beside_way = [&](const Place& here, double across) { return Point{here.at.x - here.way.y * across, here.at.y + here.way.x * across}; };

    // The wall that one sees: three courses of cut stone below the kerb
    constexpr double kHigh = 7.4;
    for (int course = 0; course < 3; course++) {
        const double low = -kFloor + course * kHigh;
        for (double along = 5 * hash(course, 1, 511); along < all;) {
            const double own = hash(along, course, 512), two = hash(along, course, 513), long_ = 9 + 8 * own;
            const Place here = place(along + long_ / 2);
            const double left = along;
            along += long_;
            if (here.is_bridge || low + kHigh < -here.deep + 1.5 || hash(left, course, 514) < 0.07) continue;
            const Point at = beside_way(here, -here.half);
            add(at, here.way, 0, at.y, [&](Modeller& to) { to.block({-long_ / 2 + 0.25, -7, low}, {long_ / 2 - 0.25, 0.9 * two, low + kHigh - 0.3}, 0.9, stone(two, 0.72 + 0.10 * course), 0); });
        }
    }
    // The kerb on both sides. It has sunk where the ground has closed, some of it is missing, and some has tipped.
    for (const int side : {-1, 1}) {
        for (double along = 9 * hash(side + 2, 1, 521); along < all;) {
            const double own = hash(along, side, 522), two = hash(along, side, 523), long_ = 12 + 9 * own;
            const Place here = place(along + long_ / 2);
            const double left = along;
            along += long_;
            if (here.is_bridge) continue;
            const double closed = 1 - smooth(1, 9, here.deep), lost = noise(left / 40, side * 3.0, 524);
            if (hash(left, side, 525) < 0.10 + 0.45 * closed || lost < 0.20) continue;
            const Point at = beside_way(here, side * (here.half + kKerb / 2 - 0.5));
            const double z = 3.4 - 3.0 * closed - 1.2 * two, tips = (hash(left, side, 526) - 0.5) * 0.10, turns = (hash(left, side, 527) - 0.5) * 0.12;
            const Point way{here.way.x - here.way.y * turns, here.way.y + here.way.x * turns};
            add(at, way, land_.height_at(at.x, at.y) < -2 ? 0 : 0, at.y + (side > 0 ? 4 : 2), [&](Modeller& to) {
                to.tapered({-long_ / 2 + 0.3, -kKerb / 2, long_ / 2 - 0.3, kKerb / 2, -3}, {-long_ / 2 + 0.8, -kKerb / 2 + 0.5, long_ / 2 - 0.8, kKerb / 2 - 0.5, z + tips * 10}, 1.1, stone(two), 0.3);
            });
        }
    }
    // What has fallen into it
    for (double along = 14; along < all; along += 23) {
        const Place here = place(along + 9 * hash(along, 1, 531));
        if (here.is_bridge || here.deep < 8 || hash(along, 1, 532) < 0.35) continue;
        const Point at = beside_way(here, -here.half + 5 + 14 * hash(along, 1, 533));
        const double turn = kTau * hash(along, 1, 534), own = hash(along, 1, 535);
        add(at, {std::cos(turn), std::sin(turn)}, -here.deep, at.y + 3, [&](Modeller& to) { to.block({-6, -4, -1.5}, {5, 4, 3 + 2 * own}, 1.2, stone(own, 0.8), 0.3); });
    }

    // The bridge. One sees its face where the channel goes on: an arch, and it is dark below.
    const Place end = place(kBridgeTo + 1), begin = place(kBridgeFrom - 1);
    const Point across{end.way.y, -end.way.x};  // from the near bank to the far one
    add(end.at, across, 0, end.at.y + 16, [&](Modeller& to) {
        to.block({-24, -5, -kFloor}, {24, 0, -2}, 0.5, painted(Box::kIndoors, Matter::kEarth, 0.30));
        constexpr int kParts = 9;
        const auto at = [&](double angle, double far) { return Dot{-std::cos(angle) * 17 * far, -kFloor + 3 + std::sin(angle) * 14 * far}; };
        for (int i = 0; i < kParts; i++) {
            const double from = kPi * i / kParts, till = kPi * (i + 1) / kParts, own = hash(i, 7, 541);
            const Dot a = at(from, 1), b = at(till, 1), c = at(till, 1.42), d = at(from, 1.42);
            to.surface(1, 1, stone(own, 0.9), [&](double x, double y) { return Vector{lerp(lerp(d.x, c.x, x), lerp(a.x, b.x, x), y), 1.6 + 0.6 * own, lerp(lerp(d.y, c.y, x), lerp(a.y, b.y, x), y)}; });
        }
    });
    // Low stones on both of its sides, so that no cart goes over the edge
    for (const bool is_end : {false, true}) {
        const Place& there = is_end ? end : begin;
        for (double far = -30; far < 28;) {
            const double own = hash(far, is_end, 551), long_ = 11 + 6 * own, middle = far + long_ / 2;
            far += long_;
            if (own > 0.86) continue;
            const Point at{there.at.x + across.x * middle, there.at.y + across.y * middle};
            add(at, across, 0, at.y + 3, [&](Modeller& to) { to.block({-long_ / 2 + 0.3, -4, -3}, {long_ / 2 - 0.3, 3.4, 4.6 + 1.6 * own}, 1.3, stone(own), 0.4); });
        }
    }
}

}  // namespace reclaim
