#include "game/look/undergrowth.h"

#include <algorithm>
#include <cmath>

#include "game/rules/bench.h"
#include "game/rules/fallen.h"
#include "game/look/things.h"
#include "game/look/trees.h"
#include "game/rules/coming.h"
#include "game/rules/indoors.h"
#include "game/rules/rules.h"

namespace reclaim {

using namespace beyond;

namespace {

// Numbers from 0 to 1 that belong to a place
struct Own {
    double x, y;
    double operator()(int which) const { return hash(x, y, 400 + which); }
    double between(int which, double least, double most) const { return lerp(least, most, (*this)(which)); }
};

// In patches about so large
double patch(double x, double y, double size, double from, double to, int salt) { return smooth(from, to, noise(x / size, y / size, salt)); }

// Broad leaves or small round ones, close to the ground
void add_low(Planter& planter, double x, double y, MeadowCard::Fallen kind, double wide) {
    const Own own{x, y};
    MeadowCard card;
    card.kind = MeadowCard::kLying;
    card.count = kind;
    card.x = x, card.y = y;
    card.wide = std::min(wide, MeadowCard::kWidest);
    card.high = card.wide * own.between(191, 1.7, 2.0);
    card.number = own(192), card.hue = own(193), card.light = own.between(194, 0.85, 1.0);
    planter.add(card);
}

// A leaf that has fallen from a tree, larger than those of every day
void add_turned(Planter& planter, double x, double y, double own) {
    MeadowCard card;
    card.kind = MeadowCard::kLying, card.count = MeadowCard::kLeaf;
    card.x = x, card.y = y;
    card.wide = 1.3 + 0.9 * hash(x, y, 470), card.high = card.wide * 2.4;
    card.number = hash(x, y, 471), card.hue = own < 0.1 ? 0.8 : 0.66 * std::sqrt(own), card.light = 1.05;
    planter.add(card);
}

}  // namespace

double bald_at(double x, double y) { return smooth(0.44, 0.62, noise(x / 34, y / 34, 40) + 0.2 * (noise(x / 17, y / 17, 32) - 0.5)); }

Undergrowth::Undergrowth(const Land& land, const Cover& cover, int column, int row, int columns, int rows, const std::vector<float>& inside)
    : land_(land), cover_(cover), column_(column), row_(row), columns_(columns), rows_(rows), inside_(inside) {
    constexpr double kFar = 60;
    const double left = column * kCell - kFar, top = row * kCell - kFar, right = (column + columns) * kCell + kFar, bottom = (row + rows) * kCell + kFar;
    for (const Thing& thing : land.things) {
        if (thing.kind == Thing::kTree && thing.x > left && thing.x < right && thing.y > top && thing.y < bottom) trees_.push_back(&thing);
    }
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < columns; c++) {
            double most = 0;
            for (int down = -3; down <= 3; down++) {
                for (int across = -3; across <= 3; across++) {
                    const int at_c = column + c + across, at_r = row + r + down;
                    if (at_c < 0 || at_r < 0 || at_c >= land.columns || at_r >= land.rows) continue;
                    const Ground ground = land.ground[static_cast<size_t>(at_r * land.columns + at_c)];
                    if (ground == Ground::kPath || ground == Ground::kBare) most = std::max(most, 1 - smooth(0.5, 3.4, length(across, down)));
                }
            }
            const bool is_sand = land.ground[static_cast<size_t>((row + r) * land.columns + column + c)] == Ground::kSand;
            if (is_sand) most = std::max(most, 0.20 + 0.72 * bald_at((column + c + 0.5) * kCell, (row + r + 0.5) * kCell));
            used_.push_back(static_cast<float>(most));
        }
    }
}

double Undergrowth::inside_at(double x, double y) const {
    const double across = clamp(x / kCell - column_, 0, columns_ - 0.001), down = clamp(y / kCell - row_, 0, rows_ - 0.001);
    const int c = static_cast<int>(across), r = static_cast<int>(down), wide = columns_ + 1;
    const float* const at = &inside_[static_cast<size_t>(r * wide + c)];
    return lerp(lerp(static_cast<double>(at[0]), static_cast<double>(at[1]), across - c), lerp(static_cast<double>(at[wide]), static_cast<double>(at[wide + 1]), across - c), down - r);
}

bool Undergrowth::is_here(double x, double y) const { return x >= column_ * kCell && x < (column_ + columns_) * kCell && y >= row_ * kCell && y < (row_ + rows_) * kCell; }

bool Undergrowth::is_free(double x, double y) const {
    const int c = static_cast<int>(std::floor(x / kCell)) - column_, r = static_cast<int>(std::floor(y / kCell)) - row_;
    if (c < 0 || r < 0 || c >= columns_ || r >= rows_) return false;
    return (land_.ground[cell(c, r)] == Ground::kGrass || land_.ground[cell(c, r)] == Ground::kSand) && (!land_.solid[cell(c, r)] || land_.is_home) && inside_at(x, y) < -4;
}

bool Undergrowth::is_brim(size_t cell) const {
    if (!land_.solid[cell] || land_.ground[cell] != Ground::kGrass || land_.high.empty()) return false;
    const size_t columns = static_cast<size_t>(land_.columns), row = cell / columns, at = row * (columns + 1) + cell % columns;
    return land_.high[at] - land_.high[at + columns + 1] > 2;
}

Undergrowth::Place Undergrowth::place_at(double x, double y) const {
    Place place{};
    place.inside = inside_at(x, y);
    for (const Thing* const tree : trees_) if (!stays_dead(land_, *tree)) place.shade = std::max(place.shade, tree->r * (1 - smooth(16, 50, length(x - tree->x, (y - tree->y) * 1.2))));
    place.shade = std::min(place.shade, 1.0);
    place.bank = smooth(-36, -7, place.inside);
    const int c = std::clamp(static_cast<int>(std::floor(x / kCell)) - column_, 0, columns_ - 1), r = std::clamp(static_cast<int>(std::floor(y / kCell)) - row_, 0, rows_ - 1);
    place.used = static_cast<double>(used_[static_cast<size_t>(r * columns_ + c)]);
    place.thick = patch(x, y, 46, 0.40, 0.62, 41);
    place.full = static_cast<double>(land_.full[cell(c, r)]);
    if (const Cover::Spot spot = cover_.at(x, y); spot.there > 0) {
        // What was calm while it was dry is thick now, and the windy side is still the thinnest.
        const double calm = std::max({spot.carpet, 0.85 * spot.moss, 0.55 * spot.sand}), bare = std::max(spot.trodden, 0.85 * spot.washed);
        place.shade = std::max(place.shade, spot.foot);  // Below an edge it is as damp as below a tree.
        place.thick = lerp(place.thick, calm, spot.there), place.used = lerp(place.used, std::max(bare, 0.55 * (1 - calm)), spot.there), place.full = lerp(place.full, spot.carpet * (0.3 + 0.7 * spot.high), spot.there);
    }
    return place;
}

