#include "game/look/small_things.h"

#include "game/look/home_things.h"

#include <algorithm>
#include <cmath>

#include "game/look/things.h"
#include "game/look/trees.h"
#include "view/loose_bodies.h"
#include "view/modeller.h"
#include "view/paint_box.h"
#include "view/solids.h"

namespace reclaim {

using namespace beyond;

namespace {

using Box = PaintBox;
using Paint = Modeller::Paint;

ModelSpace space_at(const Vector& at, const Turn& turn = {}, double size = 1) {
    ModelSpace space;
    space.corner = at, space.right = turned(Vector{size, 0, 0}, turn), space.down = turned(Vector{0, size, 0}, turn), space.out = turned(Vector{0, 0, size}, turn);
    space.whole = true;
    return space;
}

}  // namespace

// Of four trees: pointed, round, long and narrow, and with lobes. What has lain there for long is brown and has rolled up.
void add_fallen(const Vector& at, const Turn& turn, double size, double look, bool autumn, Corners& to) {
    struct Kind {
        double wide, high, stalk;
        Box::Colour summer[4], autumn[4];  // the green of the trees that lose them too early, and rust and ochre with a last bit of green
    };
    constexpr Kind kKinds[] = {{0.58, 1, 0.6, {Box::kDarkReed, Box::kMossStone, Box::kOlive, Box::kBark}, {Box::kDarkGold, Box::kPlankDark, Box::kThatchDark, Box::kOchre}},
                               {0.80, 0.84, 0.9, {Box::kMossStone, Box::kDarkReed, Box::kOlive, Box::kThatchDark}, {Box::kOlive, Box::kThatchDark, Box::kDullGold, Box::kDarkGold}},
                               {0.27, 1.25, 0.3, {Box::kThatchDark, Box::kDarkReed, Box::kOlive, Box::kBark}, {Box::kThatchDark, Box::kOlive, Box::kThatchOld, Box::kDarkGold}},
                               {0.66, 1.1, 0.4, {Box::kDarkReed, Box::kMossStone, Box::kOlive, Box::kBark}, {Box::kPlankDark, Box::kOchre, Box::kDarkGold, Box::kUmber}}};
    const auto own = [&](double times) { return look * times - std::floor(look * times); };
    const int which = std::min(static_cast<int>(look * 4), 3);
    const Kind& kind = kKinds[which];
    const bool is_old = own(29) < 0.28;
    const size_t first = to.size();
    Modeller leaf(space_at(at, turn, size * (is_old ? 0.85 : 1)), true, to);
    const double curl = is_old ? 0.75 + 0.35 * own(53) : 0.08 + 0.34 * own(53), bent = 0.5 * (own(17) - 0.5);
    const size_t tone = static_cast<size_t>(own(13) * 3.99);
    const Paint paint = painted(is_old ? (autumn ? Box::kBrown : Box::kThatchDark) : autumn ? kind.autumn[tone] : kind.summer[tone], Matter::kLeaves, (is_old ? 0.62 : 0.82) * (autumn ? 0.56 : 1) + (autumn ? 0.24 : 0.34) * own(71), 1);
    // Along its rib from the stalk to the tip. Both halves rise from that, and its tip bends up.
    leaf.surface(2, which == 3 ? 7 : 4, paint, [&](double across, double along) {
        const double side = across * 2 - 1, lobes = which == 3 ? 0.78 + 0.22 * std::cos(along * kTau * 3 + kPi) : 1;
        const double wide = kind.wide * lobes * std::pow(std::sin(kPi * std::pow(along * 0.94 + 0.03, 0.8)), 0.8);
        return Vector{side * wide * (1 - 0.35 * std::min(curl, 1.0)) + bent * along * along, (along * 2 - 1) * kind.high, curl * (std::fabs(side) * wide * 1.3 + (along - 0.4) * (along - 0.4) * 1.5)};
    });
    leaf.rod({{{0, -0.9 * kind.high, curl * 0.3}, 0.07}, {{0.12, -0.9 * kind.high - kind.stalk, curl * 0.6}, 0.05}}, painted(Box::kUmber, Matter::kWood));
    go_around(to, first);
}

void add_clod(const Vector& at, const Turn& turn, double size, double look, Corners& to) {
    const size_t first = to.size();
    Modeller clod(space_at(at, turn, size), false, to);
    Outline around;
    for (int i = 0; i < 6; i++) {
        const double way = kTau * (i + 0.6 * hash(look * 97, i, 617)) / 6, far = 0.62 + 0.50 * hash(look * 97, i, 619);
        around.push_back({std::cos(way) * far, std::sin(way) * far * 0.75});
    }
    // A plate of dry crust: pale on top, and dark and damp where it lay on somebody
    clod.rock(around, {0.05, 0, 0.42}, 0, 0.38, painted(Box::kUmber, Matter::kRough, 0.42, 0.9));
    for (Dot& corner : around) corner = {corner.x * 0.94, corner.y * 0.94};
    clod.rock(around, {0.05, 0, 0.60}, 0.40, 0.54, painted(Box::kDaub, Matter::kRough, 0.80, 0.9));
    const auto crack = [&](const Vector& from, const Vector& way) { clod.rod({{from, 0.05}, {way, 0.02}}, painted(Box::kUmber, Matter::kRough, 0.25, 0.9)); };
    crack({-0.6, 0.2, 0.55}, {-0.24, -0.06, 0.59}), crack({-0.24, -0.06, 0.59}, {0.06, 0.08, 0.60}), crack({0.06, 0.08, 0.60}, {0.5, -0.24, 0.56}), crack({-0.24, -0.06, 0.59}, {-0.1, -0.42, 0.55});
    go_around(to, first);
}

void add_pebble(const Vector& at, const Turn& turn, double size, double look, Corners& to) {
    const size_t first = to.size();
    Modeller stone(space_at(at, turn, size), true, to);
    stone.ball({0, 0, 0}, {1.0, 0.84, 0.66 + 0.2 * look}, painted(look > 0.5 ? Box::kBoulder : Box::kBoulderLight, Matter::kRough, 1, 0.8));
    go_around(to, first);
}

void add_sod(const Vector& at, const Turn& turn, double size, double look, bool green, Corners& to) {
    const size_t first = to.size();
    const auto own = [&](int which) { return hash(look * 97, which, 613); };
    Modeller sod(space_at(at, turn, size), false, to);
    const Paint earth = painted(Box::kUmber, Matter::kRough, 0.46, 0.8), root = painted(Box::kBark, Matter::kRough, 0.8, 0.9);
    const Paint turf = painted(green ? Box::kDarkReed : Box::kOlive, Matter::kLeaves, 0.62, 0.7), blade = painted(green ? Box::kReed : Box::kThatchDark, Matter::kLeaves, 0.80, 0.6);
    Outline around;  // a thick lump with corners, as it breaks
    for (int i = 0; i < 7; i++) {
        const double way = kTau * (i + 0.5 * own(40 + i)) / 7, far = 0.82 + 0.26 * own(60 + i);
        around.push_back({std::cos(way) * far, std::sin(way) * far * 0.8});
    }
    const auto below = [&] {
        sod.leaning({0, 0, 0}, -kPi / 2).rock(around, {0.1, 0.05, 0.62}, 0, 0.34, earth);
        for (int i = 0; i < 3; i++) {
            const double way = kTau * (i + own(i)) / 3, far = 0.2 + 0.4 * own(10 + i);
            sod.rod({{{std::cos(way) * far, std::sin(way) * far * 0.8, -0.4}, 0.13}, {{std::cos(way) * far * 0.9, std::sin(way) * far * 0.7, -0.58 - 0.16 * own(20 + i)}, 0.07}}, root);
        }
    };
    const auto above = [&] {
        sod.rock(around, {0, 0, 0.42}, 0, 0.26, turf);
        for (int i = 0; i < 18; i++) {  // a fringe all around and not some single ones, which would be legs
            const double way = kTau * (i + 0.8 * own(130 + i)) / 18, far = 0.85 * std::sqrt(own(150 + i)), x = std::cos(way) * far, y = std::sin(way) * far * 0.8, high = 0.22 + 0.22 * own(170 + i), out = 0.16 + 0.12 * own(190 + i);
            sod.surface(1, 2, blade, [&](double side, double along) {
                const double wide = 0.20 * (1 - 0.8 * along) * (side * 2 - 1);
                return Vector{x + std::cos(way) * out * along * along - std::sin(way) * wide, y + std::sin(way) * out * along * along + std::cos(way) * wide, 0.25 + high * along};
            });
        }
    };
    // What we see of it comes last.
    if (dot(turned(Vector{0, 0, 1}, turn), Modeller::kViewer) > 0) below(), above();
    else above(), below();
    go_around(to, first);
}

void add_coal(const Vector& at, const Turn& turn, double size, Corners& to) {
    const size_t first = to.size();
    Modeller coal(space_at(at, turn, size), true, to);
    coal.ball({0, 0, 0}, {1, 0.8, 0.8}, painted(Box::kHottestGlow, Matter::kFire, 1, 1));
    go_around(to, first);
}

void add_jar(const Vector& at, Corners& to) {
    const size_t first = to.size();
    Modeller jar(space_at(at), true, to);
    add_ash_jar({0, 0, 0}, true, jar);
    go_around(to, first);
}

void add_stool(const Vector& at, Corners& to) {
    const size_t first = to.size();
    Modeller stool(space_at(at), true, to);
    // Its legs stand wide apart, so that a dog has room under it. They end below the seat: three ends on top of it look like a face from above.
    const Paint leg = painted(Box::kPlankDark, Matter::kWood, 0.85, 0.75);
    constexpr Point kFeet[] = {{0.3, -5.0}, {-6.0, 3.4}, {5.9, 3.6}};
    for (const Point& foot : kFeet) stool.rod({{{foot.x, foot.y, 0}, 0.72}, {{foot.x * 0.55, foot.y * 0.55, 6.8}, 0.95}}, leg);
    // Two boards beside each other, sawn round by hand. After the legs, or they would lie over it
    constexpr int kAround = 9;
    constexpr double kTurned = 0.35, kGap = 0.12;
    for (const int side : {0, 1}) {
        Outline board;
        for (int i = 0; i <= kAround; i++) {
            const double angle = kTurned + kPi * side + kPi * i / kAround, wide = 5.3 + 0.45 * hash(i, side, 524);
            board.push_back({std::cos(angle) * wide - std::sin(kTurned) * (side ? -kGap : kGap), std::sin(angle) * wide * 0.86 + std::cos(kTurned) * (side ? -kGap : kGap)});
        }
        stool.plate(board, {0, side ? -2.2 : 2.2}, 6.5, side ? 7.7 : 7.85, 0.35, painted(Box::kPlankDark, Matter::kWood, side ? 0.95 : 1.05, 0.8));
    }
    go_around(to, first);
}

// Bent canes that go into the ground again, with hooks as long as a finger.
void add_thorns(const Growth& one, double there, double z, Corners& to) {
    const size_t first = to.size();
    Modeller at(space_at({one.x, one.y, z}), true, to);
    const int canes = 6 + static_cast<int>(one.r / 3);
    const Paint bark = painted(Box::kUmber, Matter::kWood, 0.8, 0.8, kGrownUp), hook = painted(Box::kThatch, Matter::kBone, 1.1, 1);
    for (int i = 0; i < canes; i++) {
        const auto own = [&](int which) { return hash(one.x * 3 + i, one.y * 3 + which, 301); };
        // Those behind come first.
        const double y = one.r * 0.72 * ((i + 0.5) / canes * 2 - 1), half = std::sqrt(std::max(one.r * one.r - y * y / 0.52, 9.0)) * (0.65 + 0.35 * own(1)), high = (9 + 8 * own(2)) * there;
        const double lean = (own(3) - 0.5) * 7, x = (own(4) - 0.5) * one.r * 0.7, side = own(5) > 0.5 ? 1 : -1;
        std::vector<Modeller::Knot> cane;
        const auto place = [&](double part) { return Vector{x + side * half * (part * 2 - 1) * there, y + lean * std::sin(kPi * part), high * std::sin(kPi * std::pow(part, 0.8)) + 0.1}; };
        for (int k = 0; k <= 7; k++) cane.push_back({place(k / 7.0), (1.5 - 0.8 * k / 7.0) * (0.4 + 0.6 * there)});
        for (int k = 1; k < 7; k++) {
            const Vector from = place(k / 7.0 + 0.04 * own(10 + k));
            const double way = k % 2 ? 1 : -1;
            at.rod({{from, 0.75 * there}, {from + Vector{side * 1.2, way * 0.9, 3.4} * there, 0.08}}, hook);
        }
        at.rod(cane, bark);
    }
    go_around(to, first);
}

// Six pale petals out of the ash, and a heart that glows.
void add_lily(const Growth& one, double there, double z, Corners& to) {
    const size_t first = to.size();
    Modeller at(space_at({one.x, one.y, z}, {}, 0.55 + 0.45 * there), true, to);
    const double open = smooth(0.35, 1, there), high = 8.5 * there;
    const Paint green = painted(Box::kLeaf, Matter::kLeaves, 0.72, 0.6), pale = painted(Box::kLinen, Matter::kLeaves, 1.1, 0.95), blush = painted(Box::kPaleAmethyst, Matter::kLeaves, 1.05, 0.95);
    for (int i = 0; i < 4; i++) {
        const double angle = -kPi / 2 + kTau * (i + 0.5) / 4 + one.look, across = std::cos(angle), down = std::sin(angle);
        at.surface(2, 4, green, [&](double side, double along) {
            const double wide = 1.5 * std::sin(kPi * (0.12 + 0.85 * along)), far = 7.5 * along * there;
            return Vector{across * far - down * (side * 2 - 1) * wide, (down * far + across * (side * 2 - 1) * wide) * 0.8, 4.2 * std::sin(kPi * along * 0.75) * there + 0.2};
        });
    }
    at.rod({{{0, 0, 0}, 0.8}, {{0.5, 0, high * 0.6}, 0.65}, {{0, 0, high}, 0.7}}, green);
    for (const bool is_front : {false, true}) {
        for (int i = 0; i < 6; i++) {
            const double angle = -kPi / 2 + kTau * i / 6 + one.look * 6, across = std::cos(angle), down = std::sin(angle);
            if ((down > 0) != is_front) continue;
            at.surface(2, 4, i % 2 ? pale : blush, [&](double side, double along) {
                const double wide = 2.0 * std::sin(kPi * (0.08 + 0.9 * std::pow(along, 0.8))), far = (1.5 + 5.0 * open) * along;
                return Vector{across * far - down * (side * 2 - 1) * wide, (down * far + across * (side * 2 - 1) * wide) * 0.85, high + (6.4 - 3.2 * open) * std::sin(kPi * along * 0.6)};
            });
        }
        if (!is_front) at.ball({0, 0.2, high + 1.6}, {1.5, 1.4, 1.5}, painted(Box::kGlow, Matter::kFire));
    }
    go_around(to, first);
}

namespace {

// A round leaf on the water with a cut to its middle, and a rim that stands up. `up`: how high it lies. `wilts`: from 0 to 1, how far it has gone. It gets yellow and brown from
// its rim, and there it hangs into the water first, here more and there less. `sunk`: how much of it the water has closed over, from the rim as well
void add_round_leaf(Modeller& to, double x, double y, double r, double turned, double up, double rim, const Paint& paint, const Paint& vein, double wilts = 0, double sunk = 0) {
    constexpr double kCut = 0.34;
    const auto place = [&](double around, double out) {
        const double angle = turned + kCut / 2 + (kTau - kCut) * around, wavy = 1 + 0.035 * std::sin(angle * 5 + turned * 3), far = r * out * wavy;
        const double hangs = wilts * smooth(0.45, 1, out) * (1.1 + 0.7 * std::sin(angle * 3 + turned * 5));
        return Vector{x + std::cos(angle) * far, y + std::sin(angle) * far / 1.3, up + 0.25 * std::sin(out * kPi) + rim * smooth(0.86, 1, out) - hangs};
    };
    // Where the water, the brown and the yellow end. No two places of a rim are equally far.
    const auto own = [&](double around, double waves, double which) { return std::sin(around * kTau * waves + turned * which); };
    const auto dry = [&](double around) { return std::clamp(1.12 - 1.2 * sunk + 0.10 * std::min(1.0, 4 * sunk) * own(around, 2, 3), 0.004, 1.0); };
    const auto wilted = [&](double around) { return 1 - wilts * (0.36 + 0.13 * own(around, 2, 7) + 0.07 * own(around, 7, 11)); };
    const auto brown = [&](double around) { return std::min(dry(around), wilted(around)); };
    const auto yellow = [&](double around) { return std::max(0.002, brown(around) - wilts * (0.17 + 0.07 * own(around, 3, 5))); };
    to.surface(24, 5, paint, [&](double across, double below) { return place(across, yellow(across) * (1 - below * 0.999)); });
    if (wilts > 0) {
        to.surface(24, 2, painted(Box::kThatchOld, Matter::kLeaves, 0.60, 0.9), [&](double across, double below) { return place(across, lerp(brown(across), yellow(across), below)); });
        to.surface(24, 2, painted(Box::kPlankDark, Matter::kLeaves, 0.60, 0.9), [&](double across, double below) { return place(across, lerp(dry(across), brown(across), below)); });
    }
    if (sunk > 0) {  // Below the water it is as brown and as green as before, but darker, and the lake is over it.
        to.surface(24, 2, painted(Box::kSunkenBrown, Matter::kLeaves, 0.60, 0.9), [&](double across, double below) { return place(across, lerp(1, std::max(dry(across), wilted(across)), below)); });
        to.surface(24, 3, painted(Box::kSunkenGreen, Matter::kLeaves, 0.60, 0.9), [&](double across, double below) { return place(across, lerp(std::max(dry(across), wilted(across)), dry(across), below)); });
    }
    for (int i = 0; i < 9 && sunk < 0.7; i++) {
        const double around = (i + 0.5) / 9, far = std::min(1.0, dry(around));
        to.rod({{place(around, 0.05 * far) + Vector{0, 0, 0.1}, r * 0.030}, {place(around, 0.5 * far) + Vector{0, 0, 0.1}, r * 0.022}, {place(around, 0.88 * far) + Vector{0, 0, 0.05}, r * 0.008}}, vein);
    }
}

}  // namespace

void add_pad(const Leaf& leaf, double turned, Corners& to) {
    const size_t first = to.size();
    Modeller at(space_at({leaf.x, leaf.y, 0}), true, to);
    constexpr Box::Colour kGreens[] = {Box::kGreen, Box::kMossStone, Box::kGreen};
    const Box::Colour green = kGreens[static_cast<size_t>(leaf.look) % 3];
    add_round_leaf(at, 0, 0, leaf.r, turned, 0.5, 2.0, painted(green, Matter::kLeaves, 0.50, 0.7), painted(Box::kPaleMossStone, Matter::kLeaves, 0.62, 1));
    go_around(to, first);
}

void add_raft(const Growth& one, double there, double wilts, double sunk, Corners& to) {
    const size_t first = to.size();
    Modeller at(space_at({one.x, one.y, -3.2 * sunk}), true, to);
    const Paint root = painted(sunk > 0.25 ? Box::kSunkenBrown : Box::kDriftDark, Matter::kWood, 0.8, 0.8, kGrownUp), green = painted(Box::kGreen, Matter::kLeaves, 0.62, 0.9), vein = painted(Box::kPaleMossStone, Matter::kLeaves, 0.66, 1);
    // Roots that cross each other below the leaves, each its own way
    for (int i = 0; i < 4; i++) {
        const auto own = [&](int which) { return hash(one.x + i * 7, one.y + which, 311); };
        const double angle = kPi * (i + own(1)) / 4, half = one.r * (0.8 + 0.3 * own(2)) * there, across = std::cos(angle) * half, down = std::sin(angle) * half * 0.75, bent = 4 * (own(3) - 0.5);
        at.rod({{{-across, -down, 0.1}, 0.4}, {{-across * 0.35 + bent, -down * 0.35, 0.8}, 0.95}, {{across * 0.4 - bent, down * 0.4, 0.7}, 0.85}, {{across, down, 0.1}, 0.3}}, root);
    }
    for (int i = 0; i < 4; i++) {
        const double angle = one.look * 9 + i * 1.7, far = one.r * 0.46;
        // One of them begins, and the others follow.
        const double its = smooth(0.12 * i, 0.64 + 0.12 * i, wilts);
        add_round_leaf(at, std::cos(angle) * far, std::sin(angle) * far * 0.7, one.r * (0.40 + 0.18 * hash(one.x, one.y, 320 + i)) * there, angle, 1.5 - 0.7 * wilts, 0.5 * (1 - its), green, vein, its, sunk);
    }
    go_around(to, first);
}

void add_hedge(const Growth& one, double there, double z, Corners& to) {
    const Tree tree = bush(one.r / 9.5, false);
    const Plant plant = grow_tree(tree, static_cast<int>(one.look * kTreeVariants) % kTreeVariants);
    const size_t first = to.size();
    const int number = static_cast<int>(one.look * PlantCorner::kBoughs) % PlantCorner::kBoughs;
    plant_there(plant.foot, one.x - tree.middle, one.y + 4, z, false, number, to);
    plant_there(plant.crown, one.x - tree.middle, one.y + 4, z, false, number, to);
    unfold(to, first, there, one.look * 50);
}

}  // namespace reclaim
