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

// Earth that a spade has turned, with clods in it. It is darker in the furrow and where it is still damp.
void add_ridge(const Thing& thing, bool fine, Modeller& to) {
    const int across = fine ? 12 : 6, along = static_cast<int>(thing.deep / (fine ? 2.6 : 5.5));
    to.lit_surface(across, along, painted(Box::kUmber, Matter::kEarth, 1.0, 1, kLies), false, [&](int column, int row) {
        const double side = 2.0 * column / across - 1, y = thing.deep * row / along, own = hash(thing.x + column, thing.y + row, 741);
        const double ends = smooth(0, 5, std::min(y, thing.deep - y)), ragged = 1.6 * (noise((thing.y + y) / 6, thing.x + side, 742) - 0.5);
        const double high = BeanBed::kHigh * ends * (0.12 + 0.88 * (1 - smooth(0.30, 0.86, std::fabs(side)))) * (0.80 + 0.40 * own);
        return Modeller::Lit{{side * (thing.wide / 2 + ragged), y, high - 0.15}, (0.64 + 0.36 * (1 - smooth(0.35, 0.95, std::fabs(side)))) * (0.82 + 0.34 * own)};
    });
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
    Paint bark = painted(pole.own < 0.4 ? Box::kDriftDark : pole.own < 0.75 ? Box::kDrift : Box::kUmber, Matter::kWood, 0.92 + 0.2 * pole.own, 0.8);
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
        to.rod({{{on.x - 0.9, on.y + 1.1, on.z + 0.2}, 0.42}, {{on.x + 0.9, on.y + 2.0, on.z}, 0.42}, {{on.x + 2.5, on.y + 1.1, on.z - 0.3}, 0.42}}, painted(Box::kRope, Matter::kCloth, 1.05, 1));
    }
}

// Three small leaves on one stalk, as all beans have them. `down` is where its tip hangs.
void add_leaf(const Vector& from, double way, double size, double own, bool fine, Modeller& to) {
    const Box::Colour colour = own < 0.35 ? Box::kLeaf : own < 0.75 ? Box::kLeafGreen : Box::kForest;
    const Paint green = painted(colour, Matter::kLeaves, 0.95 + 0.35 * hash(own, 1, 743), 1);
    const double stalk = 0.7 * size;
    const Vector heart{from.x + std::cos(way) * stalk, from.y + std::sin(way) * stalk, from.z + 0.35 * size};
    for (int leaf = fine ? -1 : 0; leaf <= (fine ? 1 : 0); leaf++) {
        const double turn = way + 1.25 * leaf, long_ = size * (leaf ? 0.88 : 1.05) * (fine ? 1 : 1.5), half = 0.46 * long_, out_x = std::cos(turn), out_y = std::sin(turn);
        to.surface(2, fine ? 3 : 2, green, [&](double across, double along) {
            const double wide = half * std::sin(kPi * std::pow(0.10 + 0.90 * along, 0.72)), side = 2 * across - 1, far = long_ * along;
            // It is folded along its middle, and its tip hangs.
            return Vector{heart.x + out_x * far * 0.85 - out_y * side * wide, heart.y + out_y * far * 0.85 + out_x * side * wide, heart.z - 0.62 * far * along - 0.22 * wide * std::fabs(side)};
        });
    }
}

// It winds up its pole. All beans turn the same way: who looks along the pole from below sees it go round like the hands of a clock.
void add_vine(const Pole& pole, double climbs, double grown, double own, bool fine, Modeller& to) {
    constexpr double kTurn = 6.5, kLeaves = 1.75;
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
    to.rod(stem, painted(Box::kLeafGreen, Matter::kLeaves, 1.15, 1));
    for (int i = 0; i * kLeaves < whole - 1; i++) {
        const double z = 1.2 + i * kLeaves, age = climbs - z, dice = hash(pole.own, i, 744);
        if (age < 0 || (i > 1 && dice > (fine ? 0.92 : 0.6))) continue;
        const double size = (i < 2 ? 2.4 : 2.6 + 1.5 * hash(pole.own, i, 745)) * smooth(-1.5, 9, age) * (1 - 0.25 * z / whole), way = i * 2.4 + own * 9 + 0.6 * dice;
        add_leaf(around(z, pole.thick + 0.4), way, size, hash(pole.own, i, 746), fine, to);
        // Red flowers on a stalk of their own, and below them the first beans. They hang on the side that has room.
        const Vector at = around(z, pole.thick + 2.6);
        if (grown > 0.72 && z > 9 && dice < 0.20) {
            for (int flower = 0; flower < 3; flower++) to.ball({at.x + 0.7 * flower - 0.6, at.y + 1.6, at.z + 1.1 * flower}, {0.72, 0.62, 0.62}, painted(flower == 1 ? Box::kCoral : Box::kScarlet, Matter::kLeaves, 1.15, 1));
        } else if (grown > 0.94 && z > 7 && z < 24 && dice < 0.34) {
            for (const double side : {-0.5, 0.6}) to.rod({{{at.x + side, at.y + 1.7, at.z}, 0.34}, {{at.x + 1.5 * side, at.y + 2.0, at.z - 2.4}, 0.46}, {{at.x + 1.2 * side, at.y + 1.9, at.z - 4.8 - side}, 0.2}}, painted(Box::kLeafLight, Matter::kLeaves, 1.0, 1));
        }
    }
}

}  // namespace

void add_beans(const Thing& thing, double grown, bool fine, Modeller& to) {
    if (grown <= 0) return;
    if (thing.deep > 0) return add_ridge(thing, fine, to);
    const int number = static_cast<int>(thing.look);
    for (const int side : {-1, 1}) {
        const double own = hash(thing.x + side, thing.y, 747), two = hash(thing.x + side, thing.y, 748), goes_on = 1.14 + 0.14 * two;
        Pole pole;
        pole.own = own, pole.thick = 0.78 + 0.22 * two;
        pole.foot = {side * (kFoot + own - 0.5), side * 0.7 + 1.4 * (two - 0.5), BeanBed::kHigh - 1.5};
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
    Paint bark = painted(Box::kDrift, Matter::kWood, 1.0, 1);
    bark.fibres = Modeller::kBark, bark.young = 3;
    if (!BeanBed::is_first(number)) to.rod({{{0.2, -row - 1.5, kCross + 1.5}, 0.7}, {{-0.3, -row / 2, kCross + 0.9}, 0.75}, {{0.1, 1.5, kCross + 1.5}, 0.8}}, bark);
    for (const double z : {-0.7, 0.3, 1.3}) to.rod({{{-1.5, 1.3, kCross + z}, 0.4}, {{0, 2.1, kCross + z + 0.5}, 0.42}, {{1.5, 1.3, kCross + z - 0.2}, 0.4}}, painted(Box::kRope, Matter::kCloth, 1.05, 1));
}

}  // namespace reclaim
