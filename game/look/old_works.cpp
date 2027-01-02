#include "game/look/old_works.h"

#include <algorithm>
#include <cmath>

#include "game/rules/waterworks.h"
#include "view/paint_box.h"

namespace reclaim {

using namespace beyond;

namespace {

using Box = PaintBox;
using Corners = std::vector<Corner>;
using Paint = Modeller::Paint;

Paint stone(double own, double light = 1) {
    constexpr Box::Colour kTones[] = {Box::kHerStone, Box::kBoulderLight, Box::kBoulderLight, Box::kBoulder, Box::kHerStoneDark};
    return painted(kTones[static_cast<size_t>(own * 4.99)], Matter::kRough, 0.74 * light, 0.95);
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
        // The ground goes over it where it has no depth in the middle of its way.
        if (i > 1 && i + 1 < line_.size() && line_[i].deep <= 0 && line_[i - 1].deep <= 0) bridge_from_ = begins_[i - 1], bridge_to_ = along;
    }
    if (line_.size() < 2) return;
    const double all = begins_.back();
    const auto beside_way = [](const Place& here, double across) { return Point{here.at.x - here.way.y * across, here.at.y + here.way.x * across}; };
    // The kerb on both sides. It has sunk where the ground has closed, some of it is missing, and some has tipped.
    for (const int side : {-1, 1}) {
        for (double on = 9 * hash(side + 2, 1, 521); on < all;) {
            const double left = on, own = hash(left, side, 522), two = hash(left, side, 523), long_ = 12 + 9 * own;
            const Place here = place(left + long_ / 2);
            on += long_;
            const double closed = 1 - smooth(1, 9, here.deep), lost = noise(left / 40, side * 3.0, 524);
            // Right after the bridge the near edge is whole. Without it the bed would look like paving in the sand.
            const bool is_whole = side > 0 && left > bridge_to_ - 4 && here.deep > 8;
            if (here.is_bridge || (!is_whole && (hash(left, side, 525) < 0.10 + 0.45 * closed || lost < (side > 0 ? 0.42 : 0.24)))) continue;
            const double turns = (hash(left, side, 527) - 0.5) * 0.12;
            const Point at = beside_way(here, side * (here.half + kKerb / 2 - 0.5));
            if (beside_steps(at.x, at.y) < kStepsHalf + 0.6 * long_ / 2) continue;
            kerbs_.push_back({at, {here.way.x - here.way.y * turns, here.way.y + here.way.x * turns}, long_ / 2, std::max(is_whole ? 2.2 : -9.0, 2.5 - 1.7 * closed - 0.9 * two - hash(left, side, 526)), two, side});
        }
    }
    // What has fallen into it came out of the far edge, and there its place is empty. It lies near the foot of the wall, a little turned and tipped.
    for (double on = 14; on < all; on += 23) {
        const Place here = place(on + 9 * hash(on, 1, 531));
        if (here.is_bridge || here.deep < 8 || hash(on, 1, 532) < 0.35) continue;
        const double turn = 0.9 * (hash(on, 1, 534) - 0.5), c = std::cos(turn), s = std::sin(turn);
        const Point at = beside_way(here, -here.half + 7 + 9 * hash(on, 1, 533));
        if (beside_steps(at.x, at.y) <= kStepsHalf + 6) continue;
        const Point left = beside_way(here, -here.half - kKerb / 2 + 0.5);
        const auto gap = std::find_if(kerbs_.begin(), kerbs_.end(), [&](const Kerb& one) { return one.side < 0 && length(one.at.x - left.x, one.at.y - left.y) < one.half; });
        const double half = gap == kerbs_.end() ? 6 : std::min(gap->half, 7.5);
        if (gap != kerbs_.end()) kerbs_.erase(gap);
        fallen_.push_back({at, {here.way.x * c - here.way.y * s, here.way.y * c + here.way.x * s}, half, here.deep, hash(on, 1, 535), 0});
    }
}

double OldWorks::deck_order(const Land& land) {
    const auto& line = land.channel.line;
    for (size_t i = 2; i + 1 < line.size(); i++) if (line[i].deep <= 0 && line[i - 1].deep <= 0) return line[i - 1].y - 22;
    return -1;
}

OldWorks::Place OldWorks::place(double along) const {
    size_t i = 0;
    while (i + 2 < begins_.size() && begins_[i + 1] <= along) i++;
    const Channel::Section &a = line_[i], &b = line_[i + 1];
    const double long_ = begins_[i + 1] - begins_[i], part = clamp((along - begins_[i]) / long_, 0, 1);
    return {{lerp(a.x, b.x, part), lerp(a.y, b.y, part)}, {(b.x - a.x) / long_, (b.y - a.y) / long_}, lerp(a.wide, b.wide, part) / 2, lerp(a.deep, b.deep, part), along > bridge_from_ && along < bridge_to_};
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

bool OldWorks::is_stone(double x, double y) const {
    constexpr double kBefore = 2.5;  // A blade right before it would hide its face.
    const auto lies_there = [&](const Kerb& one, double deep) {
        const double dx = x - one.at.x, dy = y - one.at.y;
        return std::fabs(dx * one.way.x + dy * one.way.y) < one.half - 0.6 && std::fabs(dy * one.way.x - dx * one.way.y) < deep + (dy > 0 ? kBefore : 0);
    };
    if (!is_there()) return false;
    if (std::any_of(kerbs_.begin(), kerbs_.end(), [&](const Kerb& one) { return lies_there(one, kKerb / 2); }) || std::any_of(fallen_.begin(), fallen_.end(), [&](const Kerb& one) { return lies_there(one, kFallen); })) return true;
    const Beside here = beside(x, y);  // or on one of the low walls of the bridge
    if (here.out() > -3 && here.out() < kStepsLong && beside_steps(x, y) < kStepsHalf + 1) return true;
    return std::fabs(here.across) < 31 && (std::fabs(here.along - bridge_from_ + 4) < 5 || std::fabs(here.along - bridge_to_ - 5) < 6);
}

OldWorks::Near OldWorks::near_fallen(double x, double y) const {
    Near best;
    for (const Kerb& one : fallen_) {
        const double dx = x - one.at.x, dy = y - one.at.y;
        if (std::fabs(dx) > 24 || std::fabs(dy) > 24) continue;
        const double far = length(std::max(std::fabs(dx * one.way.x + dy * one.way.y) - one.half, 0.0), std::max(std::fabs(dy * one.way.x - dx * one.way.y) - kFallen, 0.0));
        if (far < best.far) best = {far, smooth(0.25, -0.75, dx / (one.half + 3))};
    }
    return best;
}

std::vector<OldWorks::Joint> OldWorks::joints() const {
    std::vector<Joint> all;
    for (const Kerb& kerb : kerbs_) {
        const Point across{-kerb.way.y, kerb.way.x};
        for (const double part : {-0.4, 0.4}) all.push_back({{kerb.at.x + kerb.way.x * (kerb.half + 0.1) + across.x * part * kKerb, kerb.at.y + kerb.way.y * (kerb.half + 0.1) + across.y * part * kKerb}, false});
        // Behind the edge, on the side of the land
        const double out = kerb.side * (kKerb / 2 + (kerb.side * across.y > 0 ? 3.2 : 0.8));
        for (double along = -kerb.half + 2; along < kerb.half; along += 4.5) all.push_back({{kerb.at.x + kerb.way.x * along + across.x * out, kerb.at.y + kerb.way.y * along + across.y * out}, true});
    }
    return all;
}

double OldWorks::water_in(double x, double y) const {
    const Beside here = beside(x, y);
    if (here.along <= 0 || here.along >= begins_.back() || (here.along > bridge_from_ && here.along < bridge_to_)) return -999;
    return std::min(-here.out(), (here.deep - 2) * 3);
}

void OldWorks::pave(GroundPlan& plan, const std::function<double(double, double)>& grown) const {
    const double all = begins_.back();
    const auto lay = [&](const Point& at, const Point& way, double long_, double deep, double own) {
        const Point side{-way.y, way.x};
        GroundPlan::Stone one;
        one.ground = GroundStyle::kDoorstep;
        one.corners = 8;
        one.x = static_cast<float>(at.x - plan.left), one.y = static_cast<float>(at.y - plan.top);
        if (one.x < -20 || one.y < -20 || one.x > static_cast<float>(plan.width() + 20) || one.y > static_cast<float>(plan.height() + 20)) return;
        constexpr double kCorners[8][2] = {{-1, -0.55}, {-0.72, -1}, {0.72, -1}, {1, -0.55}, {1, 0.55}, {0.72, 1}, {-0.72, 1}, {-1, 0.55}};
        const double turn = 0.10 * (own - 0.5);
        for (int i = 0; i < 8; i++) {
            const double a = kCorners[i][0] * long_ / 2 * (0.92 + 0.12 * hash(own * 77, i, 501)), b = kCorners[i][1] * deep / 2 * (0.92 + 0.12 * hash(own * 77, i, 502)), c = a - b * turn, d = b + a * turn;
            one.corner_x[i] = one.x + static_cast<float>(way.x * c + side.x * d), one.corner_y[i] = one.y + static_cast<float>(way.y * c + side.y * d);
        }
        plan.stones.push_back(one);
    };
    // Flat stones lead from the road down into the bed.
    const Line& down = way_into_channel();
    constexpr double kStep = 13;
    double ahead = kStep;
    for (size_t i = 1; i < down.size(); i++) {
        const Point from = down[i - 1], to = down[i];
        const double span = length(to.x - from.x, to.y - from.y);
        const Point way{(to.x - from.x) / span, (to.y - from.y) / span};
        for (; ahead < span; ahead += kStep) {
            const double own = hash(from.x + ahead, 7, 541), beside = 5 * (hash(from.x + ahead, 7, 542) - 0.5);
            lay({from.x + way.x * ahead - way.y * beside, from.y + way.y * ahead + way.x * beside}, way, 9 + 2.5 * own, 9.5, own);
        }
        ahead -= span;
    }
    const auto put = [&](double along, double across, double long_, double deep, double own, bool is_floor) {
        const Place here = place(along);
        const Point at{here.at.x - here.way.y * across, here.at.y + here.way.x * across};
        if (!is_floor && grown(at.x, at.y) > 0.3) return;  // Nobody sees them below what grows there.
        if (!is_floor && std::any_of(down.begin() + 1, down.end(), [&](const Point& to) {
                const Point& from = *(&to - 1);
                const double part = clamp(((at.x - from.x) * (to.x - from.x) + (at.y - from.y) * (to.y - from.y)) / (length(to.x - from.x, to.y - from.y) * length(to.x - from.x, to.y - from.y)), 0, 1);
                return length(at.x - lerp(from.x, to.x, part), at.y - lerp(from.y, to.y, part)) < 15;
            })) return;
        lay(at, here.way, long_, deep, own);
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
            if (!here.is_bridge && left < 0.24 + 0.42 * there) put(along + long_ / 2, across + 2 * (own - 0.5), long_ - 1.2, 10.4, own, is_floor);
            along += long_;
        }
    }
}

void OldWorks::build(PropBuilder& builder, const Rectangle& area, bool fine) const {
    const double all = begins_.back();
    // Everything knows its own place in the order, because it runs aslant.
    const auto holds = [&](const Point& at) { return at.x >= static_cast<double>(area.left) && at.x < static_cast<double>(area.right) && at.y >= static_cast<double>(area.top) && at.y < static_cast<double>(area.bottom); };
    const auto add_in = [&](const ModelSpace& space, const Point& at, double foot, auto&& make) {
        if (!holds(at)) return;
        Corners corners;
        Modeller to(space, fine, corners);
        make(to);
        PropBuilder::Order order;
        order.group = Props::kOnUpper, order.row = builder.row_of(foot), order.y = foot, order.x = at.x;
        builder.add_body(order, corners);
    };
    const auto add = [&](const Point& at, const Point& way, double z, double foot, auto&& make) { add_in(space_at(at, way, z), at, foot, make); };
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
            if (beside_steps(at.x, at.y) < kStepsHalf + 0.6 * long_ / 2) continue;
            add(at, here.way, 0, at.y, [&](Modeller& to) { to.block({-long_ / 2 + 0.25, -7, low}, {long_ / 2 - 0.25, 0.9 * two, low + kHigh - 0.3}, 0.9, stone(two, 0.72 + 0.10 * course), 0); });
        }
    }
    for (const Kerb& kerb : kerbs_) {
        add(kerb.at, kerb.way, 0, kerb.at.y + (kerb.side > 0 ? 4 : 2), [&](Modeller& to) {
            to.tapered({-kerb.half + 0.3, -kKerb / 2, kerb.half - 0.3, kKerb / 2, -3}, {-kerb.half + 0.8, -kKerb / 2 + 0.5, kerb.half - 0.8, kKerb / 2 - 0.5, kerb.high}, 1.1, stone(kerb.own), 0.3);
        });
    }
    // Steps through both edges: two long stones for each, and others along their sides that hold the ground back
    const Line& steps = steps_through_channel();
    for (size_t i = 1; i < steps.size(); i++) {
        constexpr double kTread = 7;
        const Point start = steps[i - 1], end = steps[i];
        const double span = length(end.x - start.x, end.y - start.y);
        const Point ahead{(end.x - start.x) / span, (end.y - start.y) / span}, over{-ahead.y, ahead.x};
        for (double on = kTread / 2; on < span; on += kTread) {
            const Point middle{start.x + ahead.x * on, start.y + ahead.y * on};
            const Beside here = beside(middle.x, middle.y);
            if (here.out() < -3) continue;  // That is the floor.
            const double own = hash(on, static_cast<double>(i), 561), parts = 5 * (own - 0.5);
            for (const bool is_second : {false, true}) {
                const double a = is_second ? parts + 0.3 : -kStepsHalf + 2 * own, b = is_second ? kStepsHalf - 2 * (1 - own) : parts - 0.3, half = (b - a) / 2;
                const Point at{middle.x + over.x * (a + b) / 2, middle.y + over.y * (a + b) / 2};
                add(at, over, land_.height_at(at.x, at.y), at.y - 6, [&](Modeller& to) { to.block({-half, -kTread / 2 + 0.2, -4}, {half, kTread / 2 - 0.2, 0.5 + 0.4 * hash(on, a, 562)}, 0.8, stone(hash(on, b, 563), 0.95), 0); });
            }
        }
        for (const int side : {-1, 1}) {
            for (double on = 4 * hash(static_cast<double>(i), side, 565); on < span;) {
                const double own = hash(on, side, 564), long_ = 11 + 7 * own, middle = on + long_ / 2;
                on += long_;
                const Point at{start.x + ahead.x * middle + over.x * side * (kStepsHalf + 2.5), start.y + ahead.y * middle + over.y * side * (kStepsHalf + 2.5)};
                const double out = beside(at.x, at.y).out();
                if (out < 4 || out > kStepsLong - 5) continue;  // In the bed they would stand alone, and further out the land is as high as the steps.
                add(at, ahead, 0, at.y + 2, [&](Modeller& to) { to.block({-long_ / 2 + 0.2, -3.6, -11}, {long_ / 2 - 0.2, 3.6, 0.3 + 1.3 * own}, 1.1, stone(own, 0.9), 0.2); });
            }
        }
    }
    for (const Kerb& block : fallen_) {
        // A third of it is in the ground. It leans towards the wall that it came from, and one of its ends is lower.
        constexpr double kTall = 7;
        const double leans = 0.16 + 0.16 * block.own, tips = 0.34 * (hash(block.own, 2, 566) - 0.5), a = std::cos(leans), b = std::sin(leans), c = std::cos(tips), d = std::sin(tips);
        const Vector along{block.way.x * c, block.way.y * c, d}, up_across{-block.way.y, block.way.x, 0}, up{-block.way.x * d, -block.way.y * d, c};
        ModelSpace space;
        space.corner = {block.at.x, block.at.y, land_.height_at(block.at.x, block.at.y)}, space.right = along;
        space.down = {up_across.x * a - up.x * b, up_across.y * a - up.y * b, -up.z * b}, space.out = {up_across.x * b + up.x * a, up_across.y * b + up.y * a, up.z * a};
        // No light comes under it. Large rocks have the same soft edge.
        const double wide = std::fabs(block.way.x) * block.half + std::fabs(block.way.y) * kFallen, deep = std::fabs(block.way.y) * block.half + std::fabs(block.way.x) * kFallen;
        if (holds(block.at)) builder.add_foot(builder.row_of(block.at.y + 3), block.at.x, block.at.y, space.corner.z, 1.5 * wide, 1.5 * deep, 110, true);
        add_in(space, block.at, block.at.y + 3, [&](Modeller& to) { to.block({-block.half, -kFallen, -kTall / 3}, {block.half, kFallen, kTall * 2 / 3}, 1.4, stone(block.own, 0.85), 0.3); });
    }

    // The bridge. One sees its face where the channel goes on: an arch, and it is dark below.
    const Place end = place(bridge_to_ + 5), begin = place(bridge_from_ - 4);
    const Point across{end.way.y, -end.way.x};  // from the near bank to the far one
    add(end.at, across, 0, end.at.y + 3, [&](Modeller& to) {
        constexpr double kArch = 17, kTall = 15, kFoot = -kFloor + 1;
        // Its stones, course by course, and in the middle the dark under it
        for (int course = 0; course < 3; course++) {
            for (double from = -25; from < 25;) {
                const double own = hash(from, course, 542), till = std::min(from + 9 + 7 * own, 25.0), low = -kFloor + course * 7.6;
                to.block({from + 0.25, -6, low}, {till - 0.25, 0.5 * own, low + 7.3}, 0.8, stone(own, 0.74 + 0.10 * course), 0);
                from = till;
            }
        }
        constexpr int kParts = 9;
        const auto at = [&](double angle, double far) { return Dot{-std::cos(angle) * kArch * far, kFoot + std::sin(angle) * kTall * far}; };
        for (int i = 0; i < kParts; i++) {
            const double from = kPi * i / kParts, till = kPi * (i + 1) / kParts, own = hash(i, 7, 541);
            const Dot a = at(from, 1), b = at(till, 1), c = at(till, 1.30), d = at(from, 1.30), e = at(from, 0), f = at(till, 0);
            to.surface(1, 1, painted(Box::kIndoors, Matter::kEarth, 0.22), [&](double x, double y) { return Vector{lerp(lerp(a.x, b.x, x), lerp(e.x, f.x, x), y), 0.9, lerp(lerp(a.y, b.y, x), lerp(e.y, f.y, x), y)}; });
            to.surface(1, 1, stone(own, 0.95), [&](double x, double y) { return Vector{lerp(lerp(d.x, c.x, x), lerp(a.x, b.x, x), y), 1.5 + 0.7 * own, lerp(lerp(d.y, c.y, x), lerp(a.y, b.y, x), y)}; });
        }
    });
    // Its road: pale stones from one bank to the other, without a gap. Whoever is below them is behind them.
    const double road = bridge_to_ - bridge_from_ + 8, deck = deck_order(land_);
    const Place middle_of = place((bridge_from_ + bridge_to_) / 2);
    add(middle_of.at, across, 0, deck, [&](Modeller& to) {
        to.block({-31, -road / 2, -2}, {31, road / 2, 0.2}, 0.1, stone(0.5, 0.8), 0);
        constexpr double kRow = 9.5;
        for (int row = 0; row * kRow < road - 2; row++) {
            for (double from = -33; from < 31;) {
                const double own = hash(from, row, 506), till = std::min(from + 11 + 6 * own, 33.0), near = -road / 2 + row * kRow;
                to.block({from + 0.3, near + 0.3, -1}, {till - 0.3, std::min(near + kRow, road / 2) - 0.3, 0.5 + 0.5 * own}, 0.5, stone(own, 1.12), 0);
                from = till;
            }
        }
    });
    // Low stones on both of its sides, so that no cart goes over the edge
    for (const bool is_end : {false, true}) {
        const Place& there = is_end ? end : begin;
        const auto at_of = [&](double middle, double along) { return Point{there.at.x + across.x * middle + there.way.x * along, there.at.y + across.y * middle + there.way.y * along}; };
        for (double far = -30; far < 28;) {
            const double own = hash(far, is_end, 551), long_ = 11 + 6 * own, middle = far + long_ / 2;
            far += long_;
            if (own > 0.86) continue;
            if (!is_end) {  // The edge of the roadway beside them
                const Point flat{at_of(far - long_ / 2, 7)};
                add(flat, across, 0, flat.y - 6, [&](Modeller& to) { to.block({-long_ / 2 + 0.3, -4.5, -2}, {long_ / 2 - 0.3, 4.5, 0.5 + 0.4 * own}, 0.9, stone(own, 0.95), 0); });
            }
            const Point at{there.at.x + across.x * middle, there.at.y + across.y * middle};
            add(at, across, 0, at.y + 3, [&](Modeller& to) { to.block({-long_ / 2 + 0.3, -4, -3}, {long_ / 2 - 0.3, 3.4, 4.6 + 1.6 * own}, 1.3, stone(own), 0.4); });
        }
    }
}

}  // namespace reclaim