void Undergrowth::plant(Planter& planter) const {
    for (int row = 0; row < rows_; row++) {
        for (int column = 0; column < columns_; column++) {
            const double x = (column_ + column + 0.5) * kCell, y = (row_ + row + 0.5) * kCell;
            cover_.at(x, y).there > hash(x, y, 651) ? plant_cover(planter, column, row) : plant_dry(planter, column, row);
            land_.is_home ? plant_autumn(planter, column, row) : plant_green(planter, column, row);
            if (land_.is_home && !land_.solid[cell(column, row)] && Bench::strewn({x, y}, true)) plant_straw(planter, column, row);
            if (land_.reed[cell(column, row)] > 0) plant_reed(planter, column, row);
            if (land_.comes_slowly) plant_shoots(planter, column, row);
            if (land_.shores_lost) plant_bare_bed(planter, column, row);
        }
    }
    plant_groups(planter), plant_joints(planter);
    for (const Thing* const tree : trees_) plant_roots(planter, *tree);
    for (const Thing& thing : land_.things) {
        if (thing.kind == Thing::kLedge) plant_brim(planter, thing), plant_sods(planter, thing);
        if (thing.kind == Thing::kBank) plant_bank(planter, thing);
    }
    if (land_.is_home) plant_yard(planter), plant_old_yard(planter);
}

// --- While it is dry -------------------------------------------------------------------------------------------------

void Undergrowth::plant_dry(Planter& planter, int column, int row) const {
    const double x0 = (column_ + column) * kCell, y0 = (row_ + row) * kCell;
    const size_t i = cell(column, row);
    int salt = 0;
    const auto dice = [&] { return hash(x0, y0, 200 + salt++); };
    const auto across = [&] { return x0 + kCell * dice(); };
    const auto down = [&] { return y0 + 0.5 + (kCell - 1) * dice(); };
    const Ground ground = land_.ground[i];
    const double full = static_cast<double>(land_.full[i]);
    const bool brim = is_brim(i);
    if (land_.solid[i] && !land_.is_home && !brim) return;
    if (land_.is_home && length(x0 + 4 - kHouse.hearth.x, (y0 + 4 - kHouse.hearth.y) * 1.3) < 25) return;  // Nothing grows beside a fire.
    if (ground == Ground::kBed) {
        planter.go_to(Meadow::kOnUpper, static_cast<double>(kIsDry));  // They would lie on the water, which is drawn over the ground.
        if (dice() < 0.05) planter.add_pebble(across(), down(), 0.8 + 1.8 * dice(), dice() < 0.5 ? Planter::kOchre : Planter::kGrey);
        if (dice() < 0.05) planter.add_tuft(across(), down(), 1.6, 3, 3 + 3 * dice(), Planter::kStraw);
        if (!land_.comes_slowly) return;
        // What has lain there for years goes ahead of the water in a dark heap, and stays in two lines where that reaches the banks.
        const double inside = inside_at(x0 + 4, y0 + 4), at_bank = 1 - smooth(1.5, 7, std::fabs(inside - 1));
        planter.go_to(Meadow::kOnUpper, static_cast<double>(kIsTaken));
        for (int n = 0; n < 5; n++) dice() < 0.4 ? planter.add_fallen(across(), down()) : planter.add_leaf(across(), down(), 0.30 * dice());
        planter.go_to(Meadow::kOnUpper, static_cast<double>(kIsLeft));
        for (int n = 0; n < 3; n++) if (dice() < 0.55 * at_bank) dice() < 0.6 ? planter.add_fallen(across(), down()) : planter.add_leaf(across(), down(), 0.35 * dice());
        return;
    }
    if (ground == Ground::kSand) {
        planter.go_to(Meadow::kOnUpper, static_cast<double>(kIsDry));
        const double rim = 1 - smooth(0, 26, sand_at(x0 + 4, y0 + 4));
        if (dice() < 0.02 + 0.30 * rim) planter.add_tuft(across(), down(), 1.8, 4 + static_cast<int>(3 * dice()), 5 + 6 * dice(), Planter::kStraw);
        planter.go_to(Meadow::kOnUpper, static_cast<double>(kStays));
        if (dice() < 0.03) planter.add_pebble(across(), down(), 0.7 + 1.4 * dice(), Planter::kOchre);
        return;
    }
    if (ground == Ground::kStraw) return;
    if (ground != Ground::kGrass || full <= 0) {
        if (!land_.is_home && Rules::to_wood({x0 + 4, y0 + 4}) < 10) return;  // One lies on nobody's log.
        planter.go_to(Meadow::kOnUpper, static_cast<double>(kStays));
        if (dice() < 0.10) planter.add_pebble(across(), down(), 0.7 + 1.2 * dice(), Planter::kOchre);
        return;
    }
    planter.go_to(Meadow::kOnUpper, static_cast<double>(kIsDry));
    planter.set_hue(0.75);
    if (brim) {  // Nobody treads here, and the sheep do not dare to: it is thick and long, in clumps, and hides where the stone begins.
        const double much = noise(x0 / 19, 4, 81);
        for (int n = 3 + static_cast<int>(6 * much); n > 0; n--) planter.add_tuft(across(), down(), 1.8 + 2.2 * dice(), 4 + static_cast<int>(3 * dice()), 3.5 + 7 * much * (0.5 + 0.7 * dice()), Planter::kStraw);
        return;
    }
    const bool is_heather = heather_at(land_, x0, y0);
    ++salt;  // The first draw chose heather. Keep the others where they were.
    const int tufts = is_heather ? 1 : 1 + static_cast<int>(full * 1.8 + dice());
    for (int n = 0; n < tufts; n++) planter.add_tuft(across(), down(), 1.6 + 1.6 * dice(), 3 + static_cast<int>(3 * dice()), 2.6 + 11.5 * full * (0.65 + 0.45 * dice()), Planter::kStraw);
    if (is_heather) {
        for (int n = 0; n < 4; n++) {
            const double x = across(), y = down(), high = 3.4 + 3.6 * dice(), leans = (dice() - 0.5) * 2, hue = 0.60 + 0.22 * dice();
            planter.add_blade(x, y, high, leans, 0.7, land_.is_home ? Planter::kGreen : Planter::kRust, land_.is_home ? 0.55 : 0.85);
            for (int bell = 0; bell < 3; bell++) {
                const double part = 1 - 0.24 * bell;
                // On the dry heath it has withered. Twigs are left, and hardly a flower.
                if (!land_.is_home && hash(x, y, 91 + bell) > 0.03) {
                    if (bell < 2) planter.add_blade(x + 0.5 * bell - 0.3, y + 0.05, high * (0.55 + 0.3 * hash(x, y, 95 + bell)), leans + (bell ? 1.6 : -1.6), 0.7, Planter::kRust, 0.74 + 0.14 * bell);
                    continue;
                }
                MeadowCard bloom;
                bloom.kind = MeadowCard::kPetals;
                bloom.x = x + leans * part * part + (dice() - 0.5) * 0.9, bloom.y = y + 0.1, bloom.wide = 0.50 + 0.22 * dice(), bloom.high = high * part;
                bloom.number = dice(), bloom.hue = hue, bloom.light = 0.80 + 0.08 * bell;
                planter.add(bloom);
            }
        }
    }
    const Place here = place_at(x0 + 4, y0 + 4);
    if (dice() < 0.02 + 0.30 * here.shade) planter.add_leaf(across(), down(), 0.45 * dice());  // the last ones that a tree has lost
    if (!land_.is_home) return;
    if (dice() < 0.10) planter.add_flower(across(), down(), 4 + 3 * dice(), dice(), 2.0);
    planter.set_hue(0.62);
    if (dice() < 0.8) planter.add_blades(across(), down(), 2.2 + 3.0 * full * (0.6 + 0.6 * dice()), 0.92);
}

