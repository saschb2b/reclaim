#include "game/look/beans.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "game/rules/ditch.h"
#include "view/paint_box.h"
#include "view/solids.h"

namespace reclaim {

using namespace beyond;

namespace {

using Box = PaintBox;
using Paint = Modeller::Paint;
constexpr double kCross = 33, kFoot = 7.5;  // how high two poles meet, and how far their feet stand from the middle
constexpr double kLives = 2.4;              // In the dry bed this far to the east of its middle stands the one that she waters.

Vector between(const Vector& a, const Vector& b, double part) { return {lerp(a.x, b.x, part), lerp(a.y, b.y, part), lerp(a.z, b.z, part)}; }

// The dice of one plant. `hash` cuts its numbers to whole ones, and `own` is a number between 0 and 1.
double dice_of(double own, int i, int salt) { return hash(own * 65536, i, salt); }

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

// What grows on the poles. All of it is sorted before it is drawn, because what is closer to the viewer has to come later.
class Growth {
public:
    explicit Growth(bool fine) : fine_(fine) {}

    // One leaf is a heart with a single long tip. It hangs from `from` towards `way`, and `aside` turns it on its own stalk. A dry one has rolled up, and is less `broad`.
    void add_blade(const Vector& from, double way, double hangs, double aside, double size, const Paint& paint, double broad = 1) {
        blades_.push_back({from, way, hangs, aside, size, broad, paint});
    }

    // Three of them on one stalk, as all beans have them: one ahead, and one to each side. Old ones are dark, and the newest ones light. `open`: how much of the sky gets to it. 0 is deep in the row.
    void add_leaf(const Vector& from, double way, double size, double young, double open, double own) {
        const Box::Colour old = own < 0.55 ? Box::kForest : Box::kDarkGreen;
        const double stalk = 0.55 * size, hangs = 0.55 + 0.45 * dice_of(own, 2, 754);
        const Vector heart{from.x + std::cos(way) * stalk, from.y + std::sin(way) * stalk, from.z + 0.25 * size};
        for (const int leaf : {-1, 1, 0}) {
            if (!fine_ && leaf) continue;
            const double one = dice_of(own, leaf, 755);
            const Paint paint = open_to_light(young > 0.5 ? Box::kForest : old, Matter::kGrass, (lerp(0.48, 1.05, young) + 0.20 * one) * lerp(0.45, 1.08, open));
            const Vector ahead{heart.x + std::cos(way) * 0.42 * size, heart.y + std::sin(way) * 0.42 * size, heart.z - 0.30 * size};
            add_blade(leaf ? heart : ahead, way, hangs + 0.25 * (one - 0.5), 1.45 * leaf + 0.3 * (one - 0.5), size * (leaf ? 0.92 : 1.0) * (fine_ ? 1 : 1.7), paint);
        }
    }

    // Scarlet flowers stand one above the other on a stalk that reaches out of the leaves. The lowest ones are open, each with a hood above a broad lip, and the last ones are buds.
    void add_flowers(const Vector& from, double way, double own) {
        const int count = fine_ ? 4 + static_cast<int>(2.9 * own) : 3;
        const double tall = 4.5 + 3.5 * own, lean = 0.45 + 0.5 * dice_of(own, 1, 761);
        const auto at = [&](double part) { return Vector{from.x + std::cos(way) * tall * lean * part, from.y + std::sin(way) * tall * lean * part, from.z + tall * part * (1 - 0.25 * part)}; };
        rods_.push_back({at(0.5), {{at(0), 0.17}, {at(0.5), 0.14}, {at(1), 0.08}}, open_to_light(Box::kForest, Matter::kGrass, 0.9)});
        for (int i = 0; i < count; i++) {
            const double part = 0.40 + 0.60 * i / (count - 1), one = dice_of(own, i, 762), looks = way + (i % 2 ? 1.25 : -1.25) + 0.9 * (one - 0.5);
            const Vector stalk = at(part), on{stalk.x + std::cos(looks) * 0.35, stalk.y + std::sin(looks) * 0.35, stalk.z};
            const Paint red = open_to_light(one < 0.6 ? Box::kScarlet : Box::kCarmine, Matter::kCloth, 0.80 + 0.3 * one);
            if (part > 0.72 || !fine_) {
                balls_.push_back({on, {fine_ ? 0.26 : 0.55, fine_ ? 0.26 : 0.55, fine_ ? 0.40 : 0.55}, red});
                continue;
            }
            add_blade(on, looks, -0.5, 0, 0.90, red, 1.5);
            add_blade(on, looks, 0.9, 0.3 * (one - 0.5), 1.15, red, 1.5);
        }
    }

