#include "game/look/home_things.h"

#include <algorithm>
#include <cmath>

#include "view/paint_box.h"
#include "view/solids.h"
#include "view/village_models.h"

namespace reclaim {

using namespace beyond;

namespace {

using Box = PaintBox;
using Paint = Modeller::Paint;
using Knot = Modeller::Knot;

Paint wood(Box::Colour colour, double light = 1, double foot = 0.8) { return painted(colour, Matter::kWood, light, foot); }
Paint stone(Box::Colour colour, double light = 1) { return painted(colour, Matter::kRough, light, 0.62); }
Paint clay(Box::Colour colour, double light = 1) { return painted(colour, Matter::kGlaze, light, 0.8); }
Paint cloth(Box::Colour colour, double light = 1) { return painted(colour, Matter::kCloth, light, 1); }
Paint straw(double light = 1) { return painted(Box::kThatch, Matter::kSand, light, 1); }
Paint iron(double light = 1) { return painted(Box::kDarkIron, Matter::kIron, light, 1); }

ModelSpace space_at(const Vector& at, const Vector& right = {1, 0, 0}, const Vector& down = {0, 1, 0}, const Vector& out = {0, 0, 1}) {
    ModelSpace space;
    space.corner = at, space.right = right, space.down = down, space.out = out;
    space.whole = true;
    return space;
}

// --- Split wood ------------------------------------------------------------------------------------------------------

// A piece as the axe leaves it: a quarter of a trunk, a half, or a thin one that is still round. It lies to the south, or to the east, and one sees its cut end.
struct Split {
    Vector at;                 // the middle of its far end
    double length, size, roll;
    int kind;                  // 0 a quarter, 1 a half, 2 round
    bool to_east = false;
    double own = 0;
};

void add_split(const Split& one, bool autumn, Corners& to) {
    Outline outline;
    const double whole = one.kind == 0 ? kPi / 2 : one.kind == 1 ? kPi : kTau;
    const int many = one.kind == 2 ? 10 : 6;
    if (one.kind != 2) outline.push_back({-0.45 * one.size * std::cos(whole / 2 + one.roll), -0.45 * one.size * std::sin(whole / 2 + one.roll)});
    for (int i = 0; i < (one.kind == 2 ? many : many + 1); i++) {
        const double angle = one.roll + whole * i / many, far = one.size * (0.93 + 0.12 * hash(one.own, i, 501)) - (one.kind == 2 ? 0 : 0.45 * one.size * (one.kind == 0 ? 0.72 : 0.4));
        outline.push_back({std::cos(angle) * far, std::sin(angle) * far});
    }
    Modeller piece(one.to_east ? space_at(one.at, {0, 1, 0}, {0, 0, 1}, {1, 0, 0}) : space_at(one.at, {1, 0, 0}, {0, 0, -1}, {0, 1, 0}), true, to);
    // Bark outside, and where the axe went through it the wood is pale for a year and grey after that.
    const double age = hash(one.own, 1, 502);
    piece.plate(outline, {0, 0}, 0, one.length, 0.35, wood(one.kind == 2 ? Box::kUmber : age > 0.5 ? Box::kPlankDark : Box::kDriftDark, 0.82 + 0.25 * age, 1));
    Outline cut;
    for (const Dot& dot : outline) cut.push_back({dot.x * 0.86, dot.y * 0.86});
    const Box::Colour fresh = age > 0.62 ? Box::kBlownSand : age > 0.28 ? Box::kPlank : Box::kDrift;
    piece.plate(cut, {0, 0}, one.length - 0.2, one.length + 0.18, 0.12, wood(fresh, (autumn ? 0.86 : 1.0) + 0.16 * hash(one.own, 2, 502), 1));
}

// A sheet of bark as it comes off the trunk, still bent the way that it grew, with torn ends. `at` is the middle of its far end.
void add_bark(const Vector& at, double length, double half, int own, Modeller& to) {
    const auto place = [&, own](double across, double way) {
        const double angle = lerp(kPi * 0.93, kPi * 0.07, across), torn = 1.3 * (hash(std::round(across * 8), way > 0.5, 517 + own) - 0.5);
        return at + Vector{std::cos(angle) * half + 0.5 * (own % 2 ? way : -way), way * length + (way < 0.01 || way > 0.99 ? torn : 0), std::sin(angle) * half * 0.55 + 0.25 * hash(std::round(across * 8), std::round(way * 4), 518 + own)};
    };
    to.surface(8, 4, wood(own % 2 ? Box::kUmber : Box::kDriftDark, 0.98 + 0.08 * own, 1), place);
}

// --- The gate --------------------------------------------------------------------------------------------------------

// Its leaf, from the heel at 0 to the end at Gate::kLeaf. The side that looks at the yard when it is shut is that of the greater y.
void add_leaf(Modeller& to) {
    constexpr double kEnd = Gate::kLeaf;
    const auto board = [&](double from, double till, double z, double high, const Paint& paint) { to.block({from, -0.7, z}, {till, 0.7, z + high}, 0.45, paint); };
    to.rod({{{1.6, 0, 0.8}, 1.9}, {{1.6, 0, 11}, 1.75}, {{1.5, 0, 21.5}, 1.6}}, wood(Box::kDriftDark, 1.0));
    // The lowest board stands in the wet when there is any, and it is short by what has rotted off.
    board(3, kEnd - 1, 2.2, 2.7, wood(Box::kDriftDark, 0.82));
    board(3, kEnd - 1, 6.6, 2.6, wood(Box::kDrift, 0.98));
    board(3, 19, 10.8, 2.7, wood(Box::kDrift, 0.92)), board(20.2, kEnd - 1, 10.8, 2.7, wood(Box::kPlank, 1.05));  // One broke, and the new half is not grey yet.
    board(3, 25, 15, 2.8, wood(Box::kDrift, 1)), board(24, 29.5, 15, 1.3, wood(Box::kDrift, 1.1)), board(28.5, kEnd - 1, 15, 2.8, wood(Box::kDrift, 1));  // where the goat has been at it
    for (int i = 0; i < 4; i++) to.block({24.7 + 1.1 * i, -0.66, 15.6}, {25.7 + 1.1 * i, 0.66, 16.1 + 1.1 * hash(i, 1, 503)}, 0.25, wood(Box::kPlank, 0.98));
    // A child rides on it at its far end, where it swings the furthest: there the second board is rubbed down, and above it two hands have held on.
    to.block({31, -0.78, 8.25}, {45, 0.78, 9.28}, 0.5, wood(Box::kPlank, 1.18));
    for (const double x : {34.5, 41.5}) to.block({x - 1.7, -0.76, 16.7}, {x + 1.7, 0.76, 17.86}, 0.5, wood(Box::kDriftDark, 1.12));
    to.rod({{{kEnd - 1.2, 0, 1.0}, 1.5}, {{kEnd - 1.2, 0, 19}, 1.35}}, wood(Box::kDriftDark, 1.02));
    to.rod({{{3, -1.3, 3}, 1.0}, {{24, -1.45, 9.6}, 1.05}, {{kEnd - 3, -1.3, 16.4}, 0.95}}, wood(Box::kDriftDark, 0.95));  // the brace goes up from the heel
    // Straw rope holds the two halves of the board together.
    for (int i = 0; i < 6; i++) to.block({17.0 + 0.8 * i, -1.0, 10.5 + 0.2 * (i % 2)}, {17.75 + 0.8 * i, 1.0, 13.8 + 0.2 * (i % 3)}, 0.35, straw(0.7 + 0.12 * (i % 2)));
    for (const double z : {3.0, 15.8}) to.block({-1.6, -1.25, z}, {11, 1.25, z + 1.3}, 0.3, iron());  // what cries
    to.block({kEnd - 8, 0.9, 11.6}, {kEnd + 2.4, 1.9, 12.9}, 0.3, iron(1.1));                              // and what jumps
}

// --- On the table ----------------------------------------------------------------------------------------------------

// A broad band of cloth along some places, so flat as a strip that has been torn off
void add_band(const std::vector<Vector>& along, const Vector& aside, const Paint& paint, Modeller& to) {
    const int many = static_cast<int>(along.size()) - 1;
    to.surface(2, many, paint, [&](double across, double way) { return along[static_cast<size_t>(std::lround(way * many))] + aside * (across * 2 - 1); });
}

}  // namespace

void add_gate(double open, Corners& to) {
    Modeller posts(space_at({Gate::kLine, Gate::kHinge, 0}), true, to);
    // The one that bears the leaf leans after it, and somebody has put a stone against its foot. That has helped for some years.
    posts.ball({2.6, -3.4, 1.6}, {3.4, 2.8, 2.8}, stone(Box::kBoulderDark));
    posts.rod({{{0, -0.6, 0}, 3.1}, {{-0.4, 0, 13}, 2.7}, {{-0.5, 1.4, 27}, 2.3}}, wood(Box::kDriftDark, 1));
    posts.ball({-0.5, 1.4, 27.2}, {2.2, 2.1, 1.0}, wood(Box::kDrift, 1.15));
    // Its leaf hangs down a little at the end, so that it drags over the last piece of the way.
    const double angle = lerp(kPi / 2, kPi * 0.985, open), sinks = 0.034;
    Modeller leaf(space_at({Gate::kLine - 0.4 + 2.4 * std::cos(angle), Gate::kHinge + 2.4 * std::sin(angle), 1.6}, {std::cos(angle), std::sin(angle), -sinks}, {-std::sin(angle), std::cos(angle), 0}, {0, 0, 1}), true, to);
    add_leaf(leaf);
    // Loose earth lies along the outer side of what its end has scraped.
    for (int i = 0; i < 34; i++) {
        const double way = lerp(0.12, 1.32, hash(i, 1, 523)), out = Gate::kLeaf + 4.2 + 3.2 * hash(i, 2, 523), size = 0.35 + 0.55 * hash(i, 3, 523) * hash(i, 4, 523);
        posts.ball({-std::cos(way) * out, std::sin(way) * out, 0.1}, {size * 1.3, size, size * 0.7}, painted(Box::kBlownSand, Matter::kEarth, 0.62 + 0.22 * hash(i, 5, 523), 0.8));
    }
    const double far = Gate::kPost - Gate::kHinge;
    posts.rod({{{0.3, far + 0.6, 0}, 3.0}, {{0, far + 0.3, 12}, 2.6}, {{0.3, far + 0.6, 21}, 2.4}}, wood(Box::kDriftDark, 1.04));
    posts.ball({0.3, far + 0.6, 21.2}, {2.3, 2.2, 0.9}, wood(Box::kDrift, 1.15));
    posts.ball({-0.6, far - 2.1, 11.6}, {1.7, 0.7, 3.2}, wood(Box::kBlownSand, 0.95));  // All those times that it fell shut
    for (const double aside : {-2.8, 2.9}) posts.ball({aside, far + 3.2, 1.0}, {2.4, 2.0, 1.8}, stone(aside < 0 ? Box::kBoulder : Box::kBoulderLight));
}

// Field stones in two rows with smaller ones over them. At its end it has come down and nobody has put it up again.
void add_field_wall(const Thing& wall, Corners& to) {
    Modeller stones(space_at({wall.x, 0, 0}), true, to);
    const bool is_south = wall.look > 0.5;
    const double from = is_south ? wall.y - wall.r : wall.y - wall.r - 1, end = from + wall.r;
    constexpr Box::Colour kTones[] = {Box::kBoulderDark, Box::kBoulder, Box::kBoulderLight};
    int n = 0;
    for (double y = from + 2; y < end; n++) {
        const double own = hash(wall.x + n, wall.y, 504), deep = 5.2 + 2.6 * own, far = is_south ? (y - from) / wall.r : (end - y) / wall.r, stands = 1 - smooth(0.62, 1, far + 0.12 * own);
        const auto tone_of = [&](int which) { return stone(kTones[static_cast<int>(2.99 * hash(n, which, 505))], 0.86 + 0.14 * hash(n, which, 506)); };
        for (const int side : {1, -1}) stones.block({side * 2.3 - 2.9, y, 0}, {side * 2.3 + 2.9 + own, y + deep, 3.6 + 1.4 * hash(n, side, 507)}, 1.7, tone_of(side + 2));
        if (stands > 0.3) {  // The upper ones lie across the gaps, now more to one side and now to the other.
            const double lies = 2.4 * (hash(n, 8, 506) - 0.5), high = 3.8 + 3.4 * stands + 1.2 * hash(n, 9, 506);
            stones.block({-3.4 + lies, y + 2.2, 3.4}, {1.6 + lies, y + deep + 1.4, high}, 1.5, tone_of(7));
            stones.ball({2.9 + lies, y + 3.4 + own, 4.6}, {1.9, 2.5, 0.9 + 1.5 * stands}, tone_of(8));
        }
        if (stands > 0.75 && n % 3 != 1) stones.ball({0.8 - 1.8 * own, y + deep / 2, 8.4}, {2.7, 2.4 + own, 1.5}, tone_of(9));
        if (stands < 0.5) stones.ball({(own > 0.5 ? 7.0 : -7.2) + 2 * own, y + 2, 0.9}, {2.3, 1.9, 1.6}, tone_of(11));  // where it has fallen
        y += deep + 0.2;
    }
}

// Two generations have stacked it. The ends lie crosswise and hold the rest, as they have to. Beside them a child has built a stack of its own.
void add_wood_pile(bool autumn, Corners& to) {
    const double left = kWoodPile.x - 17, front = kWoodPile.y - 1;
    Modeller flat(space_at({kWoodPile.x, kWoodPile.y, 0}), true, to);
    for (const double y : {-11.0, -3.6}) flat.rod({{{-22, y, 0.8}, 0.9}, {{13, y, 0.9}, 1.0}}, wood(Box::kDriftDark, 0.8));  // Two poles keep it off the ground.
    constexpr double kDeep = 11.5, kRow = 3.55;
    const auto piece = [&](const Vector& at, double length, double size, int kind, double roll, bool to_east, double own) { add_split({at, length, size, roll, kind, to_east, own}, autumn, to); };
    // The end that holds: two to the south, two across, and so on
    for (int row = 0; row < 5; row++) {
        const double z = 3.2 + 2.9 * row;
        for (int i = 0; i < 2; i++) {
            const double own = 20 + row * 3 + i;
            if (row % 2) piece({left - 5.6, front - (i ? 2.2 : 8.8), z}, 7.6 + hash(own, 1, 508), 1.9, 1, kPi + 0.3 * (hash(own, 2, 508) - 0.5), true, own);
            else piece({left - 4.2 + 4.0 * i, front - kDeep, z}, kDeep + 0.8 * hash(own, 1, 508), 1.9, i, 0.3 * (hash(own, 2, 508) - 0.5), false, own);
        }
    }
    // And the rest. From the right somebody has begun to take it away.
    constexpr int kLong[] = {7, 7, 6, 4, 2};
    for (int row = 0; row < 5; row++) {
        for (int i = 0; i < kLong[row] - (autumn && row > 1 ? 1 : 0); i++) {
            const double own = 40 + row * 11 + i, roll = (i + row) % 2 ? kPi * 1.25 : kPi * 0.25;
            const int kind = hash(own, 3, 508) > 0.8 ? 2 : hash(own, 3, 508) > 0.5 ? 1 : 0;
            piece({left + 5.0 + 4.05 * i + (row % 2 ? 1.9 : 0), front - kDeep - 0.5 * hash(own, 4, 508), 3.3 + kRow * row}, kDeep + 1.3 * hash(own, 5, 508), 2.15 + 0.35 * hash(own, 6, 508), kind, roll + 0.5 * (hash(own, 7, 508) - 0.5), false, own);
        }
    }
    // Bark lies over the top against the rain, and stones on that, or the wind would have it.
    for (int i = 0; i < 4; i++) add_bark({-20.6 + 5.1 * i, -12.6 + 0.9 * (i % 2), 18.6 - 0.35 * i + 0.5 * (i % 2)}, 10.6 + 1.5 * hash(i, 1, 516), 3.3 + 0.5 * hash(i, 2, 516), i, flat);
    const auto weight = [&](double x, double y, double z, double size, const Paint& paint) {
        Outline edge;
        for (int i = 0; i < 7; i++) edge.push_back({x + std::cos(kTau * i / 7) * size * (1 + 0.35 * hash(x, i, 519)), y + std::sin(kTau * i / 7) * size * (0.75 + 0.3 * hash(x, i, 520))});
        flat.rock(edge, {x + 0.2, y - 0.3, z + size * 1.1}, z - 0.6, z + size * 0.55, paint);
    };
    weight(-17.6, -5.4, 20.2, 2.1, stone(Box::kBoulderDark, 1.05)), weight(-7.9, -8.4, 19.7, 1.7, stone(Box::kBoulder, 0.78)), weight(-4.2, -4.4, 19.0, 1.3, stone(Box::kBoulderDark, 0.9));
    // The small stack: twigs, none of them as long as another, with one that is much too long
    for (int i = 0; i < 9; i++) {
        const int row = i < 4 ? 0 : i < 7 ? 1 : 2, at = i < 4 ? i : i < 7 ? i - 4 : i - 7;
        piece({left - 15.5 + 1.95 * at + 0.95 * row + 0.5 * hash(i, 1, 509), front - 4.6 - (i == 5 ? 4.5 : 1.6 * hash(i, 2, 509)), 1.0 + 1.6 * row}, 5.2 + (i == 5 ? 5.5 : 0) + 1.2 * hash(i, 3, 509), 0.9 + 0.2 * hash(i, 4, 509), 2, 0, false, 90 + i);
    }
    // The block. Its top is pale and full of cuts, and what has not been stacked yet lies before it.
    constexpr double kX = 22.5, kY = -7;
    flat.turned(kX, kY, {{6.1, 0}, {5.6, 2.5}, {5.4, 7.0}, {5.0, 7.5}, {0, 7.5}}, wood(Box::kUmber, 0.95), 0.9);
    flat.plate(oval({kX, kY}, 4.9, 4.4, 16), {kX, kY}, 7.3, 7.9, 0.2, wood(Box::kPlank, 1.08, 1));
    for (int i = 0; i < 6; i++) {
        const double angle = 0.5 + 0.5 * hash(i, 1, 510), x = kX - 2.4 + 0.95 * i, y = kY + 2.2 * (hash(i, 2, 510) - 0.5), half = 1.2 + hash(i, 3, 510);
        flat.rod({{{x - std::cos(angle) * half, y - std::sin(angle) * half, 7.9}, 0.16}, {{x + std::cos(angle) * half, y + std::sin(angle) * half, 7.9}, 0.16}}, wood(Box::kIndoors, 0.9, 1));
    }
    // Chips lie where she stands, pale ones and older ones.
    for (int i = 0; i < 26; i++) {
        const double angle = kTau * hash(i, 1, 521), far = 6.6 + 9.5 * hash(i, 2, 521) * hash(i, 3, 521), x = kX + 1.3 * std::cos(angle) * far, y = kY + 3 + 0.8 * std::sin(angle) * far, long_ = 0.5 + 0.7 * hash(i, 4, 521), turn = kPi * hash(i, 5, 521);
        if (x < 15 && y < 1) continue;
        flat.rod({{{x - std::cos(turn) * long_, y - std::sin(turn) * long_, 0.15}, 0.34}, {{x + std::cos(turn) * long_, y + std::sin(turn) * long_, 0.3}, 0.2}}, wood(i % 3 ? Box::kPlank : Box::kBlownSand, 0.8 + 0.3 * hash(i, 6, 521), 1));
    }
    // Her hatchet stands in it. Its handle is dark in the one place where she holds it.
    flat.block({kX - 2.6, kY - 1.1, 7.3}, {kX + 1.4, kY + 0.1, 11.2}, 0.4, iron(1.25));
    flat.rod({{{kX - 1.2, kY - 0.5, 10.4}, 0.6}, {{kX + 5.4, kY + 0.6, 14.4}, 0.55}}, wood(Box::kPlank, 1)), flat.rod({{{kX + 5.2, kY + 0.56, 14.3}, 0.68}, {{kX + 9, kY + 1.1, 16.4}, 0.7}}, wood(Box::kPlankDark, 0.9));
    piece({kWoodPile.x + 15.4, front + 0.4, 1.5}, 9, 1.9, 1, kPi, true, 123);
}

void add_ash_jar(const Vector& at, bool is_tied, Modeller& to) {
    const double x = at.x, y = at.y, z = at.z;
    // Of her own clay, thrown by hand and not quite even. It has had other things in it before.
    to.turned(x, y, {{2.3, z}, {3.1, z + 1.2}, {4.15, z + 3.4}, {3.95, z + 4.9}, {2.75, z + 6.5}, {2.2, z + 7.1}, {2.5, z + 7.7}, {0, z + 7.7}}, painted(Box::kHuskLight, Matter::kRough, 1.25, 0.8), 0.95);
    to.turned(x, y, {{3.9, z + 5.1}, {2.9, z + 6.35}, {2.34, z + 7.0}, {2.66, z + 7.75}, {2.3, z + 7.9}}, clay(Box::kHusk, 1.0), 0.95);  // dipped in glaze as far as she could hold it
    to.plate(oval({x, y}, 2.85, 2.65, 16), {x, y}, z + 7.7, z + 8.7, 0.35, wood(Box::kPlank, 1, 1));
    to.rod({{{x - 0.2, y, z + 8.5}, 0.75}, {{x + 0.1, y, z + 9.7}, 0.6}}, wood(Box::kDriftDark, 1.1, 1));
    if (!is_tied) return;
    // The strip goes over the lid both ways and round the neck, as one ties up a parcel, and its knot sits on top. One sees its hem, and the red of its other side.
    const Paint red = cloth(Box::kTent, 0.95), pale = cloth(Box::kBlownSand);
    const auto strip = [&](const std::vector<Vector>& along, const Vector& aside, double light) {  // with a hem on both sides
        add_band(along, aside, cloth(Box::kWrap, light), to);
        for (const double side : {-0.86, 0.86}) {
            std::vector<Vector> hem;
            for (const Vector& place : along) hem.push_back(place + aside * side + Vector{0, 0.04, 0.05});
            add_band(hem, aside * 0.13, cloth(Box::kWrap, light * 0.62), to);
        }
    };
    const auto over = [&](double turn, double lifts) {
        constexpr Dot kWay[] = {{0, 9.0}, {1.5, 8.95}, {2.75, 8.75}, {3.1, 8.0}, {2.85, 7.1}, {2.5, 6.5}};  // how far out, and how high
        std::vector<Vector> along;
        for (int i = -5; i <= 5; i++) {
            const Dot& dot = kWay[std::abs(i)];
            const double out = i < 0 ? -dot.x : dot.x;
            along.push_back({x + std::cos(turn) * out, y + std::sin(turn) * out * 0.95, z + dot.y + lifts});
        }
        return along;
    };
    strip(over(0.1, 0), Vector{std::sin(0.1), -std::cos(0.1), 0} * 0.72, 0.84);
    strip(over(kPi / 2 + 0.07, 0.12), Vector{1, 0, 0} * 0.72, 0.94);
    to.cord(oval({x, y}, 2.5, 2.38, 18), z + 6.55, 0.42, cloth(Box::kWrap, 0.8), true);
    const Vector knot{x, y - 0.1, z + 9.7};
    for (const double side : {-1.0, 1.0}) to.ball(knot + Vector{side * 1.15, -0.25, 0.2}, {1.05, 0.62, 0.55}, cloth(Box::kWrap, 1.12));  // two short loops
    to.ball(knot + Vector{0, 0, 0.25}, {0.62, 0.68, 0.72}, cloth(Box::kWrap, 0.8));
    // One end is torn and short. The other one is the corner of the wrap, with both its bands, and hangs down in front.
    const auto hangs = [&](double aside, double from, double till) {
        const auto place = [&](double part) {
            const double out = 0.5 + 3.7 * smooth(0, 0.75, part), down = part < 0.45 ? 0.3 * part : 0.14 + 7.6 * (part - 0.45);
            return Vector{knot.x + aside * (0.4 + 2.6 * part), knot.y + out, knot.z - down};
        };
        std::vector<Vector> along;
        for (int i = 0; i <= 4; i++) along.push_back(place(lerp(from, till, i / 4.0)));
        return along;
    };
    const Vector wide{0.66, -0.2, 0};
    strip(hangs(-1, 0, 0.55), {0.55, 0.16, 0}, 1.0), strip(hangs(1, 0, 0.72), wide, 1.05);
    add_band(hangs(1, 0.72, 0.84), wide * 1.05, red, to), add_band(hangs(1, 0.84, 0.9), wide * 1.08, pale, to), add_band(hangs(1, 0.9, 1.0), wide * 1.12, red, to);
}

namespace {

// What a hand has made without a mould: its wall goes in and out, and its rim up and down. `own` makes each one different.
struct ByHand {
    double x, y, z, uneven;
    int own;
    double chip = -9, chipped = 0;  // at which angle a piece of its rim is missing, and how deep
    // `up` is 1 at the rim
    Vector at(double angle, double radius, double high, double up = 0) const {
        const auto wave = [&](double wide, int which) { return 2 * noise(9 + wide * std::cos(angle), 9 + wide * std::sin(angle), own + which) - 1; };
        const double out = radius * (1 + uneven * (wave(0.9, 0) + 0.5 * wave(2.6, 1))), gone = chipped * up * std::max(0.0, 1 - std::pow(std::remainder(angle - chip, kTau) / 0.26, 2));
        return {x + std::cos(angle) * out, y + std::sin(angle) * out * 0.95, z + high + up * uneven * 3.2 * wave(0.8, 2) - gone};
    }
    // Its wall from one ring to the next. Rings that go up show its outside, and rings that go down or inwards its inside. `ragged` is how uneven its first edge is, or below 0 its last one.
    void wall(const std::vector<Dot>& rings, const Paint& paint, double from_up, double to_up, Modeller& to, double ragged = 0) const {
        const int rows = 2 * (static_cast<int>(rings.size()) - 1);
        to.shell(28, rows, paint, [&](double across, double way) {
            const double angle = kTau * across, place = way * (static_cast<double>(rings.size()) - 1);
            const size_t ring = std::min(static_cast<size_t>(place), rings.size() - 2);
            const double part = place - static_cast<double>(ring), high = lerp(rings[ring].y, rings[ring + 1].y, part);
            return at(angle, lerp(rings[ring].x, rings[ring + 1].x, part), high + std::fabs(ragged) * (ragged > 0 ? 1 - way : way) * (noise(9 + 1.9 * std::cos(angle), 9 + 1.9 * std::sin(angle), own + 7) - 0.5), lerp(from_up, to_up, way));
        });
    }
};

// A dish that is open at the top. What is added later covers what was there: so first its inside, then what is in it, and then the wall in front of both.
// Its foot has never had any glaze, and the rim has lost its own where lips or hands have been.
struct Dish {
    double foot, rim, high, thick, bare;  // `bare`: up to where one sees the clay
    Paint inside, outside, naked, worn;
};
template <typename Fill>
void add_dish(const ByHand& hand, const Dish& dish, Modeller& to, Fill&& fill) {
    const double in = dish.rim - dish.thick, h = dish.high;
    const auto wide = [&](double part) { return lerp(dish.foot, dish.rim, std::pow(part, 0.8)); };
    hand.wall({{dish.rim, h}, {in, h + 0.04}}, dish.worn, 1, 1, to);
    hand.wall({{in, h + 0.04}, {wide(0.6) - dish.thick, h * 0.6}, {dish.foot * 0.9, 0.55}, {0.01, 0.5}}, dish.inside, 1, 0, to);
    fill();
    hand.wall({{dish.foot, 0}, {dish.foot + 0.12, 0.25}, {wide(0.5), h * 0.5}, {wide(0.94), h * 0.94}}, dish.naked, 0, 0.9, to);
    hand.wall({{wide(dish.bare) + 0.05, h * dish.bare}, {wide(0.7) + 0.06, h * 0.7}, {wide(0.94) + 0.05, h * 0.94}}, dish.outside, 0, 0.9, to, h * 0.3);
    hand.wall({{wide(0.94), h * 0.94}, {dish.rim, h}, {in, h + 0.04}}, dish.worn, 0.9, 1, to);
}

// A pod of beans, as long as a finger and a little bent. One sees where each of them lies in it. `own` says which one it is.
void add_pod(const Vector& middle, double way, double rises, int own, double light, Modeller& to) {
    const double half = 2.25 + 0.55 * hash(own, 4, 527), bent = 0.9 * (hash(own, 6, 527) - 0.5);
    const Vector along{std::cos(way) * half, std::sin(way) * half, rises}, aside{-std::sin(way) * bent, std::cos(way) * bent, 0};
    // Some have stayed on the plant too long, and have begun to dry.
    const Paint green = painted(hash(own, 7, 527) > 0.78 ? Box::kMossStone : Box::kLeafGreen, Matter::kRough, light, 0.72);
    std::vector<Knot> pod;
    for (int i = 0; i <= 12; i++) {
        const double part = i / 6.0 - 1, body = std::pow(std::max(0.0, 1 - part * part), 0.35), bean = std::abs(part) < 0.8 && i % 2 ? 0.08 : -0.04;
        pod.push_back({middle + along * part + aside * (1 - part * part) + Vector{0, 0, 0.5 * bean}, 0.07 + body * (0.36 + bean)});
    }
    to.rod(pod, green);
    to.rod({{pod.back().at, 0.12}, {pod.back().at + along * (0.2 / half * 2) + Vector{0, 0, 0.12}, 0.17}}, wood(Box::kDriftDark, 0.95, 1));  // where it hung
}

// And an open one: two thin halves that hang together at one end, green outside and pale where the beans lay
void add_husk(const Vector& middle, double way, double light, Modeller& to) {
    for (const double side : {-1.0, 1.0}) {
        const double turn = way + side * 0.13;
        const Vector along{std::cos(turn), std::sin(turn), 0}, aside{-std::sin(turn), std::cos(turn), 0};
        for (const bool inside : {false, true}) {
            to.surface(4, 10, painted(inside ? Box::kPaleMossStone : Box::kLeafGreen, Matter::kRough, inside ? light : light * 0.72, 1), [&](double across, double length_) {
                const double part = 1 - 2 * length_, body = std::pow(std::max(0.0, 1 - part * part), 0.4), wide = body * (inside ? 0.36 : 0.56), off = 2 * across - 1;
                const double dent = inside ? 0.05 * std::sin(part * 14) : 0;
                return middle + along * (part * 2.3) + aside * (off * wide + side * (0.3 * (part + 1) + 0.25 * (1 - part * part))) + Vector{0, 0, 0.1 + (inside ? 0.06 : 0) + 0.5 * off * off * body + dent};
            });
        }
    }
}

// How many pods each size of the heap has. She has taken the beans out of all the others.
constexpr int kHeap[] = {0, 5, 11, 18, 25};

}  // namespace

// On an evening Gran sits at its left end and takes beans out of their pods, and Taper has the right one. In the last autumn a single cup stands there.
void add_tea(const Tea& tea, bool autumn, double high, Modeller& to) {
    const double z = high;
    // Sixty years of cups have stained the wood where she sits. They are only colour, and a wet cup does not touch the wood everywhere.
    constexpr Vector kRings[] = {{-62.4, -58.8, 1}, {-60.6, -58.3, 0.66}, {-61.7, -60.9, 0.94}};  // its middle, and how much of it there is
    for (const Vector& ring : kRings) {
        to.surface(1, 32, wood(Box::kPlankDark, 1.24 + 0.03 * (ring.x + 62), 1), [&](double across, double way) {
            const double angle = ring.x + kTau * ring.z * way, out = 1.68 + (across - 0.5) * (0.16 + 0.16 * noise(way * 5, ring.x, 525)) * smooth(0.28, 0.46, noise(way * 7, ring.x, 529)) * (ring.z < 1 ? smooth(0, 0.12, way) * smooth(0, 0.12, 1 - way) : 1);
            return Vector{ring.x + std::cos(angle) * out, ring.y + std::sin(angle) * out * 0.92, z + 0.03};
        });
    }
    if (autumn || tea.has_pot) {
        // Its lid has broken, so now it has one that somebody has cut out of a board. Straw round the handle keeps the heat from her hand. The spout looks to Taper's cup.
        const double x = autumn ? -65.0 : -58.4, y = -69.0;
        const ByHand pot{x, y, z, 0.03, 531};
        const Paint fired = painted(Box::kUmber, Matter::kRough, 1.18, 0.7), sooty = painted(Box::kUmber, Matter::kRough, 0.62, 0.9);
        to.rod({{{x - 2.7, y, z + 4.0}, 0.42}, {{x - 4.8, y + 0.3, z + 4.2}, 0.5}, {{x - 5.1, y + 0.3, z + 2.5}, 0.52}, {{x - 3.0, y, z + 1.4}, 0.44}}, fired);
        for (int i = 0; i < 6; i++) to.block({x - 5.75 + 0.07 * std::abs(i - 2), y - 0.4, z + 2.0 + 0.4 * i}, {x - 4.35 + 0.1 * hash(i, 1, 531), y + 1.0 + 0.12 * hash(i, 2, 531), z + 2.37 + 0.4 * i}, 0.18, straw(0.5 + 0.14 * hash(i, 3, 531)));
        pot.wall({{1.9, 0}, {2.85, 0.8}, {3.38, 2.2}, {3.1, 3.6}, {2.2, 4.5}, {1.75, 4.9}}, fired, 0, 0.3, to);
        pot.wall({{1.95, 0}, {2.92, 0.8}, {3.42, 2.1}, {3.32, 2.7}}, sooty, 0, 0, to, -1.5);  // It has stood in the ashes every day.
        Outline lid;
        for (int i = 0; i < 9; i++) lid.push_back({x + 0.1 + std::cos(kTau * i / 9) * (1.8 + 0.35 * hash(i, 4, 531)), y + std::sin(kTau * i / 9) * (1.65 + 0.3 * hash(i, 5, 531))});
        to.plate(lid, {x, y}, z + 4.75, z + 5.25, 0.16, wood(Box::kPlank, 0.95, 1));
        to.block({x - 0.9, y - 0.38, z + 5.1}, {x + 0.75, y + 0.34, z + 5.95}, 0.22, wood(Box::kDriftDark, 1.05, 1));
        to.rod({{{x + 2.6, y + 0.5, z + 1.9}, 0.85}, {{x + 3.9, y + 0.9, z + 2.8}, 0.62}, {{x + 4.6, y + 1.15, z + 4.2}, 0.5}}, fired);
    }
    if (tea.pods > 0 && !autumn) {
        // The bowl fills up as the heap gets smaller.
        constexpr double kBowl = -65.4, kBowlRow = -66.0;
        const int done = kHeap[4] - kHeap[std::min(tea.pods, 4)];
        // She has carved it herself. It has split once, and two bits of wire hold it together.
        const ByHand bowl{kBowl, kBowlRow, z, 0.045, 541};
        const Paint cut = wood(Box::kDriftDark, 1.12), used = wood(Box::kPlankDark, 1.2, 1);
        add_dish(bowl, {1.8, 3.1, 1.9, 0.42, 0.3, used, cut, cut, wood(Box::kDrift, 1.0, 1)}, to, [&] {
            for (int i = 0; i < 8 + done * 2; i++) {
                const double angle = i * 2.4, far = 0.36 * std::sqrt(static_cast<double>(i)) * (1 - 0.1 * hash(i, 1, 526)), lies = 0.75 + 0.012 * done * (1.4 - 0.3 * far) + 0.35 * smooth(1.2, 2.4, far);
                to.ball({kBowl + std::cos(angle) * far, kBowlRow + std::sin(angle) * far * 0.9, z + lies}, {0.42, 0.34, 0.3}, painted(Box::kLinen, Matter::kRough, 0.72 + 0.2 * hash(i, 2, 526), 0.9));
            }
        });
        constexpr double kSplit = 1.15;
        const auto on_wall = [&](double angle, double up) { return bowl.at(angle, lerp(1.8, 3.1, std::pow(up / 1.9, 0.8)) + 0.05, up, up / 1.9); };
        to.rod({{on_wall(kSplit, 1.9), 0.12}, {on_wall(kSplit + 0.05, 1.1), 0.1}, {on_wall(kSplit - 0.03, 0.4), 0.05}}, wood(Box::kIndoors, 0.8, 1));
        for (const double up : {0.85, 1.4}) to.rod({{on_wall(kSplit - 0.17, up), 0.09}, {on_wall(kSplit + 0.17, up + 0.06), 0.09}}, iron(1.1));
    }
    if (autumn || tea.has_cup) {
        // Inside it is pale, so that one sees from far away how much is left. Its glaze has run down and never reached the foot, and a piece of the rim is gone.
        const double x = autumn ? -54.4 : -53.5, y = autumn ? -61.0 : -65.8, full = autumn ? 0 : clamp(tea.cup / 5.0, 0, 1);
        const ByHand cup{x, y, z, 0.035, 551, 0.75, 0.5};
        const auto glazed = [](double light) { return painted(Box::kHuskLight, Matter::kRough, light, 0.85); };
        add_dish(cup, {1.3, 2.45, 3.2, 0.34, 0.42, painted(Box::kDaub, Matter::kRough, 1.12, 0.75), glazed(1.3), painted(Box::kHusk, Matter::kRough, 0.95, 0.8), painted(Box::kDaubDark, Matter::kRough, 1.05, 1)}, to, [&] {
            // At its bottom stays a dark ring that no washing takes away.
            const double level = lerp(0.62, 2.8, full), wet = full > 0 ? lerp(1.2, 2.04, std::pow(full, 0.85)) : 0.85;
            cup.wall({{wet, level}, {0.01, level}}, full > 0 ? painted(Box::kUmber, Matter::kGlass, 0.5, 1) : painted(Box::kUmber, Matter::kRough, 0.95, 1), 0, 0, to);
        });
    }
    if (autumn || tea.pods <= 0) return;
    const int pods = kHeap[std::min(tea.pods, 4)];
    for (int i = 0; i < pods; i++) {
        // The lowest ones lie next to each other as they have slid off her arm, and the others across them. All of them are near enough that she need not get up.
        constexpr int kLayers[] = {0, 9, 16, 21, 25};
        int layer = 0;
        while (i >= kLayers[layer + 1]) layer++;
        const int first = kLayers[layer], many = std::min(pods, kLayers[layer + 1]) - first;
        const double row = (i - first + 0.5) / many - 0.5, turn = (layer % 2 ? -0.35 : 0.3) + 1.1 * (hash(i, 2, 527) - 0.5);
        add_pod({-65.9 + 1.3 * (hash(i, 1, 527) - 0.5), -60.6 + row * (4.9 - 0.9 * layer) * (many > 4 ? 1 : 0.7), z + 0.38 + 0.62 * layer}, turn + (hash(i, 8, 527) > 0.5 ? kPi : 0), 0.5 * (hash(i, 3, 527) - 0.5) * (layer > 0), i, 0.66 + 0.07 * layer + 0.2 * hash(i, 5, 527), to);
    }
    for (int i = 0; i < 3 + (kHeap[4] - pods) / 2; i++) {
        const double angle = i * 2.4, far = 0.62 * std::sqrt(static_cast<double>(i));
        add_husk({-55.3 + std::cos(angle) * far, -59.3 + std::sin(angle) * far * 0.8, z + 0.05 * i}, kTau * hash(i, 1, 528), 0.86 + 0.2 * hash(i, 2, 528), to);
    }
}

// --- What goes with her ----------------------------------------------------------------------------------------------

// Of thick clay, and small enough for one hand. A rope of straw lies round it, because it gets hot. The ember breathes through the slits in its lid.
void add_ember_pot(const Vector& at, bool glows, Modeller& to) {
    const double x = at.x, y = at.y, z = at.z;
    const auto fired = [](double light, double foot) { return painted(Box::kDaubDark, Matter::kRough, light, foot); };
    to.turned(x, y, {{1.7, z}, {2.5, z + 0.9}, {2.75, z + 2.2}, {2.4, z + 3.4}, {2.1, z + 3.8}, {0, z + 3.8}}, fired(0.9, 0.7), 0.95);
    for (const double up : {1.5, 2.25}) to.cord(oval({x, y}, 2.72, 2.58, 18), z + up, 0.42, straw(up > 2 ? 0.82 : 0.68), true);
    // Its lid is dark with soot towards the middle. Three slits are cut into it, side by side.
    to.turned(x, y, {{2.3, z + 3.7}, {2.4, z + 4.1}, {1.9, z + 4.5}, {0, z + 4.7}}, fired(0.72, 0.9), 0.95);
    to.plate(oval({x, y}, 1.75, 1.6, 16), {x, y}, z + 4.3, z + 4.78, 0.2, painted(Box::kSootyStone, Matter::kRough, 0.62, 1));
    for (int i = -1; i <= 1; i++) {
        const double half = i ? 0.75 : 1.05;
        to.rod({{{x + 0.85 * i, y - half, z + 4.78}, 0.2}, {{x + 0.85 * i, y + half, z + 4.78}, 0.2}}, glows ? painted(Box::kEmber, Matter::kFire, 1.0, 1) : painted(Box::kCoal, Matter::kEarth, 0.35, 1));
    }
    // One lifts it by a loop of clay at its edge, where it stays cool.
    to.rod({{{x + 1.5, y + 1.3, z + 4.3}, 0.3}, {{x + 2.0, y + 1.7, z + 5.2}, 0.32}, {{x + 2.4, y + 2.0, z + 4.2}, 0.3}}, fired(0.95, 1));
}

// As long as an arm, for reed and for boughs. So many years on the whetstone have made its blade narrow in the middle. `at` is its hook, which stays when the knife has gone.
void add_long_knife(const Vector& at, bool is_there, Modeller& to) {
    const double x = at.x, y = at.y, z = at.z;
    to.rod({{{x + 3, y, z + 0.3}, 0.5}, {{x, y, z}, 0.45}, {{x - 0.5, y, z + 1.3}, 0.35}}, iron(0.9));
    if (!is_there) return;
    to.cord(oval({x, y + 0.5}, 0.55, 0.4, 10), z - 0.5, 0.16, straw(0.8), true);
    to.rod({{{x, y + 0.5, z - 0.8}, 0.62}, {{x + 0.15, y + 0.5, z - 3}, 0.72}, {{x, y + 0.5, z - 5}, 0.66}}, wood(Box::kPlankDark, 0.95, 1));
    for (int i = 0; i < 4; i++) to.ball({x + 0.1, y + 0.5, z - 1.9 - 0.62 * i}, {0.82, 0.82, 0.36}, cloth(Box::kWrap, 0.8 + 0.1 * (i % 2)));  // bound with a strip of an old wrap
    const auto blade = [&](double from, double till, double front, const Paint& paint) {  // from its back, 0, to its edge, 1
        to.surface(1, 14, paint, [=](double across, double way) {
            const double worn = 1.75 - 0.5 * std::sin(kPi * clamp(way * 1.25, 0, 1)), tip = smooth(0.76, 1, way), back = 1.5 * tip * tip, edge = lerp(worn, 1.55, tip);
            return Vector{x - 0.85 + lerp(back, edge, lerp(from, till, across)), y + front, z - 5 - 11.5 * way};
        });
    };
    blade(0, 1, 0.55, painted(Box::kDullSteel, Matter::kIron, 1.5, 1)), blade(0.76, 1, 0.62, painted(Box::kPaleSteel, Matter::kSteel, 1.0, 1));
    to.rod({{{x - 0.75, y + 0.5, z - 5}, 0.2}, {{x - 0.75, y + 0.5, z - 13.5}, 0.17}}, painted(Box::kDarkIron, Matter::kIron, 0.9, 1));  // its back
}

// --- The ground ------------------------------------------------------------------------------------------------------

Tone worn_yard(double x, double y, const Tone& ground) {
    Tone now = ground;
    // The end of the leaf has scraped a quarter of a ring into the earth, deepest where it drags on the last piece.
    const double far = length(x - Gate::kLine, y - Gate::kHinge), around = std::atan2(y - Gate::kHinge, Gate::kLine - x);
    if (around > -0.05 && around < kPi / 2 + 0.06 && x < Gate::kLine + 4) {
        const double off = far - (Gate::kLeaf + 0.4) + 1.6 * (noise(x / 9, y / 9, 513) - 0.5), drags = lerp(0.35, 1, smooth(0, 1.3, around)), much = drags * (0.55 + 0.45 * noise(x / 4, y / 4, 514));
        now = mix(now, now * 0.74, much * (1 - smooth(0.8, 4.2, std::fabs(off))));
        now = mix(now, now * (1.1 + 0.16 * noise(x / 1.7, y / 1.7, 522)), much * (1 - smooth(0.8, 3.2, std::fabs(off - 5.6))));  // and what it has pushed aside
    }
    // Where she stands at the block the earth is dark with small stuff.
    const double chips = length((x - kWoodPile.x - 23) / 1.5, y - kWoodPile.y + 2);
    if (chips < 19) {
        now = mix(now, tone(0x7A5A3A), 0.35 * (1 - smooth(6, 19, chips)));
    }
    return now;
}

}  // namespace reclaim