// The same plants as elsewhere, but each where something keeps the wind from it. All of them lean away from it.
void Undergrowth::plant_cover(Planter& planter, int column, int row) const {
    const double x0 = (column_ + column) * kCell, y0 = (row_ + row) * kCell;
    planter.set_hue(0.75);
    // First what closes the carpet: broad low cards in rows, so near to each other that no earth is seen between them. Each stands for many small twigs.
    constexpr int kRows = 3;
    for (int n = 0; n < kRows; n++) {
        const Own own{x0 + n * 2.13, y0 + n * 1.31};
        const double x = x0 + kCell * own(41), y = y0 + kCell * (n - 0.6 + 2.2 * own(42)) / kRows;
        const Cover::Spot spot = cover_.at(x, y);
        if (0.15 + 0.5 * own(43) > spot.carpet) continue;
        planter.go_to(Meadow::kOnUpper, static_cast<double>(kIsDry));
        const bool is_grass = spot.grass > 0.5;
        if (!is_grass && n + 1 < kRows) {  // Heather that the wind clips is a cushion, close to the next one.
            planter.add_moss(x, y, own.between(59, 2.6, 4.2) * (0.7 + 0.5 * spot.carpet), own(44) < 0.90 ? MeadowCard::kDry : MeadowCard::kDeep);
            if (own(60) < 0.7) planter.add_moss(x + kCell * (own(61) - 0.5), y + 3 * (own(62) - 0.5), own.between(63, 1.8, 3.2), MeadowCard::kDry);
            continue;
        }
        MeadowCard card;
        card.kind = is_grass || own(44) < 0.85 ? MeadowCard::kStraw : MeadowCard::kBlades;
        card.x = x, card.y = y, card.count = 5 + static_cast<int>(3.99 * own(57)), card.wide = 0.72 * card.count * own.between(45, 0.85, 1.1);
        card.high = (is_grass ? 2.6 + 4.4 * spot.high : 3.3 + 3.2 * spot.high) * own.between(46, 0.65, 1.45) * (0.6 + 0.4 * spot.carpet);
        card.lean = own.between(58, 0.2, 1.4) + 1.2 * spot.high, card.number = own(47), card.hue = is_grass ? own.between(48, 0.3, 0.8) : card.kind == MeadowCard::kStraw ? 0 : own.between(48, 0.72, 0.95);  // 0 is rust
        card.light = is_grass ? own.between(49, 0.62, 0.86) : own.between(49, card.kind == MeadowCard::kStraw ? 0.42 : 0.30, card.kind == MeadowCard::kStraw ? 0.60 : 0.42);
        planter.add(card);
    }
    constexpr int kParts = 3;
    for (int n = 0; n < kParts; n++) {
        const Own own{x0 + n * 1.37, y0 + n * 0.71};
        const double x = x0 + kCell * own(1), y = y0 + 0.4 + (kCell - 0.8) * own(2);
        const Cover::Spot spot = cover_.at(x, y);
        planter.go_to(Meadow::kOnUpper, static_cast<double>(kIsDry));
        if (own(3) < spot.carpet) {
            if (spot.grass > 0.5) {  // Tufts rise out of it where it is calm.
                if (own(15) > 0.25 + 0.9 * spot.high) continue;
                const double high = 2.6 + 11.0 * spot.high * own.between(4, 0.75, 1.1);
                planter.add_tuft(x, y, own.between(5, 1.6, 3.0), 4, high, Planter::kStraw);
                continue;
            }
            // Shoots with bells in the lee, and a few of these where the wind clips it
            if (own(6) > 0.30 + 1.2 * spot.high) continue;
            const double high = 3.0 + 4.8 * spot.high * own.between(4, 0.75, 1.15), leans = 0.4 + 1.8 * own(5);
            for (int bell = 0; bell < 2; bell++) {
                const double part = 1 - 0.24 * bell;
                MeadowCard bloom;
                bloom.kind = MeadowCard::kPetals;
                bloom.x = x + leans * part * part + (own(20 + bell) - 0.5) * 1.6, bloom.y = y + 0.1, bloom.wide = own.between(24 + bell, 0.55, 0.85), bloom.high = high * part;
                bloom.number = own(28 + bell), bloom.hue = own.between(32, 0.60, 0.80), bloom.light = 0.62 + 0.12 * bell;
                planter.add(bloom);
            }
            continue;
        }
        if (n > 0) continue;
        planter.go_to(Meadow::kOnUpper, static_cast<double>(spot.damp > 0.3 ? kStays : kIsDry));
        if (spot.damp > 0.3) {  // the last green of the land
            if (own(7) < 0.34) planter.add_fern(x, y, own.between(8, 5.5, 8.5));
            else if (own(7) < 0.70) planter.add_moss(x, y, own.between(8, 1.4, 2.8), MeadowCard::kDeep);
            continue;
        }
        if (own(9) < 0.24 * spot.moss) planter.add_moss(x, y, own.between(10, 1.2, 2.8), spot.lichen > 0.4 ? MeadowCard::kPale : MeadowCard::kDry);
        else if (own(9) < 0.12 * spot.sand * (1 - spot.inside)) planter.add_tuft(x, y, 1.5, 4, own.between(10, 3.2, 5.4), Planter::kStraw);  // the first that settles on sand
        planter.go_to(Meadow::kOnUpper, static_cast<double>(kStays));
        if (own(11) < 0.02 + 0.30 * spot.washed) planter.add_pebble(x, y, own.between(12, 0.7, 1.9), own(13) < 0.6 ? Planter::kOchre : Planter::kGrey);
    }
}