    void add_rod(const std::vector<Modeller::Knot>& knots, const Paint& paint) { rods_.push_back({knots[knots.size() / 2].at, knots, paint}); }

    void draw(Modeller& to) const {
        struct One {
            double far;
            int kind;
            size_t which;
        };
        std::vector<One> all;
        const auto far = [](const Vector& at) { return at.y * Modeller::kViewer.y + at.z * Modeller::kViewer.z; };
        for (size_t i = 0; i < blades_.size(); i++) all.push_back({far(blades_[i].from), 0, i});
        for (size_t i = 0; i < rods_.size(); i++) all.push_back({far(rods_[i].middle), 1, i});
        for (size_t i = 0; i < balls_.size(); i++) all.push_back({far(balls_[i].at) + 0.5, 2, i});
        std::sort(all.begin(), all.end(), [](const One& a, const One& b) { return a.far < b.far; });
        for (const One& one : all) {
            if (one.kind == 0) put(blades_[one.which], to);
            else if (one.kind == 1) to.rod(rods_[one.which].knots, rods_[one.which].paint);
            else to.ball(balls_[one.which].at, balls_[one.which].size, balls_[one.which].paint);
        }
    }

private:
    struct Blade {
        Vector from;
        double way, hangs, aside, size, broad;
        Paint paint;
    };
    struct Rod {
        Vector middle;
        std::vector<Modeller::Knot> knots;
        Paint paint;
    };
    struct Ball {
        Vector at, size;
        Paint paint;
    };

    void put(const Blade& blade, Modeller& to) const {
        const double x = std::cos(blade.way), y = std::sin(blade.way), level = std::cos(blade.hangs), falls = std::sin(blade.hangs);
        const Vector right{y, -x, 0}, down{x * level, y * level, -falls}, out{x * falls, y * falls, level};
        const Vector ahead = down * std::cos(blade.aside) + right * std::sin(blade.aside), beside = right * std::cos(blade.aside) + down * -std::sin(blade.aside);
        to.surface(2, fine_ ? 4 : 3, blade.paint, [&](double across, double along) {
            const double side = 2 * across - 1, wide = 0.56 * blade.broad * blade.size * std::pow(std::sin(kPi * std::pow(0.03 + 0.97 * along, 0.52)), 0.9);
            // Beside its stalk it reaches back a little, it is folded along its middle, and its tip bends down.
            const double far = blade.size * (along - 0.16 * std::fabs(side) * (1 - along) * (1 - along));
            return blade.from + ahead * far + beside * (side * wide) + out * (0.20 * wide * std::fabs(side) - 0.20 * blade.size * along * along);
        });
    }

