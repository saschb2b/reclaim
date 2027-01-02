#include "game/look/her_room.h"

#include <algorithm>
#include <cmath>

#include "game/look/home_things.h"
#include "game/rules/indoors.h"
#include "view/hour_rooms.h"
#include "view/paint_box.h"
#include "view/solids.h"
#include "view/village_models.h"

namespace reclaim {

using namespace beyond;

namespace {

using Box = PaintBox;
using Paint = Modeller::Paint;
using In = Indoors;

constexpr double kHigh = 31, kSill = 5;                     // the walls, and what is left of the front one
constexpr double kInner = In::kHalf - In::kThick, kBack = -80, kWindow = -60;  // the middle of the window
constexpr double kMouth = -16;                               // and that of the hearth

Paint clay(double light = 1, double foot = 0.72) { return painted(Box::kDaub, Matter::kPlaster, light, foot); }
Paint dark_clay(double light = 1) { return painted(Box::kDaubDark, Matter::kPlaster, light, 0.8); }
Paint wood(Box::Colour colour, double light = 1, bool upright = false) { return painted(colour, Matter::kWood, light, 0.75, upright ? kGrownUp : 0); }
Paint stone(Box::Colour colour, double light = 1) { return painted(colour, Matter::kRough, light, 0.62); }
Paint wool(Box::Colour colour, double light = 1) { return painted(colour, Matter::kCloth, light, 0.7); }

// A wall from above and from the south. Its edges are as round as clay gets them, and its top, on which the roof rests, lies in the dark.
void add_wall(double left, double back, double right, double front, Modeller& to, double high = kHigh) {
    to.block({left, back, 0}, {right, front, high}, 2.6, clay(0.92, 0.62));
    to.plate(rounded(left + 0.8, back + 0.8, right - 0.8, front - 0.8, 2.4), {(left + right) / 2, (back + front) / 2}, high - 0.6, high + 0.3, 0.3, painted(Box::kDaubDark, Matter::kEarth, 0.34));
}

// Wood that has lain in the lake: grey, bent, and thicker at one end. It carries the rafter that begins on it.
void add_post(double x, double y, double own, Modeller& to) {
    const double bend = 1.6 * (hash(own, 1, 401) - 0.5), lean = 1.4 * (hash(own, 2, 401) - 0.5);
    to.rod({{{x, y, 0}, 2.3}, {{x + bend, y + 0.3, kHigh * 0.45}, 1.9}, {{x + lean, y, kHigh - 2}, 1.7}}, wood(hash(own, 3, 401) > 0.5 ? Box::kDrift : Box::kDriftDark, 1.0, true));
    to.ball({x + bend * 0.8, y + 1.6, kHigh * (0.3 + 0.3 * hash(own, 4, 401))}, {0.9, 0.5, 1.2}, wood(Box::kDriftDark, 0.8));  // where a bough was
    to.rod({{{x + lean, y, kHigh - 2}, 1.7}, {{x + lean * 1.4, y - 5, kHigh + 7}, 1.4}}, wood(Box::kDriftDark, 0.42));
}

// The warm strip of the evening begins at a dark of 0.46, is at its strongest at 0.58 and has gone at 0.72.
Box::SkyHour sky_of(const Look& look) {
    const double dark = look.pane / 20.0;
    if (look.autumn) return Box::kColdMorning;
    return dark < 0.33 ? Box::kByDay : dark < 0.46 ? Box::kLate : dark < 0.53 ? Box::kWarmBegins : dark < 0.63 ? Box::kWarmest : dark < 0.73 ? Box::kWarmGoes : Box::kAtNight;
}

void add_window(const Look& look, Modeller& to) {
    const double left = kWindow - 11, right = kWindow + 11, low = 11, high = 25, y = kBack + 0.4;
    to.block({left - 2, y - 0.6, low - 2}, {right + 2, y + 1.2, high + 2}, 0.8, wood(Box::kDriftDark, 0.95));
    // The pane is horn and skin, so one sees the hour in it and nothing else.
    constexpr int kRows = Box::kSkyRows;
    const auto sky = [&](int row) { return painted(Box::of_sky(sky_of(look), row), Matter::kFire, 0, 1); };
    for (int i = 0; i < kRows; i++) to.block({left, y, lerp(low, high, Box::sky_up(i))}, {right, y + 1.5, lerp(low, high, Box::sky_up(i + 1))}, 0, sky(i));
    // One thin cloud. The last light still reaches it from below.
    for (const int layer : {0, 1}) {
        to.surface(18, 2, sky(layer ? 8 : 12), [&](double across, double down) {
            const double thick = std::pow(std::sin(kPi * across), 0.7) * (layer ? 0.28 : 0.55) * (0.5 + noise(across * 7, layer, 571)), drifts = 0.5 * (noise(across * 4, 3, 572) - 0.5);
            return Vector{lerp(left + 2.4 + 1.6 * layer, right - 7.5 - 2.2 * layer, across), y + 1.56 + 0.04 * layer, 20.3 + 1.1 * across + drifts - 0.18 * layer + thick * (0.5 - down)};
        });
    }
    for (const double x : {kWindow - 3.7, kWindow + 3.7}) to.block({x - 0.5, y + 1.0, low}, {x + 0.5, y + 2.2, high}, 0.3, wood(Box::kDriftDark, 0.8));
    to.block({left, y + 1.0, (low + high) / 2 - 0.5}, {right, y + 2.2, (low + high) / 2 + 0.5}, 0.3, wood(Box::kDriftDark, 0.8));
    to.block({left - 3, y, low - 3.4}, {right + 3, y + 4.6, low - 1.6}, 0.8, wood(Box::kPlank, 0.9));  // a sill to put something on
    if (!look.autumn) add_ash_jar({-49.4, -76.6, low - 1.6}, false, to);  // It stands there with something else in it, as long as she is there.
}

void add_hearth(const Look& look, Modeller& to) {
    const double half = 16, face = In::kFace;
    // The breast of the hearth stands in the wall and goes up into the dark. Field stones frame its mouth.
    to.block({kMouth - half, face - 14, 0}, {kMouth + half, face - 12, 24}, 0.6, painted(Box::kSootyStone, Matter::kRough, 0.7, 0.9));  // its sooty back
    for (const int side : {-1, 1}) {
        double z = 0;
        for (int i = 0; i < 5; i++) {
            const double high = 4.6 + 1.4 * hash(i, side, 402), wide = 4.4 + 1.6 * hash(i, side, 403), x = kMouth + side * (half - 2.6);
            to.block({x - wide / 2 - 0.4, face - 13, z}, {x + wide / 2 + 0.4, face + 1.6, z + high}, 1.5, stone(hash(i, side, 404) > 0.55 ? Box::kBoulder : hash(i, side, 405) > 0.4 ? Box::kBoulderDark : Box::kBoulderLight, 0.8 + 0.2 * hash(i, side, 406)));
            z += high - 0.5;
        }
    }
    // The hearthstone, flat and worn, with its ashes swept into a heap
    to.plate(rounded(kMouth - half + 0.5, face - 12, kMouth + half - 0.5, -56.4, 3.4), {kMouth, face - 2}, 0, 2.0, 1.0, stone(Box::kBoulderDark, 0.9));
    to.plate(oval({kMouth, face - 5}, 9.4, 5.0, 16), {kMouth, face - 5}, 1.8, 2.9, 0.8, painted(look.autumn ? Box::kAsh : Box::kCoal, Matter::kEarth, look.autumn ? 1.05 : 0.9));
    // Peats stand against each other, as one lays them so that they last the night
    const Paint peat = painted(look.autumn ? Box::kAsh : Box::kCoal, Matter::kEarth, look.autumn ? 0.8 : 1);
    for (int i = 0; i < (look.autumn ? 3 : 5); i++) {
        const double x = kMouth - 5 + 2.6 * i, lean = i < 2 ? 1.6 : i > 2 ? -1.6 : 0;
        if (look.autumn) to.block({x - 1.4, face - 6 - i % 2, 2.4}, {x + 1.8, face - 3 - i % 2, 4.2}, 0.8, peat);
        else to.rod({{{x, face - 4.5, 2.4}, 1.5}, {{x + lean, face - 6, 7.4}, 1.2}}, peat);
    }
    if (!look.autumn) to.plate(oval({kMouth, face - 4.6}, 6.0, 3.0, 14), {kMouth, face - 4.6}, 2.6, 3.4, 0.4, painted(Box::kEmber, Matter::kFire, 0.9));
    // A kettle on a hook, over the fire and to the side of its light
    to.rod({{{kMouth + 6, face - 7, 24}, 0.4}, {{kMouth + 6, face - 7, 17}, 0.4}}, painted(Box::kDarkIron, Matter::kIron));
    to.ball({kMouth + 6, face - 7, 14}, {3.8, 3.4, 3.4}, painted(Box::kDarkIron, Matter::kIron));
    // One stone from the lake lies over all of it.
    to.block({kMouth - half - 3, face - 12, 22}, {kMouth + half + 3, face + 2.6, 27.6}, 2.0, stone(Box::kBoulder, 0.86));
    to.block({kMouth - half + 1, face - 12, 27}, {kMouth + half - 1, face + 0.6, kHigh + 8}, 2.4, clay(0.66, 0.95));
}

// A bed in the wall, with its quilt and the wool that one draws before it
void add_bed(double left, double right, bool is_hers, bool has_quilt, bool has_child, Modeller& to) {
    const double back = kBack + 1, front = In::kFace;
    to.block({left, back, 0}, {right, front - 0.4, 5}, 0.8, wood(Box::kPlankDark, 0.9));
    to.block({left + 1, back + 1, 4}, {right - 1, front - 1.2, 8}, 1.8, wool(Box::kGreyLinen, 0.85), 0.8);
    // The pillow is full of chaff, with a hollow where a head lies every night.
    constexpr int kPillow = 16;
    to.lit_surface(kPillow, kPillow, painted(Box::kLinen, Matter::kCloth, 0.94, 1), false, [&](int column, int row) -> Modeller::Lit {
        const double across = column / double(kPillow), way = row / double(kPillow), full = std::pow(std::max(0.0, 16 * across * (1 - across) * way * (1 - way)), 0.42), px = lerp(left + 1.3, left + 9.2, across), py = lerp(back + 1.2, front - 2.6, way);
        const double hollow = std::exp(-(std::pow((across - 0.66) / 0.36, 2) + std::pow((way - 0.55) / 0.3, 2))), creases = noise(px / 1.5 + py / 3, py / 2.2, 565 + is_hers) - 0.5;
        const double pulled = 0.7 * (1 - full) * (noise(px / 1.3 + py / 1.9, 1, 566) - 0.5);  // The cloth pulls towards its seams.
        return {{px + pulled, py + pulled, 7.2 + full * (3.7 - 1.0 * hollow + 1.1 * creases)}, (0.66 + 0.4 * full) * (1 - 0.16 * hollow) * (1 + 0.5 * creases)};
    });
    // The quilt is of patches of what the two of them have worn.
    constexpr Box::Colour kHers[] = {Box::kTent, Box::kDaubDark, Box::kTentDark, Box::kHuskLight}, kChild[] = {Box::kHuskLight, Box::kTent, Box::kLichen, Box::kDaub};
    constexpr int kAcross = 5, kDown = 3, kFine = 7;
    const double from = left + (has_child ? 11 : 9.6), till = right - 0.6;
    // Over the child it lies like a low hill, the highest above the hands on the chest. It gets lower towards the knees, rises once
    // more over the feet, and goes only halfway down the bed: that is how small she is. Otherwise it has the unevenness of the straw.
    const auto lies = [&](double x, double y) {
        const double down = x - from, aside = y - (front - 8.1 + 0.9 * std::sin(down / 4.2));  // She lies a little curled.
        const double along = has_child ? 3.0 * (1 - 0.5 * smooth(2, 6.5, down)) * (1 - smooth(9.3, 11.6, down)) + 0.9 * std::exp(-std::pow((down - 8.7) / 1.3, 2)) : 0;
        return 8.6 + along * std::exp(-std::pow(std::abs(aside) / lerp(3.9, 2.9, smooth(1, 7.5, down)), 2.6)) + (has_child ? 0 : 0.9) * std::max(0.0, 1 - std::pow((y - front + 8.1) / 6.9, 2));
    };
    const auto way_in = [&](double x) { return smooth(from, from + 3, x) * (1 - smooth(till - 3, till, x)); };
    // Gran's hand lies on it, where the figures lay it too (10.1 high), and it has stroked the folds away there.
    const auto stroked = [&](double x, double y) { return has_child ? 1 - std::exp(-(std::pow((x - left - 15.4) / 2.4, 2) + std::pow((y - front + 5.4) / 2.2, 2))) : 1.0; };
    for (int row = 0; row < kDown && has_quilt; row++) {
        for (int i = 0; i < kAcross; i++) {
            const double x = lerp(from, till, i / double(kAcross)), wide = (till - from) / kAcross, y = lerp(back + 1.4, front - 0.6, row / double(kDown)), deep = (front - back - 2) / kDown;
            const int which = static_cast<int>(4 * hash(i + 7 * row, is_hers, 407));
            to.lit_surface(kFine, kFine, painted(is_hers ? kHers[which] : kChild[which], Matter::kCloth, 0.9 + 0.24 * hash(i, row, 409), 1), false, [&](int column, int below) -> Modeller::Lit {
                const double across = column / double(kFine), way = below / double(kFine), px = x + across * (wide + 0.05), py = y + way * (deep + 0.05), sewn = std::pow(std::sin(kPi * across) * std::sin(kPi * way), 0.4);
                const double folds = (1.5 * (noise(px / 2.3 + py / 5, py / 4.5, 561 + is_hers) - 0.5) + 0.8 * (noise(px / 1.2, py / 1.9, 562) - 0.5)) * (0.55 + 0.45 * way_in(px)) * stroked(px, py);  // washed thin, it falls into creases
                // The light of the fire comes low over the bed, so what rises is light and what lies beside it is dark.
                const double high = lies(px, py), rises = has_child ? 0.5 + 0.74 * smooth(0, 2.2, high - 8.6) + 0.55 * (high - lies(px + 0.8, py + 0.6)) : 0.94;
                return {{px, py, std::max(high - 0.45 + 0.55 * sewn + folds, 8.1)}, rises * (0.8 + 0.2 * sewn) * (1 + 0.42 * folds)};
            });
        }
    }
    if (has_child && has_quilt) {  // Its upper edge is folded back, as one does it for a child.
        to.surface(6, 16, wool(Box::kLinen, 0.84), [&](double across, double way) {
            const double y = lerp(back + 1.6, front - 1.2, way), ragged = 0.9 * (noise(y / 1.9, 3, 563) - 0.5), x = from - 0.5 + across * (3.1 + ragged);
            return Vector{x, y, lies(x, y) + 0.15 + 0.55 * std::sin(kPi * std::min(across * 1.1, 1.0)) + 0.5 * (noise(x / 1.4, y / 1.8, 564) - 0.5)};
        });
    }
    to.block({left, front - 1.6, 0}, {right, front + 0.6, 7.6}, 0.9, wood(Box::kPlank, 0.95));  // the board over which one climbs in
    to.block({left - 1, front - 1.6, kHigh - 5}, {right + 1, front + 1.0, kHigh - 1.6}, 1.0, wood(Box::kDriftDark, 0.9));
    // Nobody tucks the quilt of a child in so well that it stays. Its edge falls over the board.
    for (int i = 0; i < kAcross && has_quilt && !is_hers; i++) {
        const double x = lerp(from, till, i / double(kAcross)), wide = (till - from) / kAcross;
        constexpr int kLong = 10;
        to.lit_surface(kFine, kLong, painted(kChild[(i * 3 + 1) % 4], Matter::kCloth, 0.84 + 0.2 * hash(i, 4, 409), 1), false, [&](int column, int below) -> Modeller::Lit {
            const double across = column / double(kFine), way = below / double(kLong), px = x + across * (wide + 0.05), over = smooth(0, 0.35, way), falls = smooth(0.25, 1, way), fold = noise(px / 1.7, 2, 569) - 0.5;
            const double long_as = (has_child ? 4.6 : 2.6) + 1.5 * (noise(px / 5, 7, 570) - 0.5) + 0.5 * fold, sewn = std::pow(std::sin(kPi * across), 0.4);
            return {{px + 0.5 * falls * fold, front - 0.75 + 1.8 * over + 0.25 * falls + 1.1 * fold * falls, 8.15 + 0.35 * std::sin(kPi * std::min(way * 2.2, 1.0)) - long_as * falls}, (1 - 0.3 * falls) * (0.82 + 0.18 * sewn) * (1 + 0.9 * fold * falls)};
        });
    }
    // The curtain is drawn aside and tied with a strip of itself. So it is narrow there, and wide above and below.
    const Paint drawn = wool(is_hers ? Box::kTentDark : Box::kLichen, 0.95);
    constexpr double kTied = 0.56;
    const auto hangs = [&](double across, double way) {
        const double wide = way < kTied ? lerp(6.6, 2.7, smooth(0, kTied, way)) : lerp(2.7, 4.6, smooth(kTied, 1, way)), fold = kTau * 4.5 * across + 1.4 * noise(way * 2, is_hers, 567);
        const double deep = (0.35 + 0.3 * std::min(way, 0.5)) * std::sin(fold) * (1 - 0.5 * std::exp(-std::pow((way - kTied) / 0.08, 2)));
        return Vector{right + 0.2 - wide * (1 - across) + 0.25 * std::sin(fold * 0.5 + way * 4), front + 0.7 + 0.9 * way + deep, lerp(kHigh - 4.4, 5.6, way) + way * (0.7 * (noise(across * 4, is_hers, 568) - 0.5) + 0.25 * std::cos(fold))};
    };
    to.surface(36, 12, drawn, hangs);
    std::vector<Modeller::Knot> tie;
    for (int i = 0; i <= 8; i++) tie.push_back({hangs(i / 8.0, kTied) + Vector{0, 0.3, 0.16 * (i % 2)}, 0.3});
    to.rod(tie, wool(is_hers ? Box::kTentDark : Box::kLichen, 0.68));
}

// Two pegs on the post between the beds. The high one is for a hat, and on the low one hangs the wrap of a child, of the same wool as the large one.
void add_pegs(Modeller& to) {
    constexpr double kPost = 43.6, kWall = In::kFace + 4.6;
    for (const double z : {25.0, 17.4}) to.rod({{{kPost, kWall, z}, 0.75}, {{kPost + 0.4, kWall + 3.2, z + 1.2}, 0.65}}, wood(Box::kDrift, 1.15));
    for (int i = 0; i < 6; i++) {
        const double aside = i - 2.5;
        to.rod({{{kPost + 0.3 * aside, kWall + 2.4, 18.2}, 0.9}, {{kPost + 0.95 * aside, kWall + 2.8, 13}, 1.05}, {{kPost + 1.35 * aside, kWall + 2.2, 7 + 0.5 * (i % 3)}, 1.15}}, wool(Box::kSlate, 0.92 + 0.12 * (i % 2)));
    }
    to.rod({{{kPost - 3.6, kWall + 2.6, 7.6}, 0.6}, {{kPost, kWall + 3.4, 7.2}, 0.6}, {{kPost + 3.6, kWall + 2.6, 7.6}, 0.6}}, wool(Box::kTent, 1));
}

// The two walls at the ends up to their doors, and the back one with all that is in it
void add_back(const Look& look, Modeller& to) {
    add_wall(-In::kHalf, -kHouse.deep, In::kHalf, kBack, to);
    add_window(look, to);
    add_wall(-In::kHalf, kBack - 1, -kInner, In::kDoorBack, to);
    // Between hearth and beds the wall is as thick as they are deep.
    add_hearth(look, to);
    add_bed(In::kBeds[0][0], In::kBeds[0][1], true, !look.autumn, false, to);  // In the autumn its blanket is gone, and only that says it.
    add_bed(In::kBeds[1][0], In::kBeds[1][1], false, true, look.in_bed, to);
    add_wall(-40, kBack, kMouth - 15, In::kFace, to);
    add_wall(kMouth + 15, kBack, In::kBeds[0][0], In::kFace, to);
    add_pegs(to);
    add_wall(In::kBeds[0][1], kBack, In::kBeds[1][0], In::kFace, to);
    add_wall(kInner - 2, kBack, In::kHalf, In::kDoorBack, to);
    add_long_knife({kInner - 2.6, In::kDoorBack - 2.4, 22}, !look.is_packed, to);
    if (!look.is_packed) add_ember_pot({kMouth - 11.6, In::kFace + 5.4, 1.8}, look.lit, to);  // It waits at the edge of the hearth.
    for (const double x : {-39.0, 4.0, 43.0, 78.5}) add_post(x, In::kFace + 1.4, x, to);
    for (const double x : {-78.5, -44.0}) add_post(x, kBack + 2, x, to);
}

void add_table(const Look& look, Modeller& to) {
    constexpr double kTable = 12.6;
    const auto stool = [&](double x) {
        for (const double aside : {-2.4, 2.4}) to.rod({{{x + aside * 1.2, -66, 0}, 0.8}, {{x + aside, -67, 6.4}, 0.8}}, wood(Box::kDriftDark, 0.8));
        to.turned(x, -68, {{4.0, 6}, {4.3, 6.8}, {4.0, 8}, {0, 8.2}}, wood(Box::kPlank, 0.95), 0.85);
    };
    stool(-73.0), stool(-47.0);
    for (const double x : {-67.0, -53.0}) for (const double y : {-70.0, -58.0}) to.rod({{{x, y, 0}, 1.2}, {{x + (x < -60 ? 0.8 : -0.8), y, 10.6}, 1.1}}, wood(Box::kDriftDark, 0.85, true));
    to.block({-69, -72, 10.4}, {-51, -64.2, 12.6}, 0.7, wood(Box::kPlank, 1.0)), to.block({-69, -64, 10.4}, {-51, -56, 12.6}, 0.7, wood(Box::kPlank, 0.93));
    add_tea(look.tea, look.autumn, kTable, to);
    if (look.autumn && !look.taken) add_ash_jar({-60.2, -63.6, kTable}, true, to);
}

void add_peat(Modeller& to) {
    for (int row = 0; row < 4; row++) for (int i = 0; i < 2; i++) {
        const double x = -39.6 + 3.8 * i + 0.8 * hash(row, i, 410), y = -63.6 + 0.8 * hash(row, i, 411);
        to.block({x, y, row * 2.5}, {x + 3.6, y + 6.6, row * 2.5 + 2.4}, 0.7, painted(Box::kIndoors, Matter::kEarth, 1.2 + 0.5 * hash(row, i, 412), 0.8));
    }
}

void add_water(Modeller& to) {
    to.turned(-75.6, -44, {{3.4, 0}, {4.3, 4}, {4.4, 8}, {4.0, 12.4}, {3.4, 12.6}, {3.2, 11.0}, {0, 11.0}}, wood(Box::kPlank, 0.85, true));
    for (const double z : {3.0, 9.4}) to.turned(-75.6, -44, {{4.4, z}, {4.7, z + 0.4}, {4.7, z + 1.0}, {4.4, z + 1.4}}, painted(Box::kDarkIron, Matter::kIron));
    to.plate(oval({-75.6, -44}, 3.3, 3.2, 14), {-75.6, -44}, 10.6, 11.3, 0.1, painted(Box::kDarkSlate, Matter::kGlass));
    to.rod({{{-76.6, -44, 11.4}, 0.5}, {{-72.8, -42.4, 15.4}, 0.5}}, wood(Box::kDrift));  // the ladle
}

// A rope of straw, laid round and round and sewn, which is how one makes a back where wood is dear
Paint straw(double own, double light = 1) { return painted(hash(own, 1, 431) > 0.25 ? Box::kThatch : Box::kStraw, Matter::kSand, light * (0.92 + 0.1 * hash(own, 2, 431)), 0.8); }

// Her chair, side on and with its back to the door in the east: four boards of driftwood, and straw that goes round her shoulders and a little over her head. It keeps the draught from her
// and the warmth of the fire with her.
void add_chair(Modeller& to) {
    constexpr double kLeft = 2, kRight = 14, kNorth = -54.5, kSouth = -42, kSeat = 7.6;
    for (const double y : {kNorth + 0.8, kSouth - 0.8}) {
        to.rod({{{kLeft + 0.8, y, 0}, 1.1}, {{kLeft + 0.5, y, 12.4}, 0.9}}, wood(Box::kDriftDark, 1, true));
        to.rod({{{kRight, y, 0}, 1.2}, {{kRight + 0.4, y, 14}, 1.0}}, wood(Box::kDriftDark, 1, true));
        to.block({kLeft + 1, y - 0.5, 1.6}, {kRight, y + 0.5, 6.4}, 0.4, wood(Box::kPlankDark, 0.9));
        to.rod({{{kLeft - 0.6, y, 12.8}, 1.1}, {{kRight * 0.6, y, 12.4}, 0.9}, {{kRight, y, 13}, 0.9}}, wood(Box::kDrift, 1.05));  // for her arm, and worn by it
    }
    to.block({kLeft, kNorth, kSeat - 1.8}, {kRight, kSouth, kSeat}, 0.7, wood(Box::kPlank, 0.95));
    to.block({kLeft + 0.6, kNorth + 1.6, kSeat - 0.4}, {kRight - 1.6, kSouth - 1.6, kSeat + 2.2}, 1.4, wool(Box::kLinen, 0.95), 0.9);  // the skin of a sheep
    constexpr int kCoils = 15;
    for (int i = 0; i < kCoils; i++) {
        const double part = i / (kCoils - 1.0), z = kSeat + 1.4 + 1.26 * i, hood = smooth(0.62, 1, part);
        const double reach = lerp(8.6, 10.4, part) - 5.2 * hood, in = 0.7 * part + 2.2 * hood * hood, back = kRight + 0.6 + 0.5 * part - 0.8 * hood;
        to.rod({{{reach, kSouth - in, z}, 0.72}, {{back - 2.2, kSouth - 0.3 - in, z}, 0.82}, {{back, kSouth - 2.8 - in, z}, 0.82}, {{back + 0.2, (kNorth + kSouth) / 2, z}, 0.82}, {{back, kNorth + 2.8 + in, z}, 0.82}, {{back - 2.2, kNorth + 0.3 + in, z}, 0.82}, {{reach, kNorth + in, z}, 0.72}}, straw(i));
    }
    // The last rounds close over her head.
    for (int i = 0; i < 6; i++) {
        const double y = kSouth - 3.4 - 1.15 * i;
        to.rod({{{6.2, y, 26.9}, 0.72}, {{10, y, 27.5}, 0.82}, {{14, y, 26.7}, 0.8}}, straw(20 + i, 1.05));
    }
}

// The one of the child, a low drum of the same rope with a pad of wool. Turned over it is a basket.
void add_low_stool(Modeller& to) {
    constexpr double kX = -36, kY = -44;
    for (int i = 0; i < 4; i++) to.turned(kX, kY, {{3.3, 1.45 * i}, {3.9, 1.45 * i + 0.4}, {3.9, 1.45 * i + 1.1}, {3.3, 1.45 * i + 1.5}, {0, 1.45 * i + 1.5}}, straw(30 + i));
    to.ball({kX, kY, 6}, {3.5, 3.3, 1.2}, wool(Box::kTentDark, 1));
}

// The long chest below the front wall. Both sit on it to take off their shoes. On its lid is a game for two that nobody has finished, and beside it wool with the needles still in it.
void add_chest(Modeller& to) {
    constexpr double kNorth = -16, kSouth = -8.4, kLid = 8;
    to.block({-23, kNorth + 0.6, 0}, {23, kSouth, kLid - 1.4}, 0.7, wood(Box::kPlankDark, 0.95));
    to.block({-24, kNorth, kLid - 1.6}, {24, kSouth + 0.2, kLid}, 0.7, wood(Box::kPlank, 1.02));
    for (const double x : {-17.0, 17.0}) to.block({x - 0.8, kNorth - 0.1, kLid - 1.7}, {x + 0.8, kSouth + 0.3, kLid + 0.3}, 0.2, painted(Box::kDarkIron, Matter::kIron));
    // Three rings of lines are scratched into a piece of a plank. The stones are pebbles, dark and light.
    constexpr double kX = -7, kY = -12.2, kTop = kLid + 1;
    to.block({kX - 5.2, kY - 3.4, kLid - 0.2}, {kX + 5.2, kY + 3.4, kTop}, 0.4, wood(Box::kDrift, 1.12));
    const auto line = [&](double x, double y, double till_x, double till_y) { to.rod({{{kX + x, kY + y, kTop}, 0.2}, {{kX + till_x, kY + till_y, kTop}, 0.2}}, wood(Box::kDriftDark, 0.45)); };
    for (const double size : {1.0, 0.62}) {
        const double x = 4.4 * size, y = 2.7 * size;
        line(-x, -y, x, -y), line(-x, y, x, y), line(-x, -y, -x, y), line(x, -y, x, y);
    }
    line(-4.4, 0, -2.7, 0), line(2.7, 0, 4.4, 0), line(0, -2.7, 0, -1.7), line(0, 1.7, 0, 2.7);
    constexpr struct { double x, y; bool light; } kPebbles[] = {{-4.4, -2.7, true}, {0, -2.7, true}, {4.4, 0, false}, {2.7, 1.7, false}, {-2.7, 0, true}, {-2.7, 1.7, false}, {0, 2.7, true}, {6.9, -1.6, false}, {7.6, 0.8, false}, {-7.0, 1.0, true}};
    for (const auto& one : kPebbles) to.ball({kX + one.x, kY + one.y, std::fabs(one.x) > 5.2 ? kLid + 0.5 : kTop + 0.5}, {0.95, 0.85, 0.65}, stone(one.light ? Box::kLinen : Box::kDarkSlate, one.light ? 1.05 : 0.9));
    // A basket of the same straw as the chair
    for (int i = 0; i < 3; i++) to.turned(12, -12.2, {{2.8 + 0.35 * i, kLid + 1.3 * i}, {3.3 + 0.35 * i, kLid + 1.3 * i + 0.5}, {3.0 + 0.35 * i, kLid + 1.3 * i + 1.3}, {0, kLid + 1.3 * i + 1.3}}, straw(40 + i));
    to.ball({10.8, -12.8, kLid + 4.6}, {1.9, 1.8, 1.7}, wool(Box::kTentDark, 1.1)), to.ball({13.6, -11.8, kLid + 4.4}, {1.8, 1.7, 1.6}, wool(Box::kGreyLinen, 1.05));
    for (const double aside : {-1.0, 1.2}) to.rod({{{12.4 + aside, -12.4, kLid + 4}, 0.28}, {{12.8 + 3.0 * aside, -11.6, kLid + 9}, 0.24}}, wood(Box::kDrift, 1.2));
}

// Shoes of wood beside the door in the east, with their toes to the fire: a pair that is large, and one that is not
void add_clogs(Modeller& to) {
    const auto pair = [&](double x, double size, Box::Colour colour) {
        for (const double aside : {-1.0, 1.0}) {
            const double at = x + 0.5 * aside, y = -12.4 + 1.75 * size * aside;
            to.rod({{{at + 2.6 * size, y, 1.5 * size}, 1.35 * size}, {{at, y, 1.35 * size}, 1.3 * size}, {{at - 2.4 * size, y, 1.3 * size}, 1.25 * size}, {{at - 4.0 * size, y, 2.0 * size}, 0.55 * size}}, wood(colour, 1.1));
            to.ball({at + 1.7 * size, y, 2.65 * size}, {1.7 * size, 0.85 * size, 0.35 * size}, wood(Box::kIndoors, 0.7));  // where the foot goes in
        }
    };
    pair(54, 1.25, Box::kDrift), pair(67, 0.8, Box::kHuskLight);
}

// What one goes through: a beam over each door, and the leaf of the one that is shut
void add_doors(const Look& look, Modeller& to) {
    for (const int side : {-1, 1}) {
        const double left = side < 0 ? -In::kHalf : kInner, right = left + In::kThick;
        const bool is_open = (side > 0) == look.lee_is_east;
        const double x = side < 0 ? -kInner : kInner;
        if (!is_open) {
            to.block({x - 1.4, In::kDoorBack, 0}, {x + 1.4, In::kDoorFront, 24}, 0.6, wood(Box::kPlankDark, 0.9, true));
            to.block({x - side * 1.0 - 0.8, In::kDoorBack - 1, 12}, {x - side * 1.0 + 0.8, In::kDoorFront + 1, 14.6}, 0.6, wood(Box::kDrift));  // and the bar that holds it
            // A rolled cloth at its foot keeps out what comes in below.
            const double foot = x - side * 3.2;
            to.rod({{{foot, In::kDoorBack + 1, 1.7}, 1.7}, {{foot + 0.5, In::kDoor, 1.9}, 1.9}, {{foot - 0.3, In::kDoorFront - 2, 1.7}, 1.6}}, wool(Box::kGreyLinen, 0.8));
        }
        // A trunk from the lake lies over it, and the posts on which that rests stand in the wall.
        const double middle = (left + right) / 2;
        for (const double y : {In::kDoorBack + 0.6, In::kDoorFront - 0.6}) to.rod({{{middle - side * 2, y, 0}, 1.9}, {{middle - side * 2, y, 26}, 1.7}}, wood(Box::kDriftDark, 0.95, true));
        to.rod({{{middle - side, In::kDoorBack - 3, 27}, 2.3}, {{middle, In::kDoor, 27.8}, 2.6}, {{middle - side, In::kDoorFront + 3, 27}, 2.2}}, wood(Box::kDrift, 0.8));
    }
}

// The stone before each door, and the leaf of the open one, which stands out in the lee. One sees both from the yard.
void add_porch(const Look& look, Modeller& to) {
    for (const int side : {-1, 1}) {
        const double hinge = side * (In::kHalf + 1), end = side * (In::kHalf + 25), middle = side * (In::kHalf + 11);
        to.plate(rounded(middle - 10, In::kDoorBack + 1, middle + 10, In::kDoorFront - 1, 4), {middle, In::kDoor}, 0, 1.2, 0.8, stone(Box::kBoulderLight, 0.9));
        // Two trunks with a third across stand clear of the eaves, so that one finds the door from the yard.
        const double clear = side * (In::kHalf + 11);
        for (const double y : {In::kDoorBack - 2.6, In::kDoorFront + 2.6}) to.rod({{{clear, y, 0}, 2.2}, {{clear - side * 0.8, y + 0.4, 14}, 1.9}, {{clear, y, 28}, 1.8}}, wood(Box::kDrift, 1.05, true));
        to.rod({{{clear, In::kDoorBack - 6, 28.4}, 1.7}, {{clear + side * 0.6, In::kDoor, 29.6}, 2.2}, {{clear, In::kDoorFront + 6, 28}, 1.9}}, wood(Box::kDrift, 1.1));
        if ((side > 0) != look.lee_is_east) continue;
        // The leaf is of four boards with two across, and red as nothing else out there is. It stands out where one can go in.
        const double wide = (end - hinge) / 4;
        for (int i = 0; i < 4; i++) {
            const double from = hinge + i * wide, till = from + wide;
            to.block({std::min(from, till) + 0.15, In::kDoorBack - 1, 0.6}, {std::max(from, till) - 0.15, In::kDoorBack + 0.6, 23 + 1.2 * hash(i, side, 433)}, 0.5, wood(Box::kTentDark, 0.95 + 0.2 * hash(i, side, 434), true));
        }
        for (const double z : {5.0, 17.0}) to.block({std::min(hinge, end) + 0.6, In::kDoorBack + 0.4, z}, {std::max(hinge, end) - 0.6, In::kDoorBack + 1.6, z + 2.4}, 0.4, wood(Box::kDriftDark, 0.95));
        to.ball({end - side * 3, In::kDoorBack + 1.6, 12}, {0.9, 0.7, 1.1}, painted(Box::kDarkIron, Matter::kIron));
    }
}

}  // namespace

void add_inside(double foot, const Look& look, Modeller& to) {
    if (foot == In::kDoorBack) return add_porch(look, to);
    if (look.inside <= 0) return;
    if (foot == In::kFace) add_back(look, to);
    else if (foot == -56) add_table(look, to), add_peat(to);
    else if (foot == -40) add_water(to), add_chair(to), add_low_stool(to);
    else add_doors(look, to), add_chest(to), add_clogs(to);
}

void add_sill(Modeller& to) {
    add_wall(-In::kHalf, -In::kThick, In::kHalf, 0, to, kSill);
    for (const int side : {-1, 1}) add_wall(side < 0 ? -In::kHalf : kInner, -In::kThick, side < 0 ? -kInner : In::kHalf, 0, to, kSill + 3);
    (void)dark_clay;
}

// --- The floor -------------------------------------------------------------------------------------------------------

bool Floor::has(double x, double y) { return std::fabs(x - kHouse.x) < In::kHalf - 0.5 && y > In::kFront - kHouse.deep + 1 && y < In::kFront - 1; }

// Boards that the lake has brought, no two of them as wide or as long. They are pale where people have gone for as long as the house stands: from door to door, and to the fire.
Floor::Tone Floor::at(double at_x, double at_y) {
    const double x = at_x - kHouse.x, y = at_y - In::kFront;
    constexpr double kWide = 6.4;
    const double way = y / kWide + 0.35 * (noise(x / 60, 3, 421) - 0.5), row = std::floor(way), across = way - row;
    const double long_ = 46 + 30 * hash(row, 1, 422), along = (x + 200 * hash(row, 2, 422)) / long_, board = std::floor(along), at_end = (along - board) * long_;
    const double own = hash(row, board, 423), grain = noise(x / 9 + 40 * own, y * 1.7, 424), fine = noise(x / 3, y * 3, 425);
    // Sixty years of feet: from each door to the fire, from there to the bed beside it, and less to the other one and to the table
    constexpr struct { Point from, to; double much, wide; } kWays[] = {{{-88, In::kDoor}, {-22, -40}, 0.95, 9}, {{88, In::kDoor}, {-8, -40}, 1, 9}, {{-28, -48}, {-2, -48}, 1, 9},
                                                                    {{-8, -46}, {24, -56}, 1, 7}, {{24, -52}, {60, -55}, 0.6, 6}, {{-26, -46}, {-58, -50}, 0.7, 7}};
    double worn = 0;
    for (const auto& one : kWays) {
        const double goes_x = one.to.x - one.from.x, goes_y = one.to.y - one.from.y, part = clamp(((x - one.from.x) * goes_x + (y - one.from.y) * goes_y) / (goes_x * goes_x + goes_y * goes_y), 0, 1);
        const double far = length(x - one.from.x - part * goes_x, y - one.from.y - part * goes_y) + 5 * (noise(x / 13, y / 13, 428) - 0.5);
        worn = std::max(worn, one.much * (1 - smooth(0.35 * one.wide, 1.5 * one.wide, far)));
    }
    worn = clamp(worn * (0.8 + 0.35 * noise(x / 22, y / 9, 426)), 0, 1);
    const auto mixed = [](const Tone& a, const Tone& b, double part) { return Tone{lerp(a.red, b.red, part), lerp(a.green, b.green, part), lerp(a.blue, b.blue, part)}; };
    Tone tone = mixed({112, 82, 54}, {142, 106, 70}, own);
    tone = mixed(tone, {214, 186, 146}, 0.74 * worn);
    double light = 0.84 + 0.22 * grain + 0.10 * fine;
    const double seam = std::min(across, 1 - across) * kWide;
    light *= 1 - 0.60 * (1 - smooth(0.05, 0.60, seam));
    light *= 1 - 0.52 * (1 - smooth(0.1, 0.6, std::min(at_end, long_ - at_end)));
    if (std::fabs(std::min(at_end, long_ - at_end) - 2.2) < 0.55 && std::fabs(std::fabs(across - 0.5) - 0.22) < 0.09) light *= 0.6;  // wooden nails
    // A rug of wool before the fire
    const double rug_x = std::fabs(x - kMouth), rug_y = std::fabs(y + 43);
    if (rug_x < 21 && rug_y < 8.5) {
        const double thread = 0.92 + 0.12 * noise(x * 1.4, y * 1.4, 427);
        const bool is_band = rug_x > 13 && rug_x < 17, is_end = rug_x > 19.5;
        tone = is_end ? Tone{170, 150, 120} : is_band ? Tone{116, 84, 62} : Tone{150, 74, 54};
        light = thread * (rug_y > 7.7 ? 0.7 : 1);
    }
    return {tone.red * light, tone.green * light, tone.blue * light};
}

// --- The light -------------------------------------------------------------------------------------------------------

Mood Hours::mood(const Rules& state, const Mood& outside) {
    if (state.indoors.much <= 0) return outside;
    Mood inside = mood_of_a_house();
    inside.ambient = {0.41f, 0.40f, 0.40f}, inside.key = {0.42f, 0.40f, 0.36f};
    if (state.autumn) inside.ambient = {0.30f, 0.38f, 0.50f}, inside.key = {0.34f, 0.40f, 0.48f};
    inside.haze_strength = 0.02f, inside.mist = 0, inside.beam_strength = 0;
    inside.wind = outside.wind;
    return mix(outside, inside, static_cast<float>(smooth(0, 1, state.indoors.much)));
}

Lighting::Inside Hours::window(const Rules& state, const Hour& hour) {
    Lighting::Inside inside;
    inside.much = static_cast<float>(smooth(0.2, 1, state.indoors.much));
    if (inside.much <= 0) return inside;
    inside.figures = static_cast<float>(lerp(1, state.autumn ? 0.60 : 0.86, inside.much));
    RoomWindows windows;
    RoomWindow window;
    window.style = RoomWindow::kLattice, window.side = WallFrame::kNorth, window.sunny = true;
    const Point at = In::at(kWindow, kBack);
    window.middle = {at.x, at.y, 19}, window.along = {1, 0, 0}, window.down = {0, 0, -1}, window.out = {0, 1, 0};
    windows.all = {window};
    const SunInside sun = sun_inside(hour);
    windows.across = 0.95f * sun.across, windows.down = 1.55f * sun.down;
    inside.sunlight = sunlight_of(windows, {static_cast<float>(at.x) - 40, static_cast<float>(at.y), static_cast<float>(at.x) + 140, static_cast<float>(at.y) + 72}, 0.6f, static_cast<float>(at.x), static_cast<float>(at.y) + 30);
    const Colour light = daylight_at(hour);
    const float much = std::max(sun.much, state.autumn ? 0.0f : 0.15f) * 1.6f * inside.much * (1 - hour.dark);
    inside.sun = {light.red * 1.5f * much, light.green * 1.2f * much, light.blue * 0.85f * much};
    if (state.autumn) inside.sun = {0.72f * inside.sun.red, 0.98f * inside.sun.green, 1.55f * inside.sun.blue};
    return inside;
}

}  // namespace reclaim