// Where two stones meet earth has gathered, and at their foot what the wind has brought. There it begins to grow, dry and green.
void Undergrowth::plant_joints(Planter& planter) const {
    for (const OldWorks::Joint& joint : cover_.works().joints()) {
        const Own own{joint.at.x, joint.at.y};
        if (!is_here(joint.at.x, joint.at.y) || own(50) > (joint.is_foot ? 0.62 : 0.45)) continue;
        const double x = joint.at.x, y = joint.at.y, high = joint.is_foot ? own.between(51, 2.0, 3.8) : own.between(51, 2.6, 4.8);
        planter.go_to(Meadow::kOnUpper, static_cast<double>(kStays));
        if (own(52) < 0.5) planter.add_moss(x + own(53) - 0.5, y - 0.3, own.between(54, 1.2, 2.6), own(55) < 0.5 ? MeadowCard::kDry : MeadowCard::kDeep);
        planter.go_to(Meadow::kOnUpper, static_cast<double>(kIsDry));
        planter.add_tuft(x, y, own.between(56, 1.2, 2.2), 5, high, Planter::kStraw);
        planter.go_to(Meadow::kOnUpper, static_cast<double>(kIsAwake));
        planter.add_tuft(x, y, own.between(56, 1.2, 2.2), 5, high * 1.1, Planter::kGreen);
    }
}

// A few high ones rise together out of a carpet, never alone out of bare earth.
void Undergrowth::plant_groups(Planter& planter) const {
    planter.go_to(Meadow::kOnUpper, static_cast<double>(kIsDry));
    for (const Cover::Group& group : cover_.groups()) {
        for (int n = 0; n < 7; n++) {
            const Own own{group.x + n * 3.1, group.y};
            const double turn = kTau * own(1), far = std::sqrt(own(2)), x = group.x + std::cos(turn) * far * group.wide, y = group.y + std::sin(turn) * far * group.wide * 0.6;
            if (!is_here(x, y) || cover_.at(x, y).carpet < 0.7) continue;
            const double high = own.between(3, 11, 16) * (1 - 0.3 * far);
            planter.add_tuft(x, y, 2.6, 5, high * 0.75, Planter::kStraw);
            for (int blade = 0; blade < 2; blade++) planter.add_blade(x + blade - 0.5, y + 0.1, high * own.between(4 + blade, 0.85, 1.1), own.between(6 + blade, 1.5, 5.0), 0.9, Planter::kStraw, 1.05);
        }
    }
}

// The autumn after her: the grass has gone pale and lies, the bells of the heather are brown, one or two flowers are late, and every tree stands in its own leaves.
void Undergrowth::plant_autumn(Planter& planter, int column, int row) const {
    const double x0 = (column_ + column) * kCell, y0 = (row_ + row) * kCell;
    const size_t i = cell(column, row);
    const Own own{x0 + 2, y0 + 9};
    const Ground ground = land_.ground[i];
    planter.go_to(Meadow::kOnUpper, static_cast<double>(kIsAwake));
    const auto across = [&](int n) { return x0 + kCell * own(n); };
    const auto down = [&](int n) { return y0 + 0.5 + (kCell - 1) * own(n); };
    // Leaves: a carpet below the crowns that gets thinner outwards, more of them where the wind has laid them down
    double below = 0;
    for (const Thing* const tree : trees_) below = std::max(below, litter_at(*tree, x0 + 4, y0 + 4));
    const double heap = smooth(0.34, 0.66, noise(x0 / 19, y0 / 15, 65)), many = 11 * below * (0.40 + 0.60 * heap) + 0.40 * heap;
    for (int n = 0; n < static_cast<int>(many + own(1)); n++) add_turned(planter, across(100 + n), down(120 + n), own(140 + n));
    if (ground != Ground::kGrass || length(x0 + 4 - kHouse.hearth.x, (y0 + 4 - kHouse.hearth.y) * 1.3) < 25) return;
    const double full = static_cast<double>(land_.full[i]);
    const bool is_heather = heather_at(land_, x0, y0, true);
    const int tufts = is_heather ? 2 : 2 + static_cast<int>(full * 1.6 + own(3));
    for (int n = 0; n < tufts; n++) planter.add_tuft(across(50 + n), down(54 + n), own.between(58 + n, 1.8, 3.4), 3 + static_cast<int>(3 * own(62 + n)), 2.4 + 9.0 * full * own.between(66 + n, 0.6, 1.1), Planter::kStraw);
    if (is_heather) {
        for (int n = 0; n < 3; n++) {
            const double x = across(70 + n), y = down(74 + n), high = own.between(78 + n, 3.2, 6.2), leans = (own(82 + n) - 0.5) * 2.4;
            planter.add_blade(x, y, high, leans, 0.7, Planter::kStraw, 0.50);
        }
    }
    planter.set_hue(1);
    if (own(4) < 0.34) planter.add_blades(across(5), down(6), 2.0 + 2.2 * full * own(7), 0.72);
    if (own(8) < 0.0015) planter.add_flower(across(5), down(6), 5, 0.1, 1.8);
    if (own(9) < 0.012 * below) planter.add_mushroom(across(90), down(91));
}

// Loose straw, as if somebody had carried it through the yard and the wind had been at it since: in tangled heaps, thick at the wall, below the bench and at the woodpile, and thin
// between them. But none of it is ever quite bare there, because every step on it is loud. Which of it lies there, and what a broom and feet do, is in land_straw.cpp.
// Whether stalks that lie there would be seen across the plank of her bench. It stands on legs, so they can only be beside it or below it, and what is below it one does not see.
constexpr double kPlank = 5.6;  // half of its width, with its edge
static bool is_over_bench(double x, double y, double wide, double high, double turn) {
    constexpr double kFar = 18, kHides = 3.5;  // half as long as it is, and so much further north its top lies on the picture
    const double half = high * MeadowCard::kLongStalks / 2;
    for (int i = -6; i <= 6; i++) {
        const double far = half * i / 6, there = x - std::sin(turn * kTau) * far - kHouse.bench.x, down = y + std::cos(turn * kTau) * far - kHouse.bench.y;
        if (std::fabs(there) < kPlank + wide / 2 && down > -kFar - kHides - wide / 2 && down < kFar - 1.5 + wide / 2) return true;
    }
    return false;
}