    const bool fine_;
    std::vector<Blade> blades_;
    std::vector<Rod> rods_;
    std::vector<Ball> balls_;
};

constexpr double kTurn = 6.5;  // so high does a stem climb while it goes round its pole once

// A place beside a pole, `z` above its foot, for a stem that began with `own`
Vector around(const Pole& pole, double own, double z, double far) {
    const double a = own * kTau + z / kTurn * kTau;
    const Vector on = pole.at(clamp(z / (pole.top.z - pole.foot.z), 0, 1));
    return {on.x + std::cos(a) * far, on.y - std::sin(a) * far, on.z};
}

// It winds up its pole. All beans turn the same way: who looks along the pole from below sees it go round like the hands of a clock. `side` is that of the ridge
// on which the pole stands.
void add_vine(const Pole& pole, int side, double climbs, double grown, double own, bool fine, Growth& to) {
    constexpr double kYoung = 5;
    const double whole = pole.top.z - pole.foot.z, outward = side > 0 ? 0 : kPi;
    const Paint green = open_to_light(Box::kForest, Matter::kGrass, 1.0);
    if (climbs < kYoung) {
        // A young one is a thin stem that stands by itself, with two broad leaves on short stalks, and it has not found the pole yet.
        const double tall = 2.6 + 0.6 * climbs, way = own * kTau, size = (1.7 + 0.28 * climbs) * (0.85 + 0.3 * dice_of(own, 1, 763));
        const Vector foot{pole.foot.x + side * 1.6, pole.foot.y + 1.0, pole.foot.z + 1.9}, top{foot.x + 1.4 * (dice_of(own, 2, 763) - 0.5), foot.y, foot.z + tall};
        to.add_rod({{foot, 0.20}, {between(foot, top, 0.5), 0.17}, {top, 0.13}}, open_to_light(Box::kWoodMoss, Matter::kGrass, 1.0));
        for (const double turn : {0.0, kPi}) {
            const double one = dice_of(own, turn > 0 ? 3 : 4, 763), looks = way + turn + 0.7 * (one - 0.5);
            const Vector out{top.x + std::cos(looks) * 0.7, top.y + std::sin(looks) * 0.7, top.z + 0.3};
            to.add_rod({{top, 0.11}, {between(top, out, 0.5), 0.10}, {out, 0.08}}, green);
            to.add_blade(out, looks, 0.35 + 0.4 * one, 0, size * (0.9 + 0.2 * one), open_to_light(Box::kForest, Matter::kGrass, 0.80 + 0.18 * one));
        }
        return;
    }
    const int per_turn = fine ? 7 : 4, knots = std::max(static_cast<int>(climbs / kTurn * per_turn), 2);
    for (int i = 0; i + 2 <= knots; i += 2) {
        std::vector<Modeller::Knot> stem;
        for (int k = i; k <= std::min(i + 2, knots); k++) stem.push_back({around(pole, own, climbs * k / knots, pole.thick + 0.25), 0.30 - 0.14 * k / knots});
        to.add_rod(stem, green);
    }
    // Leaves hang over each other like the tiles of a roof, and those of two poles meet between them. So a grown row is closed.
    const int leaves = static_cast<int>(whole * (fine ? 1.9 : 1.1));
    for (int i = 0; i < leaves; i++) {
        const double z = 1 + (whole + 1.5) * (i + dice_of(pole.own, i, 756)) / leaves, age = climbs - z;
        if (age < -1) continue;
        const double dice = dice_of(pole.own, i, 744), spreads = smooth(4, 20, age) * BeanBed::kStep * (dice_of(pole.own, i, 757) - 0.5);
        Vector on = pole.at(clamp(z / whole, 0, 1));
        const double open = dice_of(pole.own, i, 758);
        on.y += spreads, on.z = pole.foot.z + z, on.x += side * 2.4 * open;
        const double way = outward + side * 0.35 + 2.0 * (dice - 0.5), size = (2.7 + 1.0 * dice_of(pole.own, i, 745)) * smooth(-2, 8, age);
        to.add_leaf(on, way, size, std::max(1 - smooth(1, 9, age), smooth(0.86, 1.0, z / whole) * 0.8), age < 9 ? 1 : open, dice_of(pole.own, i, 746));
        if (grown > 0.72 && z > 10 && dice > 0.42 && dice < 0.58 && dice_of(pole.own, i, 759) < 0.24) {
            to.add_flowers({on.x + std::cos(way) * 1.5, on.y + std::sin(way) * 1.5, on.z + 0.6}, way, dice_of(pole.own, i, 760));
        } else if (grown > 0.94 && z > 7 && z < 24 && dice > 0.28 && dice < 0.40) {
            const Vector hangs{on.x + std::cos(way) * 2.6, on.y + std::sin(way) * 2.6, on.z + 0.8};
            for (const double by : {-0.5, 0.6}) to.add_rod({{{hangs.x, hangs.y + by, hangs.z}, 0.20}, {{hangs.x + 0.3 * side, hangs.y + 1.4 * by, hangs.z - 2.8}, 0.34}, {{hangs.x, hangs.y + 1.2 * by, hangs.z - 5.6 - by}, 0.14}}, open_to_light(Box::kForest, Matter::kGrass, 1.25));
        }
    }
}

// What is left of a bean that got no water: a thin brown stem around its pole, a few leaves that have curled up, and here and there a pod like paper.
void add_withered(const Pole& pole, double climbs, double from, double own, bool fine, Growth& to) {
    const int knots = std::max(static_cast<int>((climbs - from) / kTurn * (fine ? 7 : 4)), 2);
    for (int i = 0; i + 2 <= knots; i += 2) {
        std::vector<Modeller::Knot> stem;
        for (int k = i; k <= std::min(i + 2, knots); k++) stem.push_back({around(pole, own, lerp(from, climbs, 1.0 * k / knots), pole.thick + 0.2), 0.25 - 0.13 * k / knots});
        to.add_rod(stem, open_to_light(Box::kBrown, Matter::kGrass, 0.95));
    }
    const int leaves = static_cast<int>((climbs - from) * (fine ? 0.62 : 0.4));
    for (int i = 0; i < leaves; i++) {
        const double dice = dice_of(pole.own, i, 761), z = from + (climbs - from) * (i + 0.2 + 0.7 * dice_of(pole.own, i, 762)) / leaves, way = dice * kTau;
        const Vector on = around(pole, own, z, pole.thick + 0.3), out{on.x + std::cos(way) * 1.1, on.y + std::sin(way) * 1.1, on.z - 0.5};
        to.add_rod({{on, 0.10}, {{between(on, out, 0.6).x, between(on, out, 0.6).y, on.z + 0.15}, 0.09}, {out, 0.07}}, open_to_light(Box::kBrown, Matter::kGrass, 0.95));
        if (dice_of(pole.own, i, 763) < 0.2) {
            to.add_rod({{out, 0.12}, {{out.x + 0.2, out.y, out.z - 2.0}, 0.26}, {{out.x - 0.1, out.y, out.z - 4.0}, 0.10}}, open_to_light(Box::kStraw, Matter::kGrass, 0.9));
            continue;
        }
        // It hangs, and its two halves have rolled towards each other. So it is narrow, and no two of them point the same way.
        const double one = dice_of(pole.own, i, 764);
        to.add_blade(out, way, 1.15 + 0.4 * one, 0.5 * (dice - 0.5), 2.1 + 1.3 * one, open_to_light(one < 0.4 ? Box::kTan : one < 0.8 ? Box::kBrown : Box::kStraw, Matter::kGrass, 0.62 + 0.4 * dice_of(pole.own, i, 765)), 0.55);
    }
}

// The bed is a low heap of earth from west to east, cracked and pale. Where she has poured it is dark, and it dries from its edge.
void add_dry_bed(const Thing& thing, double wet, bool fine, Modeller& to) {
    const int across = fine ? 44 : 18, down = fine ? 11 : 5;
    to.lit_surface(across, down, painted(Box::kBlownSand, Matter::kEarth, 1.0, 1, kLies), false, [&](int column, int row) {
        const double along = 2.0 * column / across - 1, side = 2.0 * row / down - 1, own = hash(column, row, 766);
        // Nobody has dug here for long, so its edge runs out into the ground beside it.
        const double ends = std::sqrt(std::max(1 - along * along, 0.0)), at = along * thing.wide / 2;
        const double stray = 0.62 + 0.38 * noise(thing.x + at / 6, side > 0 ? 3 : 8, 767) + 0.34 * noise(thing.x + at / 1.6, side > 0 ? 13 : 18, 767);
        const double x = at, y = side * thing.deep / 2 * ends * stray;
        const double high = 1.5 * ends * (1 - smooth(0.15, 1, std::fabs(side))) * (0.6 + 0.8 * own);
        const double far = length((x - kLives) / 6.5, (y + 1) / 4.0) + 0.55 * (noise(x / 2.0, y / 2.0, 768) - 0.5);
        const double dry = lerp(0.60 + 0.26 * (own - 0.5), 0.74, smooth(0.55, 1, std::max(std::fabs(side), std::fabs(along))));
        return Modeller::Lit{{x, y, high - 0.06}, dry * (1 - 0.55 * (1 - smooth(wet - 0.25, wet + 0.25, far)) * smooth(0, 0.3, wet))};
    });
}

}  // namespace

void add_dry_beans(const Thing& thing, double wet, bool fine, Modeller& to) {
    add_dry_bed(thing, wet, fine, to);
    // No two of them are of one length, and one has broken off.
    struct One {
        double x, y, tall, lean, climbs;
    };
    constexpr One kPoles[] = {{-15.5, 0.4, 21, -1.8, 0.80}, {-9.2, -0.9, 26, 1.2, 0.62}, {-3.6, 0.7, 11, -0.9, 0.85}, {kLives, -0.2, 24, 0.9, 0.72}, {8.9, 0.8, 28, -1.4, 0.55}, {15.2, -0.5, 18, 2.6, 0.90}};
    Growth growth(fine);
    for (const One& one : kPoles) {
        const double own = hash(one.x, thing.x, 769), two = hash(one.x, thing.x, 770);
        Pole pole;
        pole.own = own, pole.thick = 0.48 + 0.16 * two;
        pole.foot = {one.x, one.y, 0.6}, pole.top = {one.x + one.lean, one.y + 1.5 * (own - 0.5), one.tall};
        pole.bend = {1.3 * (two - 0.5), 0.8 * (own - 0.5), 0};
        add_pole(pole, false, fine, to);
        const bool lives = one.x == kLives;
        const double climbs = one.climbs * one.tall, green = lives ? 8.5 : 0;
        add_withered(pole, climbs, green, own, fine, growth);
        if (!lives) continue;
        // This one gets what is left of her washing water. It is green near the ground, and its lowest leaves are already yellow.
        growth.add_rod({{around(pole, own, 0, pole.thick + 0.25), 0.30}, {around(pole, own, 2.2, pole.thick + 0.25), 0.30}, {around(pole, own, 4.4, pole.thick + 0.25), 0.28}}, open_to_light(Box::kForest, Matter::kGrass, 0.95));
        growth.add_rod({{around(pole, own, 4.4, pole.thick + 0.25), 0.28}, {around(pole, own, 6.5, pole.thick + 0.25), 0.27}, {around(pole, own, green, pole.thick + 0.25), 0.25}}, open_to_light(Box::kForest, Matter::kGrass, 0.95));
        for (int i = 0; i < 5; i++) {
            const double z = 2.0 + 1.6 * i, way = 0.5 * kPi + 2.3 * (i % 2 ? 1 : -1) * (0.45 + 0.4 * hash(i, 1, 772));
            const Vector on = around(pole, own, z, pole.thick + 0.4);
            if (i < 2) growth.add_blade(on, way, 1.25, 0.2 * (i - 0.5), 2.6, open_to_light(Box::kStraw, Matter::kGrass, 0.95 - 0.1 * i), 0.8);
            else growth.add_leaf(on, way, 2.5 - 0.15 * i, 0.15, 0.9, hash(i, 2, 772));
        }
    }
    growth.draw(to);
}

void add_beans(const Thing& thing, double grown, bool fine, Modeller& to) {
    if (grown <= 0) return;
    if (thing.deep > 0) return add_ridge(thing, grown, fine, to);
    const int number = static_cast<int>(thing.look);
    Growth growth(fine);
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
        add_vine(pole, side, climbs, grown, two, fine, growth);
    }
    // What holds all pairs together is a long pole in their forks, and a string around each fork.
    const double row = BeanBed::kStep;
    Paint bark = open_to_light(Box::kDrift, Matter::kWood, 0.9);
    bark.fibres = Modeller::kBark, bark.young = 3;
    if (!BeanBed::is_first(number)) to.rod({{{0.2, -row - 1.5, kCross + 1.5}, 0.5}, {{-0.3, -row / 2, kCross + 0.9}, 0.55}, {{0.1, 1.5, kCross + 1.5}, 0.6}}, bark);
    for (const double z : {-0.5, 0.4, 1.2}) to.rod({{{-1.2, 1.1, kCross + z}, 0.28}, {{0, 1.8, kCross + z + 0.4}, 0.3}, {{1.2, 1.1, kCross + z - 0.2}, 0.28}}, open_to_light(Box::kRope, Matter::kCloth, 0.95));
    growth.draw(to);
}

}  // namespace reclaim
