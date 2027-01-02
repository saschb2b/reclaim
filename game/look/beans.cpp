#include "game/look/beans.h"

#include <cmath>

#include "game/rules/ditch.h"
#include "view/paint_box.h"
#include "view/solids.h"

namespace reclaim {

using namespace beyond;

namespace {

using Box = PaintBox;
using Paint = Modeller::Paint;
constexpr double kCross = 33, kFoot = 7.5;  // how high two poles meet, and how far their feet stand from the middle

Vector between(const Vector& a, const Vector& b, double part) { return {lerp(a.x, b.x, part), lerp(a.y, b.y, part), lerp(a.z, b.z, part)}; }

// A height map knows no holes, so a few poles would throw the shadow of a wall. They throw none, and the ridge below gets darker as the leaves get thicker.
Paint open_to_light(Box::Colour colour, Matter::Kind matter, double light, double foot = 1) { return painted(colour, matter, light, foot, kLies); }

// Earth that a spade has turned, with clods in it. It is darker in the furrow, and no edge of it is straight.
void add_ridge(const Thing& thing, double grown, bool fine, Modeller& to) {
    const int across = fine ? 12 : 6, along = static_cast<int>(thing.deep / (fine ? 2.6 : 5.5));
    to.lit_surface(across, along, painted(Box::kUmber, Matter::kEarth, 1.0, 1, kLies), false, [&](int column, int row) {
        const double side = 2.0 * column / across - 1, own = hash(thing.x + column, thing.y + row, 741);
        const bool is_end = row == 0 || row == along;
        const double y = thing.deep * row / along + (is_end ? 7.0 * (noise((thing.x + 13 * side) / 5, row, 743) - 0.5) + 3.0 * side * side * (row ? -1 : 1) : 0);
        const double ends = smooth(0, 7, std::min(y, thing.deep - y)), stray = noise((thing.y + y) / 5, thing.x + (side > 0 ? 9 : 0), 742) - 0.5;
        // Two ridges meet in the furrow between them, and only outside of both does the edge stray into the grass.
        const bool is_furrow = (side > 0) == (thing.x < BeanBed::kLeft + BeanBed::kBetween / 2);
        const double ragged = (is_furrow ? (side > 0 ? 1.5 : -1.5) : 5.5 * stray) * smooth(0.5, 1, std::fabs(side));
        const double high = BeanBed::kHigh * ends * (0.12 + 0.88 * (1 - smooth(0.30, 0.86, std::fabs(side)))) * (0.80 + 0.40 * own);
        const double below = 1 - 0.34 * grown * (1 - smooth(0.45, 0.80, std::fabs(side)));
        return Modeller::Lit{{side * thing.wide / 2 + ragged, y, high - 0.15}, (0.66 + 0.50 * (1 - smooth(0.15, 0.80, std::fabs(side)))) * (0.78 + 0.42 * own) * below * (is_furrow ? 1 - 0.25 * smooth(0.6, 1, std::fabs(side)) : 1)};
    });
    // What the spade has not broken up
    for (int i = 0; i < (fine ? 60 : 16); i++) {
        const double side = 1.7 * (hash(thing.x, i, 750) - 0.5), y = thing.deep * (0.05 + 0.9 * hash(thing.x, i, 751)), r = 0.35 + 0.75 * std::pow(hash(thing.x, i, 752), 2);
        const double high = BeanBed::kHigh * 0.9 * (1 - smooth(0.30, 0.86, std::fabs(side))) * smooth(0, 7, std::min(y, thing.deep - y));
        to.ball({side * thing.wide / 2, y, high}, {r * 1.25, r, r * 0.8}, open_to_light(Box::kUmber, Matter::kEarth, 0.66 + 0.40 * hash(thing.x, i, 753)));
    }
}

// A pole as it was cut from a hedge: with its bark on, and not one of them straight
struct Pole {
    Vector foot, top, bend;
    double thick, own;
    Vector at(double part) const {
        const Vector on = between(foot, top, part);
        const double out = std::sin(kPi * part);
        return {on.x + bend.x * out, on.y + bend.y * out, on.z};
    }
};

void add_pole(const Pole& pole, bool is_mended, bool fine, Modeller& to) {
    Paint bark = open_to_light(pole.own < 0.4 ? Box::kDriftDark : pole.own < 0.75 ? Box::kDrift : Box::kUmber, Matter::kWood, 0.92 + 0.2 * pole.own, 0.8);
    bark.fibres = Modeller::kBark, bark.young = 3;
    const int steps = fine ? 7 : 3;
    std::vector<Modeller::Knot> knots;
    const double until = is_mended ? 0.60 : 1;
    for (int i = 0; i <= steps; i++) {
        const double part = until * i / steps;
        knots.push_back({pole.at(part), pole.thick * (1.15 - 0.45 * part)});
    }
    to.rod(knots, bark);
    if (!is_mended) return;
    // It broke, and nobody had another one. A paler stick goes on beside it, with a string around both.
    const Vector from = pole.at(0.42), top = pole.at(1);
    Paint pale = bark;
    pale.column = painted(Box::kPlank, Matter::kWood).column, pale.row = painted(Box::kPlank, Matter::kWood).row;
    to.rod({{{from.x + 1.3, from.y + 0.9, from.z}, pole.thick}, {{top.x + 2.2, top.y + 0.9, top.z}, pole.thick * 0.7}}, pale);
    for (const double part : {0.455, 0.48, 0.505, 0.55, 0.575}) {
        const Vector on = pole.at(part);
        to.rod({{{on.x - 0.9, on.y + 1.1, on.z + 0.2}, 0.30}, {{on.x + 0.9, on.y + 2.0, on.z}, 0.30}, {{on.x + 2.5, on.y + 1.1, on.z - 0.3}, 0.30}}, open_to_light(Box::kRope, Matter::kCloth, 0.95));
    }
}

// Three small leaves on one stalk, as all beans have them. `down` is where its tip hangs.
void add_leaf(const Vector& from, double way, double size, double own, bool fine, Modeller& to) {
    const Box::Colour colour = own < 0.22 ? Box::kLeaf : own < 0.62 ? Box::kLeafGreen : Box::kForest;
    const Paint green = open_to_light(colour, Matter::kLeaves, 0.58 + 0.30 * hash(own, 1, 743));
    const double stalk = 0.7 * size;
    const Vector heart{from.x + std::cos(way) * stalk, from.y + std::sin(way) * stalk, from.z + 0.35 * size};
    for (int leaf = fine ? -1 : 0; leaf <= (fine ? 1 : 0); leaf++) {
        const double turn = way + 1.25 * leaf, long_ = size * (leaf ? 0.88 : 1.05) * (fine ? 1 : 1.9), half = 0.46 * long_, out_x = std::cos(turn), out_y = std::sin(turn);
        to.surface(2, fine ? 3 : 2, green, [&](double across, double along) {
            const double wide = half * std::sin(kPi * std::pow(0.10 + 0.90 * along, 0.72)), side = 2 * across - 1, far = long_ * along;
            // It is folded along its middle, and its tip hangs.
            return Vector{heart.x + out_x * far * 0.85 - out_y * side * wide, heart.y + out_y * far * 0.85 + out_x * side * wide, heart.z - 0.62 * far * along - 0.22 * wide * std::fabs(side)};
        });
    }
}

// It winds up its pole. All beans turn the same way: who looks along the pole from below sees it go round like the hands of a clock.
void add_vine(const Pole& pole, double climbs, double grown, double own, bool fine, Modeller& to) {
    constexpr double kTurn = 6.5, kLeaves = 1.15;
    const double whole = pole.top.z - pole.foot.z;
    const auto around = [&](double z, double far) {
        const double a = own * kTau + z / kTurn * kTau;
        const Vector on = pole.at(clamp(z / whole, 0, 1));
        return Vector{on.x + std::cos(a) * far, on.y - std::sin(a) * far, on.z};
    };
    const int per_turn = fine ? 7 : 4, knots = static_cast<int>(whole / kTurn * per_turn);
    std::vector<Modeller::Knot> stem;
    for (int i = 0; i <= knots; i++) {
        const double z = climbs * i / knots;
        stem.push_back({around(z, pole.thick + 0.42), 0.46 - 0.24 * i / knots});
    }
    to.rod(stem, open_to_light(Box::kLeafGreen, Matter::kLeaves, 0.95));
    for (int i = 0; i * kLeaves < whole - 1; i++) {
        const double z = 1.2 + i * kLeaves, age = climbs - z, dice = hash(pole.own, i, 744);
        if (age < 0 || (i > 1 && dice > (fine ? 0.92 : 0.85))) continue;
        const double size = (i < 2 ? 2.4 : 2.1 + 1.1 * hash(pole.own, i, 745)) * smooth(-1.5, 9, age) * (1 - 0.15 * z / whole), way = i * 2.4 + own * 9 + 0.6 * dice;
        add_leaf(around(z, pole.thick + 0.4), way, size, hash(pole.own, i, 746), fine, to);
        // Red flowers on a stalk of their own, and below them the first beans. They hang on the side that has room.
        const Vector at = around(z, pole.thick + 2.6);
        if (grown > 0.72 && z > 9 && dice < 0.13) {
            constexpr Vector kOpen[] = {{-0.9, 1.6, 0}, {0.8, 1.9, 0.6}, {0.1, 1.2, 2.3}};  // the oldest ones first, and the last one is still a bud
            for (int flower = 0; flower < 3; flower++) {
                const double r = flower == 2 ? 0.34 : 0.62;
                to.ball({at.x + kOpen[flower].x, at.y + kOpen[flower].y, at.z + kOpen[flower].z}, {r * 1.55, r, r * 0.62}, open_to_light(flower == 1 ? Box::kBlush : Box::kCoral, Matter::kCloth, 0.95));
            }
        } else if (grown > 0.94 && z > 7 && z < 24 && dice < 0.27) {
            for (const double side : {-0.5, 0.6}) to.rod({{{at.x + side, at.y + 1.7, at.z}, 0.24}, {{at.x + 1.5 * side, at.y + 2.0, at.z - 2.4}, 0.34}, {{at.x + 1.2 * side, at.y + 1.9, at.z - 4.8 - side}, 0.15}}, open_to_light(Box::kLeafGreen, Matter::kLeaves, 1.35));
        }
    }
}

}  // namespace

void add_beans(const Thing& thing, double grown, bool fine, Modeller& to) {
    if (grown <= 0) return;
    if (thing.deep > 0) return add_ridge(thing, grown, fine, to);
    const int number = static_cast<int>(thing.look);
    for (const int side : {-1, 1}) {
        const double own = hash(thing.x + side, thing.y, 747), two = hash(thing.x + side, thing.y, 748), goes_on = 1.14 + 0.14 * two;
        Pole pole;
        pole.own = own, pole.thick = 0.60 + 0.20 * two;
        pole.foot = {side * (kFoot + own - 0.5), side * 0.7 + 1.4 * (two - 0.5), BeanBed::kHigh - 2.2};
        const Vector meets{-side * 0.5, side * 0.8, kCross};
        pole.top = between(pole.foot, meets, goes_on);
        pole.bend = {2.0 * (own - 0.5), 1.6 * (two - 0.5), 0};
        if (number == BeanBed::kCrooked && side > 0) pole.bend = {4.2, 1.5, 0}, pole.top.x += 1.5;
        add_pole(pole, number == BeanBed::kMended && side > 0, fine, to);
        // Some come up sooner than others.
        const double climbs = (pole.top.z - 2) * clamp((grown * 1.25 - 0.25 * hash(thing.x + side, thing.y, 749)) * 1.02, 0.07, 1);
        add_vine(pole, climbs, grown, two, fine, to);
    }
    // What holds all pairs together is a long pole in their forks, and a string around each fork.
    const double row = BeanBed::kStep;
    Paint bark = open_to_light(Box::kDrift, Matter::kWood, 0.9);
    bark.fibres = Modeller::kBark, bark.young = 3;
    if (!BeanBed::is_first(number)) to.rod({{{0.2, -row - 1.5, kCross + 1.5}, 0.5}, {{-0.3, -row / 2, kCross + 0.9}, 0.55}, {{0.1, 1.5, kCross + 1.5}, 0.6}}, bark);
    for (const double z : {-0.5, 0.4, 1.2}) to.rod({{{-1.2, 1.1, kCross + z}, 0.28}, {{0, 1.8, kCross + z + 0.4}, 0.3}, {{1.2, 1.1, kCross + z - 0.2}, 0.28}}, open_to_light(Box::kRope, Matter::kCloth, 0.95));
}

}  // namespace reclaim