void Undergrowth::plant_straw(Planter& planter, int column, int row) const {
    planter.go_to(Meadow::kOnUpper, static_cast<double>(kStays));
    const double x0 = (column_ + column) * kCell, y0 = (row_ + row) * kCell, x = x0 + kCell / 2, y = y0 + kCell / 2, front = kHouse.y + kHouse.deep / 2;
    const double wall = std::fabs(x - kHouse.x) < kHouse.wide / 2 + 6 ? 1 - smooth(4, 26, y - front) : 0, bench = 1 - smooth(0.7, 1.7, length((x - kHouse.bench.x) / 24, (y - kHouse.bench.y - 2) / 13));
    const double wood = 1 - smooth(0.8, 1.6, length((x - Bench::kWood.x) / 26, (y - Bench::kWood.y) / 18));
    const double heap = std::max({smooth(0.42, 0.66, noise(x0 / 21, y0 / 13, 711)), wall, bench, wood});
    constexpr int kShort = 2;  // of every cell. They are what one sees at its edge.
    const int count = kShort + static_cast<int>(1.2 + 4.3 * heap + hash(x0, y0, 720));
    // It fell in bunches, so most stalks lie nearly as their neighbours do, and only some across them.
    const double bunch = 1.3 * noise(x0 / 34, y0 / 24, 733);
    for (int n = 0; n < count; n++) {
        const Own own{x0 + 1.7 * n, y0 + 0.9 * n};
        const double turn = own(4) < 0.16 ? own(10) : std::fmod(bunch + 1 + 0.20 * (own(10) - 0.5), 1);
        const double part = static_cast<double>(n) / (count - 1), high = n < kShort ? own.between(8, 6, 9) : own.between(8, 13, 23);
        const double wide = n < kShort ? own.between(7, 1.1, 1.8) : own.between(7, 2.0, 3.1), left = x0 + kCell * own(2), top = y0 + kCell * own(3);
        // What fell against the bench has slid down beside it, and lies along it.
        const bool slides = is_over_bench(left, top, wide, high, turn);
        const double side = left < kHouse.bench.x ? -1 : 1, beside = kHouse.bench.x + side * (kPlank + 1 + wide / 2 + 9 * own(13)), along = own(14) < 0.5 ? 0.04 * own(15) : 0.5 + 0.04 * own(15);
        if (slides && is_over_bench(beside, top, wide, high, along)) continue;
        planter.add_stalks(slides ? beside : left, top, wide, high, slides ? along : turn, 0.7 * own(9) + 0.3 * part, lerp(1, 0.72 + 0.34 * part, heap));
    }
}

// What is left of the beds beside the house: brown stalks, and a last flower
void Undergrowth::plant_old_yard(Planter& planter) const {
    const double left = kHouse.x - kHouse.wide / 2, right = kHouse.x + kHouse.wide / 2;
    planter.go_to(Meadow::kOnUpper, static_cast<double>(kIsAwake));
    for (int n = 0; n < 70; n++) {
        const Own own{n * 7.3 + 1, 911};
        const double side = own(0) < 0.5 ? left - 4 - 24 * own(1) : right + 4 + 26 * own(1), back = own(2), y = kHouse.y - 14 + 12 * back;  // and not before the leaf of a door
        if (!is_here(side, y)) continue;
        if (own(3) < 0.55) planter.add_tuft(side, y, 3.0, 4, 6 + 5 * (1 - back), Planter::kStraw);
        else if (own(3) < 0.95) planter.add_blade(side, y, 6 + 7 * (1 - back), (own(4) - 0.5) * 7, 0.8, Planter::kStraw, 0.55);
        else planter.add_flower(side, y, 8, 0.1, 2.0);
    }
}

// --- With water ------------------------------------------------------------------------------------------------------

void Undergrowth::plant_green(Planter& planter, int column, int row) const {
    const double x0 = (column_ + column) * kCell, y0 = (row_ + row) * kCell;
    const size_t i = cell(column, row);
    const Ground ground = land_.ground[i];
    planter.go_to(Meadow::kOnUpper, static_cast<double>(kIsAwake));
    planter.set_hue(0.20 + 0.62 * noise(x0 / 85, y0 / 85, 31));
    const Own cell_own{x0, y0};
    if (ground != Ground::kGrass && ground != Ground::kSand) {  // a few blades on the ways, and moss where it is wet
        if (ground == Ground::kBed || land_.solid[i]) return;
        if (cell_own(0) < 0.20) planter.add_blades(x0 + kCell * cell_own(1), y0 + 1 + 6 * cell_own(2), 3 + 1.8 * cell_own(3), 0.9);
        const Place here = place_at(x0 + 4, y0 + 4);
        if (cell_own(4) < 0.10 + 0.30 * here.shade) planter.add_fallen(x0 + 8 * cell_own(5), y0 + 1 + 6 * cell_own(6));
        if (cell_own(7) < 0.05 + 0.18 * here.bank) planter.add_moss(x0 + 8 * cell_own(8), y0 + 1 + 6 * cell_own(9), cell_own.between(10, 1.0, 2.4), MeadowCard::kFresh);
        return;
    }
    if (is_brim(i)) {
        const double much = noise(x0 / 19, 4, 81);
        for (int n = 0; n < 12; n++) planter.add_blades(x0 + kCell * cell_own(100 + n), y0 + 0.5 + 7 * cell_own(120 + n), 3 + 6 * much * cell_own.between(140 + n, 0.5, 1.2), 0.92);
        return;
    }
    if (land_.solid[i]) return;
    constexpr int kAcross = 3;
    constexpr double kPart = static_cast<double>(kCell) / kAcross;
    for (int n = 0; n < kAcross * kAcross; n++) {
        const double from_x = x0 + n % kAcross * kPart, from_y = y0 + n / kAcross * kPart;
        const Own own{from_x, from_y};
        // Nobody sees where one cell ends: some of it leans out over the next one.
        const double x = from_x + own(0) * kPart + (own(20) - 0.5) * 6, y = clamp(from_y + own(1) * kPart + (own(21) - 0.5) * 5, row_ * kCell + 0.3, (row_ + rows_) * kCell - 0.3);
        const Place here = place_at(x, y);
        if (here.inside > -3) continue;
        const double wild = std::max({here.shade, 0.75 * here.bank, 0.8 * here.full}), used = here.used;
        const double much = std::max(wild * (0.45 + 0.55 * here.thick), 0.86 * here.thick) * (1 - 0.72 * used);
        const double bare = (1 - here.thick) * (1 - wild) * (1 - used);
        const double mats = std::max(patch(x, y, 40, 0.57, 0.68, 42), 0.8 * bare * patch(x, y, 22, 0.50, 0.62, 43)) * (1 - used);
        if (own(15) < 0.30 * mats) add_low(planter, x, y, MeadowCard::kMat, own.between(16, 4.8, 7.6));
        if (own(17) < 0.62 * mats) continue;
        if (own(9) < 0.88 * much + 0.05 * (1 - used)) {
            const double high = std::min(3.0 + 1.8 * much * own(2) + 1.6 * here.thick * own(3) + wild * wild * own.between(5, 0.4, 5.0), 9.0);
            planter.add_blades(x, y, high, 1 - 0.30 * here.shade);
            if (own(6) < 0.34 * much) planter.add_blade(x + (own(7) - 0.5) * 4, y, high * own.between(8, 1.25, 1.9) + 0.6, (own(10) - 0.5) * 7, 0.8);
        } else if (own(11) < 0.060 * here.thick * (1 - used)) {
            planter.add_tuft(x, y, own.between(12, 2.0, 3.8), 5 + static_cast<int>(3 * own(13)), own.between(14, 5.5, 11.5));
        } else if (used < 0.6 && own(11) > 1 - 0.40 * patch(x, y, 40, 0.60, 0.70, 44)) {
            planter.add_clover(x, y);
        }
    }
    // What stands by itself: ferns in the shade and at the banks, broad leaves, and flowers, a few of one kind close together
    const double x = x0 + 1 + 6 * cell_own(4), y = y0 + 1 + 6 * cell_own(5);
    const Place here = place_at(x, y);
    if (here.inside > -5) return;
    const double damp = std::max(here.shade, here.bank * patch(x, y, 52, 0.42, 0.62, 45));
    if (cell_own(6) < 0.15 * damp * (1 - here.used)) planter.add_fern(x, y, cell_own.between(7, 7.5, 14.0));
    if (cell_own(8) < 0.05 + 0.10 * damp) add_low(planter, x0 + 8 * cell_own(9), y0 + 1 + 6 * cell_own(10), MeadowCard::kRosette, cell_own.between(11, 4.8, 7.6));
    if (cell_own(12) < 0.022 * damp) planter.add_mushroom(x, y);
    if (cell_own(13) < 0.16 * here.shade) planter.add_fallen(x0 + 8 * cell_own(14), y0 + 1 + 6 * cell_own(15));
    if (ground == Ground::kSand) {
        // Seeds have waited in there for years. After rain a desert blooms all at once, each kind of flowers in fields of its own.
        const double field = noise(x0 / 52, y0 / 52, 47), kind = noise(x0 / 105, y0 / 105, 48) + 0.12 * (cell_own(60) - 0.5);
        for (int n = field > 0.40 ? static_cast<int>(3.4 * smooth(0.40, 0.62, field) + cell_own(61)) : 0; n > 0; n--) {
            const double at_x = x0 + 8 * cell_own(62 + n), at_y = y0 + 0.5 + 7 * cell_own(66 + n), high = cell_own.between(70 + n, 4.0, 8.0);
            if (kind < 0.44) planter.add_bloom(at_x, at_y, high, MeadowCard::kPoppy, 2.5);
            else if (kind < 0.56) planter.add_bloom(at_x, at_y, high * 0.8, MeadowCard::kPrimrose, 2.2);
            else planter.add_flower(at_x, at_y, high, cell_own.between(74 + n, 0.7, 1.0), 1.7);
        }
        return;
    }
    const double meadow = noise(x0 / 64, y0 / 64, 37) - 0.30 * here.shade;
    if (meadow > 0.50 && cell_own(16) < 0.50) {
        const double hue = clamp(noise(x0 / 90, y0 / 90, 38) * 1.3 - 0.1, 0, 1);
        for (int n = 1 + static_cast<int>(3 * cell_own(17)); n > 0; n--) {
            planter.add_flower(x + (cell_own(20 + n) - 0.5) * 7, clamp(y + (cell_own(30 + n) - 0.5) * 5, y0 + 0.5, y0 + kCell - 0.5), 3.5 + 5 * here.full * cell_own.between(40 + n, 0.6, 1.1), hue, cell_own.between(50 + n, 1.1, 1.8));
        }
    } else if (cell_own(18) < 0.012) {
        planter.add_bloom(x, y, cell_own.between(19, 6.5, 9.5), cell_own(21) < 0.5 ? MeadowCard::kPoppy : MeadowCard::kCornflower, 2.6);
    }
}

void Undergrowth::plant_reed(Planter& planter, int column, int row) const {
    const double x0 = (column_ + column) * kCell, y0 = (row_ + row) * kCell, much = static_cast<double>(land_.reed[cell(column, row)]);
    const Own own{x0 + 3, y0 + 5};
    planter.go_to(Meadow::kOnUpper, static_cast<double>(kIsDry));
    for (int n = 0; n < 2; n++) planter.add_tuft(x0 + 8 * own(n), y0 + 0.5 + 7 * own(10 + n), 1.8, 4, 5 + 10 * own(20 + n) * much, Planter::kStraw);
    planter.go_to(Meadow::kOnUpper, static_cast<double>(kIsAwake));
    for (int n = 0; n < 4; n++) {
        const double x = x0 + 8 * own(30 + n), y = y0 + 0.5 + 7 * own(40 + n);
        // Darker than the grass at the bank, and darkest where it stands in the water
        for (int part = 0; part < 3; part++) {
            const double high = (5.5 + (7.0 + 3.2 * own(50 + n)) * much) * (part == 0 ? 1 : part == 1 ? 0.72 : 0.40);
            MeadowCard card;
            card.kind = MeadowCard::kBlades, card.x = x + own(60 + 3 * n + part) - 0.5, card.y = y - 1 + 1.1 * part, card.wide = 1.9 + 0.2 * part, card.high = high, card.count = 5;
            card.lean = (own(70 + 3 * n + part) - 0.5) * 3, card.number = own(80 + 3 * n + part), card.hue = 0.15 + 0.25 * own(90 + n), card.light = part == 2 ? 0.34 : 0.72;
            planter.add(card);
        }
    }
}

// What the lake has left behind: the reed of its old shore in thick bleached clumps, all of them about as high and some snapped, and small stones along the lines at
// which the water has stood.
void Undergrowth::plant_bare_bed(Planter& planter, int column, int row) const {
    const double x0 = (column_ + column) * kCell, y0 = (row_ + row) * kCell, bed = inside_at(x0 + 4, y0 + 4);
    if (bed < -6 || inside_now(x0 + 4, y0 + 4, land_.shores_lost) > -1) return;
    const Own own{x0 + 7, y0 + 2};
    planter.go_to(Meadow::kOnUpper, static_cast<double>(kIsAwake));
    if (bed > 0 && own(0) < 0.16) planter.add_pebble(x0 + 8 * own(1), y0 + 0.5 + 7 * own(2), 0.7 + 1.3 * own(3), own(4) < 0.5 ? Planter::kOchre : Planter::kGrey);
    const double much = static_cast<double>(land_.reed[cell(column, row)]), clump = smooth(0.40, 0.62, noise(x0 / 15, y0 / 12, 68));
    if (much <= 0) return;
    for (int n = 0; n < 7; n++) {
        if (own(10 + n) > 0.10 + 0.85 * clump) continue;
        const double x = x0 + 8 * own(20 + n), y = y0 + 0.5 + 7 * own(30 + n), high = own(40 + n) < 0.22 ? 3.5 + 2 * own(50 + n) : 8 + 3 * own(50 + n) * much;
        MeadowCard card;
        card.kind = MeadowCard::kStraw, card.x = x, card.y = y, card.wide = own.between(60 + n, 2.0, 3.0), card.high = high, card.count = 5;
        card.lean = (own(70 + n) - 0.35) * 5, card.number = own(80 + n), card.hue = own.between(90 + n, 0.3, 0.6), card.light = own.between(100 + n, 0.85, 1.15);
        planter.add(card);
    }
}

// The first of all that comes, where the earth is bare and has stayed wet: along the lines that the water has left, and further up between the straw. They stand in small
// groups, and later the grass is higher than they are.
void Undergrowth::plant_shoots(Planter& planter, int column, int row) const {
    const double x0 = (column_ + column) * kCell, y0 = (row_ + row) * kCell, inside = inside_at(x0 + 4, y0 + 4);
    if (inside > 0.5 || inside < -64 || land_.solid[cell(column, row)] || land_.ground[cell(column, row)] == Ground::kPath) return;
    const Own own{x0 + 1, y0 + 7};
    const double at_line = 1 - smooth(4, 16, -inside), group = patch(x0, y0, 21, 0.44, 0.66, 49);
    planter.go_to(Meadow::kOnUpper, static_cast<double>(kIsShoot));
    planter.set_hue(0.9);
    for (int n = 0; n < 7; n++) {
        const double x = x0 + 8 * own(n), y = y0 + 0.5 + 7 * own(10 + n);
        if (own(20 + n) > group * (0.20 + 0.62 * at_line) || inside_at(x, y) > -1.2) continue;
        planter.add_tuft(x, y, own.between(30 + n, 1.3, 2.1), 4, own.between(40 + n, 4.6, 8.6), Planter::kGreen);
    }
}

// Around a trunk it is damp and nobody walks: ferns at its sides, moss between its roots, mushrooms before them and leaves all around.
// Where a ledge has broken off, some of its turf has come down with the earth. It lies there in pieces and grows on.
void Undergrowth::plant_sods(Planter& planter, const Thing& ledge) const {
    if (static_cast<LedgeForm>(static_cast<int>(ledge.look)) != LedgeForm::kBroken) return;
    const Own own{ledge.x, ledge.y};
    for (int sod = 0; sod < 8; sod++) {
        const double down = own.between(600 + 40 * sod, -4, 48), x = ledge.x + own.between(601 + 40 * sod, -1, 1) * (12 + 0.45 * std::max(down, 0.0)), y = ledge.y + down, size = own.between(602 + 40 * sod, 0.6, 1.3);
        if (std::min(length(x - ledge.x + 12, down - 19), length(x - ledge.x - 9, down - 23)) < 17) continue;  // There lie the two stones that broke off.
        for (int n = 0; n < 7; n++) {
            const double at_x = x + 5.5 * size * (own(603 + 40 * sod + 3 * n) - 0.5) * 2, at_y = y + 2.6 * size * (own(604 + 40 * sod + 3 * n) - 0.5) * 2, high = size * own.between(605 + 40 * sod + 3 * n, 3.5, 7.5);
            if (!is_here(at_x, at_y)) continue;
            planter.go_to(Meadow::kOnUpper, static_cast<double>(kIsDry));
            planter.set_hue(0.75);
            planter.add_tuft(at_x, at_y, 2.4, 4, high, Planter::kStraw);
            planter.go_to(Meadow::kOnUpper, static_cast<double>(kIsAwake));
            planter.set_hue(0.5);
            planter.add_blades(at_x, at_y, high, 0.94);
        }
    }
}

// The turf on top of a bank. The wind goes over it all year: it is short and thin, with bare earth in it. If it stood high the bank would look like a hedge.
void Undergrowth::plant_bank(Planter& planter, const Thing& bank) const {
    if (bank.deep < 5) return;
    const Own own{bank.x, bank.y};
    const double turn = (bank.look - 0.5) * kTau;
    for (int n = 0; n < 20; n++) {
        const double along = own(400 + 5 * n), front = turf_reach(bank, along) - 0.9, back = 11 * own(401 + 5 * n), out = front - back;
        const double x = bank.x + along * bank.r + std::cos(turn) * out, y = bank.y + along * bank.wide + std::sin(turn) * out, much = noise(x / 9, y / 9, 82);
        if (much < 0.42 || !is_here(x, y)) continue;
        const double high = (1.4 + 2.8 * much) * own.between(402 + 5 * n, 0.7, 1.2);
        planter.go_to(Meadow::kOnUpper, static_cast<double>(kIsDry));
        planter.set_hue(0.75);
        planter.add_tuft(x, y, own.between(403 + 5 * n, 1.4, 2.8), 4, high, Planter::kStraw);
        planter.go_to(Meadow::kOnUpper, static_cast<double>(kIsAwake));
        planter.set_hue(0.5);
        planter.add_blades(x, y, high, 0.94);
    }
}

// The turf over a ledge. Nobody treads there: it is thick and long, in clumps, and hides where the stone begins.
void Undergrowth::plant_brim(Planter& planter, const Thing& ledge) const {
    if (ledge.deep < 5 || !has_turf(ledge)) return;
    const Own own{ledge.x, ledge.y};
    // On a high wall, and where the land behind it is bare, the wind keeps it short, and it has gaps: a hedge would hide how deep it goes down.
    const int behind = static_cast<int>(clamp((ledge.y - 20) / kCell, 0, land_.rows - 1)) * land_.columns + static_cast<int>(clamp(ledge.x / kCell, 0, land_.columns - 1));
    const bool is_windy = ledge.deep > kWallFrom || land_.full[static_cast<size_t>(behind)] <= 0;
    const int many = static_cast<int>(ledge.r * 2 * (is_windy ? 1.5 : 2.6));
    for (int n = 0; n < many; n++) {
        const double across = own.between(300 + 5 * n, -1, 1) * ledge.r, x = ledge.x + across, y = ledge.y + turf_front(ledge, across) - 0.4 - 11 * std::pow(own(301 + 5 * n), 1.3);
        const double cell_x = std::floor(x / kCell) - column_, cell_y = std::floor(y / kCell) - row_, much = (0.3 + 0.7 * noise(x / 15, y / 30, 81)) * (is_windy ? 0.45 : 1);
        if (is_windy && noise(x / 24, y / 24, 82) < 0.42) continue;
        if (cell_x < 0 || cell_y < 0 || cell_x >= columns_ || cell_y >= rows_) continue;
        planter.go_to(Meadow::kOnUpper, static_cast<double>(kIsDry));
        planter.set_hue(0.75);
        planter.add_tuft(x, y, own.between(302 + 5 * n, 1.6, 3.4), 4 + static_cast<int>(3 * own(303 + 5 * n)), 2.5 + 9 * much * own.between(304 + 5 * n, 0.5, 1.1), Planter::kStraw);
        planter.go_to(Meadow::kOnUpper, static_cast<double>(kIsAwake));
        planter.set_hue(0.5);
        planter.add_blades(x, y, 2.5 + 7 * much * own.between(304 + 5 * n, 0.5, 1.1), 0.94);
    }
}

void Undergrowth::plant_roots(Planter& planter, const Thing& tree) const {
    const Own own{tree.x, tree.y};
    const double wide = 11 * tree.r;
    planter.go_to(Meadow::kOnUpper, static_cast<double>(land_.is_home ? kIsDry : kIsAwake));
    for (int n = 0; n < 8; n++) {
        const double x = tree.x + (n % 2 ? 1 : -1) * wide * own.between(40 + n, 1.4, 3.2), y = tree.y + wide * own.between(50 + n, -0.9, 1.7);
        if (own(60 + n) < 0.72 && is_free(x, y)) planter.add_fern(x, y, own.between(70 + n, 7.0, 13.5));
    }
    for (int n = 0; n < 4; n++) {
        const double turn = own(220 + n) * kPi, far = own.between(230 + n, 1.6, 2.7) * wide, x = tree.x + std::cos(turn) * far, y = tree.y + std::sin(turn) * far * 0.8;
        if (is_free(x, y)) add_low(planter, x, y, MeadowCard::kRosette, own.between(250 + n, 5.2, 7.8));
    }
    for (int n = 0; n < 9; n++) {
        const double turn = own.between(100 + n, -0.1, 1.1) * kPi, far = own.between(110 + n, 1.3, 2.5) * wide, x = tree.x + std::cos(turn) * far, y = tree.y + 5 + std::sin(turn) * far * 0.85;
        if (is_free(x, y)) planter.add_moss(x, y, own.between(120 + n, 1.2, 3.0), own(130 + n) < 0.6 ? MeadowCard::kDeep : MeadowCard::kFresh);
    }
    // Some of them have a little light of their own, which one only sees at night.
    if (own(150) < 0.5) {
        const bool glows = own(149) < 0.45;
        for (int n = 0; n < 4; n++) {
            const double x = tree.x + (own(151) - 0.5) * wide * 2.6 + (n - 1.5) * 3.1, y = tree.y + wide * 1.7 + (own(152 + n) - 0.5) * 3;
            if (!is_free(x, y) || own(156 + n) > 0.8) continue;
            if (glows) planter.add_mushroom(x, y, own.between(160 + n, 1.2, 2.0), own.between(164 + n, 2.4, 4.4), MeadowCard::kTeal);
            else planter.add_mushroom(x, y);
        }
    }
    for (int n = 0; n < 12; n++) {
        const double turn = own(180 + n) * kTau, far = own.between(200 + n, 1.4, 4.2) * wide, x = tree.x + std::cos(turn) * far, y = tree.y + std::sin(turn) * far * 0.8;
        if (is_free(x, y)) planter.add_fallen(x, y);
    }
}

void Undergrowth::plant_yard(Planter& planter) const {
    const double left = kHouse.x - kHouse.wide / 2, right = kHouse.x + kHouse.wide / 2;
    planter.go_to(Meadow::kOnUpper, static_cast<double>(kIsDry));
    // Tall ones in a bed on both sides of the house. They stand close, and the highest behind.
    for (int n = 0; n < 110; n++) {
        const Own own{n * 7.3 + 1, 911};
        const double side = own(0) < 0.5 ? left - 4 - 24 * own(1) : right + 4 + 26 * own(1), back = own(2), y = kHouse.y - 14 + 12 * back;  // and not before the leaf of a door
        if (!is_here(side, y)) continue;
        planter.set_hue(0.35);
        if (own(3) < 0.35) planter.add_tuft(side, y, 2.6, 5, 9 + 5 * (1 - back));
        else if (own(3) < 0.80) planter.add_flower(side, y, 7 + 9 * (1 - back) * own.between(4, 0.6, 1), own(5), own.between(6, 1.7, 2.5));
        else planter.add_bloom(side, y, 6 + 7 * (1 - back), own(5) < 0.6 ? MeadowCard::kPoppy : MeadowCard::kCornflower, 2.6);
    }
    // Low green where the yard is not trodden: more of it, the further one is from the way between the doors, the fire and the path.
    for (int n = 0; n < 900; n++) {
        const Own own{n * 3.1 + 5, 977};
        const double x = kHouse.x + (own(0) - 0.5) * 250, y = kHouse.y + 2 + 96 * own(1);
        if (!is_here(x, y) || is_free(x, y)) continue;
        const double from_way = std::min({length(x - 372, y - 214) - 26, std::fabs(y - (208 + 0.12 * (x - 275))) - 9, length(x - kHouse.hearth.x, y - kHouse.hearth.y) - 24, std::fabs(y - 283 - 0.12 * (x - 400)) - 10});
        if (y < Indoors::kFront + 9 && std::fabs(x - kHouse.x) < kHouse.wide / 2) continue;
        if (own(2) > 0.62 * smooth(0, 22, from_way) * smooth(0.36, 0.58, noise(x / 26, y / 26, 61))) continue;
        planter.set_hue(0.75 + 0.25 * own(3));
        if (own(4) < 0.62) planter.add_tuft(x, y, own.between(5, 1.4, 2.4), 4, own.between(6, 2.6, 5.4), Planter::kStraw);
        else if (own(4) < 0.82) planter.add_blades(x, y, own.between(5, 2.4, 4.0), 0.85);
        else if (own(4) < 0.90) planter.add_flower(x, y, own.between(5, 2.4, 4.2), 0.1, 1.5);
        else planter.add_clover(x, y);
    }
}

}  // namespace reclaim
