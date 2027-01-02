#include "game/look/cover.h"

#include <algorithm>
#include <cmath>

namespace reclaim {

namespace {

// For now only one place is laid like this: where the way crosses the old channel.
constexpr double kMiddleX = 640, kMiddleY = 630, kWide = 262, kDeep = 176, kFrays = 46;

}  // namespace

Cover::Cover(const Land& land, const OldWorks& works) : land_(land), works_(works) {
    if (land.is_home) return;
    trodden_.assign(static_cast<size_t>(land.columns * land.rows), 0);
    for (int row = 0; row < land.rows; row++) {
        for (int column = 0; column < land.columns; column++) {
            if (there_at(column * kCell, row * kCell) <= 0) continue;
            double most = 0;
            for (int down = -4; down <= 4; down++) {
                for (int across = -4; across <= 4; across++) {
                    const int c = column + across, r = row + down;
                    if (c < 0 || r < 0 || c >= land.columns || r >= land.rows) continue;
                    if (land.ground[static_cast<size_t>(r * land.columns + c)] == Ground::kPath) most = std::max(most, 1 - smooth(0.4, 4.4, length(across, down)));
                }
            }
            trodden_[static_cast<size_t>(row * land.columns + column)] = static_cast<float>(most);
        }
    }
    for (const Thing& thing : land.things) {
        if (there_at(thing.x, thing.y) <= 0) continue;
        if (thing.kind == Thing::kLedge) {
            // Where it has broken off lie its slabs (add_ledge).
            constexpr double kSlabs[][4] = {{-12, 21, 13, 9}, {11, 27, 11, 8}, {-1, 37, 6, 5}};
            if (static_cast<LedgeForm>(static_cast<int>(thing.look)) == LedgeForm::kBroken) for (const auto& slab : kSlabs) stones_.push_back({thing.x + slab[0], thing.y + slab[1], slab[2], slab[3], 0, false});
            banks_.push_back({thing.x, thing.y, thing.r, thing.wide, thing.deep});
            continue;
        }
        if (thing.kind == Thing::kTree) {  // Its roots lie bare: the wind has carried off what was between them.
            holds_.push_back({thing.x, thing.y + 5, 21 * thing.r, 15 * thing.r, hash(thing.x, thing.y, 601), false});
            roots_.push_back({thing.x, thing.y + 6, 21 * thing.r, 0});
            continue;
        }
        const double r = std::max(thing.r, 6.0);
        holds_.push_back({thing.x, thing.y - r * 0.3, r * 1.25, r * 0.85, hash(thing.x, thing.y, 601), false});
    }
    // Loose stones lie where nothing has closed over them, two or three together and then none for a while.
    constexpr double kApart = 27;
    for (double y = kMiddleY - kDeep; y < kMiddleY + kDeep; y += 0.7 * kApart) {
        for (double x = kMiddleX - kWide; x < kMiddleX + kWide; x += kApart) {
            const double at_x = x + kApart * hash(x, y, 671), at_y = y + 0.7 * kApart * hash(x, y, 672), r = 2.8 + 5.0 * std::pow(hash(x, y, 673), 2);
            if (noise(at_x / 60, at_y / 45, 674) < 0.38 || works.beside(at_x, at_y).out() < 14 || there_at(at_x, at_y) < 0.6 || trodden_at(at_x, at_y) > 0.62 + 0.36 * hash(x, y, 676)) continue;
            const int column = static_cast<int>(at_x) / kCell, row = static_cast<int>(at_y) / kCell;
            if (land.solid[static_cast<size_t>(row * land.columns + column)]) continue;
            loose_.push_back({at_x, at_y, r, hash(x, y, 675)});
            holds_.push_back({at_x, at_y, r * 1.3, r * 0.95, hash(x, y, 675), false});
        }
    }
    // The clumps: a few large ones close together, and nothing at all in other places
    constexpr double kApartX = 46, kApartY = 31;
    for (double y = kMiddleY - kDeep; y < kMiddleY + kDeep; y += kApartY) {
        for (double x = kMiddleX - kWide; x < kMiddleX + kWide; x += kApartX) {
            const auto own = [&](int which) { return hash(x, y, 610 + which); };
            const double at_x = x + kApartX * 0.8 * own(0), at_y = y + kApartY * 0.8 * own(1);
            const OldWorks::Beside beside = works.beside(at_x, at_y);
            // In the lee of the channel it is thick, on its windy side there is little.
            const double lee = beside.across < 0 ? 1 - smooth(10, 74, beside.out()) : 0, windy = beside.across > 0 ? 1 - smooth(6, 40, beside.out()) : 0;
            const double many = noise(at_x / 95, at_y / 74, 650) + 0.34 * lee - 0.26 * windy;
            if (many < 0.41 || beside.out() < -2 || trodden_at(at_x, at_y) > 0.55) continue;
            const double large = lerp(20, 50, smooth(0.38, 0.68, many)) * lerp(0.8, 1.2, own(2));
            holds_.push_back({at_x, at_y, large, large * lerp(0.50, 0.72, own(3)), own(4), true});
            if (own(5) < 0.42 && large > 25) groups_.push_back({at_x + large * 0.42, at_y - 2, large * 0.24, own(6)});
        }
    }
    sort_holds();
}

namespace {
constexpr double kEast = 7.5, kWest = 2.3, kBeside = 2.3;  // So many times as large as a hold is what it changes around it.
constexpr int kSquaresAcross = static_cast<int>(2 * kWide + 48) / 16 + 1, kSquaresDown = static_cast<int>(2 * kDeep + 48) / 16 + 1;
}  // namespace

void Cover::sort_holds() {
    near_.assign(static_cast<size_t>(kSquaresAcross * kSquaresDown), {});
    for (size_t i = 0; i < holds_.size(); i++) {
        const Hold& hold = holds_[i];
        const auto square = [](double at, double from, int all) { return std::clamp(static_cast<int>(std::floor((at - from) / kSquare)), 0, all - 1); };
        const double west = kMiddleX - kWide - 24, north = kMiddleY - kDeep - 24;
        const int left = square(hold.x - kWest * hold.wide, west, kSquaresAcross), right = square(hold.x + (hold.grows ? 3.4 : kEast) * hold.wide, west, kSquaresAcross);
        const int top = square(hold.y - kBeside * hold.deep, north, kSquaresDown), bottom = square(hold.y + kBeside * hold.deep, north, kSquaresDown);
        for (int row = top; row <= bottom; row++) for (int column = left; column <= right; column++) near_[static_cast<size_t>(row * kSquaresAcross + column)].push_back(static_cast<uint16_t>(i));
    }
}

const std::vector<uint16_t>& Cover::holds_at(double x, double y) const {
    const int column = std::clamp(static_cast<int>((x - kMiddleX + kWide + 24) / kSquare), 0, kSquaresAcross - 1), row = std::clamp(static_cast<int>((y - kMiddleY + kDeep + 24) / kSquare), 0, kSquaresDown - 1);
    return near_[static_cast<size_t>(row * kSquaresAcross + column)];
}

bool Cover::is_stone(double x, double y) const {
    if (works_.is_stone(x, y)) return at(x, y).drift < 0.7;
    if (std::any_of(loose_.begin(), loose_.end(), [&](const Loose& one) { return length(x - one.x, (y - one.y) * 1.3) < one.r; })) return true;
    return std::any_of(stones_.begin(), stones_.end(), [&](const Hold& one) { return length((x - one.x) / one.wide, (y - one.y) / one.deep) < 1; });
}

double Cover::there_at(double x, double y) const {
    const double rag = (noise(x / 26, y / 26, 602) - 0.5) * 40;
    return smooth(0, kFrays, std::min(kWide - std::fabs(x - kMiddleX), kDeep - std::fabs(y - kMiddleY)) + rag);
}

double Cover::trodden_at(double x, double y) const {
    // The way is made of cells. Its edge must not show them, so it wanders.
    const double aside = 30 * (noise(x / 31, y / 27, 661) - 0.5) + 10 * (noise(x / 9, y / 8, 662) - 0.5), beyond = 26 * (noise(x / 29, y / 33, 663) - 0.5);
    const double across = clamp((x + aside) / kCell - 0.5, 0, land_.columns - 1.001), down = clamp((y + beyond) / kCell - 0.5, 0, land_.rows - 1.001);
    const int column = static_cast<int>(across), row = static_cast<int>(down);
    const float* const at = &trodden_[static_cast<size_t>(row * land_.columns + column)];
    const auto one = [&](int c, int r) { return static_cast<double>(at[r * land_.columns + c]); };
    return lerp(lerp(one(0, 0), one(1, 0), across - column), lerp(one(0, 1), one(1, 1), across - column), down - row);
}

// The wind takes the soil of an edge, so the grass is thin and short there. Behind it, where the soil stays, it is high. Below it lies what has come down.
void Cover::lay_bank(double x, double y, double rag, double fine, Spot& spot, double& kinds) const {
    double lip = 0, behind = 0, foot = 0, sand = 0;
    for (const Bank& bank : banks_) {
        const double past = std::max(std::fabs(x - bank.x) - bank.half - 1.5, 0.0);
        if (past > 44) continue;
        const double south = y - bank.y - bank.slope * clamp(x - bank.x, -bank.half, bank.half), north = -south + 9 * rag;
        if (south < -84 || south > 34) continue;
        // None of them ends like a wall: what grows behind it reaches further than the edge itself.
        const double much = smooth(5, 13, bank.high), close = much * smooth(9, 1, past + 5 * rag), far = much * smooth(40, 6, past + 26 * rag);
        if (south < 0) {
            lip = std::max(lip, close * smooth(19, 12, north)), behind = std::max(behind, far * smooth(13, 21, north) * smooth(70, 40, north + 24 * rag));
        } else {
            foot = std::max(foot, close * smooth(15, 5, south + 6 * rag)), sand = std::max(sand, close * smooth(4, 8, south) * smooth(25, 14, south + 12 * rag));
        }
    }
    spot.washed *= 1 - lip, spot.moss *= 1 - lip, spot.sand *= 1 - lip;
    spot.carpet = lerp(spot.carpet, smooth(-0.10, 0.12, rag + 0.4 * fine), lip), spot.high = lerp(spot.high, 0.10, lip);
    spot.carpet = std::max(spot.carpet, behind), spot.high = std::max(spot.high, 0.95 * behind);
    if (std::max(lip, behind) > 0.5) kinds = 1;
    if (foot <= 0 && sand <= 0) return;
    spot.sand = std::max(spot.sand, sand * smooth(0.42, 0.52, noise(x / 17, 5, 645)));
    spot.foot = foot * (1 - 0.6 * spot.sand), spot.carpet *= 1 - spot.foot, spot.moss *= 1 - spot.foot;
}

Cover::Spot Cover::at(double x, double y) const {
    Spot spot;
    if (trodden_.empty() || std::fabs(x - kMiddleX) > kWide + 20 || std::fabs(y - kMiddleY) > kDeep + 20) return spot;
    spot.there = there_at(x, y);
    if (spot.there <= 0) return spot;
    const double rag = noise(x / 9, y / 7, 603) - 0.5, fine = noise(x / 3.2, y / 2.6, 604) - 0.5;
    spot.trodden = smooth(0.30, 0.78, trodden_at(x, y) + 0.30 * rag);
    double calm = 0, kinds = 0, most = 0, heaped = 0;
    for (const uint16_t which : holds_at(x, y)) {
        const Hold& hold = holds_[which];
        const double u = (x - hold.x) / hold.wide, v = (y - hold.y) / hold.deep, far = length(u, v);
        if (far > (hold.grows ? 3.4 : 7.5)) continue;
        const double inside = 1 - far + 0.62 * rag + 0.22 * fine;
        if (hold.grows) {
            const double carpet = smooth(0.02, 0.16, inside);
            // Short where the wind has it, and highest just before it ends in the lee
            const double high = smooth(-0.85, 0.55, u) * smooth(0.02, 0.34, inside) * (0.75 + 0.25 * hold.own);
            if (carpet * (0.3 + high) > most) most = carpet * (0.3 + high), kinds = hold.own < 0.60 ? 0 : 1;
            spot.carpet = std::max(spot.carpet, carpet), spot.high = std::max(spot.high, high);
        }
        const double long_ = hold.grows ? 1.3 : 5.2 + 1.6 * hold.own;  // A stone lets nothing through, so its tail is the longest.
        if (!hold.grows) spot.washed = std::max(spot.washed, 0.8 * smooth(1.35, 1.0, far + 0.3 * rag));
        const double behind = (u - 0.35) / long_;
        if (behind > 0 && behind < 1) {
            const double tail = smooth(0.03, 0.17, 0.96 * (1 - behind) + 0.24 * rag - std::fabs(v)) * (hold.grows ? smooth(0, 0.35, behind + 0.5 * rag) : 1);
            spot.sand = std::max(spot.sand, tail);
            calm += tail * (1 - 0.6 * behind);
        }
        spot.washed = std::max(spot.washed, smooth(1.62, 1.12, far + 0.35 * rag) * smooth(0.25, -0.55, u));
    }
    for (const Group& root : roots_) {  // Nothing grows on them.
        const double bare = smooth(1.12, 0.92, length(x - root.x, (y - root.y) * 1.35) / root.wide + 0.3 * rag);
        spot.carpet *= 1 - bare, spot.root = std::max(spot.root, bare);
    }
    lay_bank(x, y, rag, fine, spot, kinds);
    const OldWorks::Beside beside = works_.beside(x, y);
    const double out = beside.out() + 3 * rag;
    spot.inside = smooth(1.5, -1.5, out), spot.deep = beside.deep;
    if (beside.across < 0) calm += 0.95 * (1 - smooth(8, 34, out));
    else spot.washed = std::max(spot.washed, 0.85 * smooth(26, 10, out) * smooth(0.36, 0.56, noise(x / 24, y / 24, 605)));
    spot.moss = smooth(0.44, 0.58, calm + 0.55 * rag + 0.50 * (noise(x / 21, y / 17, 606) - 0.5)) * (1 - spot.root);
    // Earth and grass climb over its edge where it is calm, and hang down before the wall.
    if (beside.across < 0 && beside.out() > -1.5 && beside.out() < 12) {
        const double over = smooth(0.50, 0.58, noise(beside.along / 21, 3.0, 643) + 0.3 * fine);
        if (over > spot.carpet) spot.carpet = over, spot.high = std::max(spot.high, 0.42 * over), kinds = 1;
    }
    if (spot.inside > 0 && beside.out() < -1.5) {
        // Sand has blown over its windy edge and lies against it. The foot of the other wall is bare, and in its shade some of the night's damp is left.
        const double filled = smooth(17, 7, beside.deep), sand = smooth(-13, 7, beside.across + 13 * rag);
        // Where it has filled up something grows again, in a few clumps, and low before the wall, so that one sees that.
        const double before_wall = smooth(5, -7, beside.across), clump = smooth(0.46, 0.60, noise(x / 24, y / 17, 646) + 0.25 * rag - 0.12 * before_wall);
        const double way_down = smooth(works_.bridge_ends() + 24, works_.bridge_ends() + 44, beside.along) * smooth(21, 15, beside.deep);  // trodden bare
        spot.carpet *= 1 - spot.inside * (1 - 0.9 * filled * clump * (1 - way_down)), spot.high *= 1 - spot.inside * lerp(0.4, 0.85, before_wall);
        spot.sand = lerp(spot.sand, std::max(sand, filled * 0.7), spot.inside);
        spot.washed *= 1 - spot.inside;
        spot.moss = lerp(spot.moss, std::max(0.9 * smooth(0.52, 0.68, noise(x / 15, y / 11, 607)) * (1 - sand), filled * smooth(0.45, 0.6, noise(x / 19, y / 15, 608))), spot.inside);
        spot.wall = spot.inside * smooth(-13, -22, beside.across) * smooth(8, 20, beside.deep);
        spot.damp = spot.inside * smooth(-4, -17, beside.across) * smooth(works_.bridge_ends() + 58, works_.bridge_ends() + 20, beside.along) * smooth(works_.bridge_ends(), works_.bridge_ends() + 5, beside.along);
        spot.trodden *= 1 - spot.inside;
        if (way_down > 0) spot.sand *= 1 - 0.8 * way_down, spot.moss *= 1 - way_down, spot.trodden = std::max(spot.trodden, way_down * spot.inside);
        const int cell = land_.at(x + 7 * rag, y + 7 * rag);
        spot.skins = cell >= 0 && land_.ground[static_cast<size_t>(cell)] == Ground::kSkins ? spot.inside : 0;
        spot.shade = spot.inside * smooth(5, 16, beside.deep);
        if (const OldWorks::Near stone = works_.near_fallen(x, y); stone.far < 12) {  // The wind has laid earth against one side of it.
            const double heap = smooth(8.5, 1.5, stone.far + 5 * rag) * stone.windy;
            spot.sand = std::max(spot.sand, 0.85 * heap), spot.skins *= 1 - heap, spot.moss *= 1 - heap, heaped = 0.6 * heap;
        }
    }
    // Sand lies against its windy edge and has run over it here and there, and on the other side the turf has. At the foot of the far wall lies what has come down.
    if (beside.out() < 24 && (beside.along < works_.bridge_begins() - 12 || beside.along > works_.bridge_ends() + 14)) {
        const double broad = noise(beside.along / 27, beside.across < 0 ? 7.0 : 2.0, 647) + 0.22 * fine, over = smooth(0.42, 0.58, broad), fallen = smooth(0.40, 0.62, noise(beside.along / 15, 9.0, 648) + 0.3 * rag);
        const double on_edge = smooth(-9, 1, beside.out()) * smooth(24, 7, beside.out()) * (1 - spot.trodden), at_foot = beside.across < 0 ? smooth(-11, -3, beside.out()) * smooth(6, -1, beside.out()) * fallen * smooth(5, 14, beside.deep) : 0;
        spot.drift = std::max(over * on_edge, at_foot);
        if (beside.across > 0) spot.sand = std::max(spot.sand, spot.drift), spot.moss *= 1 - 0.8 * spot.drift, spot.washed *= 1 - spot.drift;
        else if (beside.out() > -2) spot.carpet = std::max(spot.carpet, smooth(0.35, 0.6, spot.drift)), spot.high = std::max(spot.high, 0.3 * spot.drift), kinds = spot.drift > 0.4 ? 1 : kinds;
    }
    spot.drift = std::max(spot.drift, heaped);
    spot.lichen = spot.moss * smooth(0.50, 0.66, noise(x / 12, y / 9, 609) + 0.22 * fine) * (1 - spot.damp);
    spot.carpet *= 1 - spot.trodden, spot.moss *= 1 - 0.85 * spot.trodden, spot.washed *= 1 - 0.55 * spot.trodden, spot.sand *= 1 - 0.12 * spot.trodden * (1 - spot.inside), spot.lichen *= 1 - spot.trodden;
    spot.washed *= (1 - spot.carpet) * (1 - spot.moss), spot.sand *= 1 - spot.carpet;
    spot.grass = kinds;
    return spot;
}

void Cover::paint(double x, double y, double own, Tone& dry, Tone& awake) const {
    const Spot spot = at(x, y);
    if (spot.there <= 0) return;
    const double broad = noise(x / 60, y / 42, 631), fine = noise(x / 5, y / 4, 632), grit = hash(std::floor(x), std::floor(y), 633);
    // The wind has drawn fine waves over all that is loose. They stand across it, long on its side and steep in the lee.
    const double wave = (x + 0.25 * y + 11 * noise(x / 23, y / 15, 634)) / 6.2, waves = 1.6 * smooth(0, 0.75, wave - std::floor(wave)) - 0.8 - 1.5 * smooth(0.75, 1, wave - std::floor(wave));
    // Rare hard rain has run off over the bare earth and has cut into it.
    const auto rill = [](double at_x, double at_y) { return std::fabs(noise((at_x + 0.7 * at_y) / 44 + 0.5 * noise(at_x / 13, at_y / 13, 636), (at_y - 0.45 * at_x) / 21 + 0.5 * noise(at_x / 12, at_y / 12, 644), 635) - 0.5); };
    const double bare = (1 - spot.carpet) * (1 - spot.moss) * (1 - 0.8 * spot.sand) * (1 - 0.75 * spot.trodden) * (1 - spot.inside);
    const double cut = smooth(0.034, 0.012, rill(x, y)), lit = smooth(0.034, 0.012, rill(x, y - 1.5)) * (1 - cut);

    // Dry
    Tone a = mix(tone(0x8A7454), tone(0x9C8560), smooth(0.25, 0.75, 0.6 * broad + 0.4 * fine));
    a = mix(a, tone(0xA58C64), 0.8 * spot.trodden);
    a = mix(a, mix(tone(0x5F4C38), tone(0x786147), fine), 0.92 * spot.washed);
    a = mix(a, mix(tone(0xD2B682), tone(0xE4CC9A), smooth(0.2, 0.8, broad)), 0.92 * spot.sand);
    a = a * (1 + 0.075 * waves * (0.30 + 0.70 * spot.sand) * (1 - spot.washed) * (1 - spot.moss));
    a = a * (1 + bare * (0.16 * lit - 0.34 * cut)) * (0.965 + 0.07 * grit);
    // Stones that were too heavy for the wind, each with a side in the light and one in the shade
    const double many = 0.05 + 0.62 * spot.washed * (1 - spot.inside) + 0.10 * spot.trodden;
    double stone_light = 0;
    for (int i = 0; i < 9; i++) {
        constexpr double kApart = 4.6;
        const double c = std::floor(x / kApart) + i % 3 - 1, r = std::floor(y / kApart) + i / 3 - 1;
        if (hash(c, r, 637) > many * (1 - spot.carpet) * (1 - spot.sand)) continue;
        const double size = 0.8 + 1.5 * std::pow(hash(c, r, 638), 3), dx = x + 0.5 - (c + 0.2 + 0.6 * hash(c, r, 639)) * kApart, dy = (y + 0.5 - (r + 0.2 + 0.6 * hash(c, r, 640)) * kApart) * 1.2;
        if (length(dx, dy) < size) stone_light = 1 - 0.34 * (dx + dy) / size + 0.2 * (hash(c, r, 642) - 0.5);
        else if (stone_light == 0 && length(dx - 1, dy - 1) < size) stone_light = -1;
    }
    if (stone_light > 0) a = mix(a, tone(0x978872) * stone_light, 0.85);
    else if (stone_light < 0) a = a * 0.70;
    a = mix(a, mix(tone(0x575032), tone(0x6B6140), fine), 0.90 * spot.moss);
    a = mix(a, mix(tone(0x9C9A80), tone(0xB4B196), fine), 0.72 * spot.lichen);
    a = mix(a, mix(tone(0x3E3428), tone(0x54442F), fine), 0.92 * spot.carpet * (1 - spot.grass));
    a = mix(a, mix(tone(0x5E4E2C), tone(0x766236), fine), 0.90 * spot.carpet * spot.grass);

    // Awake: the same places the other way round. What was calm is thick now, and the windy side is still the thinnest.
    Tone b = mix(tone(0x6C7A3E), tone(0x7F8646), smooth(0.25, 0.75, 0.6 * broad + 0.4 * fine));
    b = mix(b, tone(0x86704A), 0.86 * spot.trodden);
    b = mix(b, mix(tone(0x6A5839), tone(0x7D6A44), fine), 0.72 * spot.washed);
    b = mix(b, mix(tone(0x62803A), tone(0x7C9844), fine), 0.80 * spot.sand);
    b = b * (1 + bare * (0.10 * lit - 0.24 * cut)) * (0.97 + 0.06 * grit);
    b = mix(b, mix(tone(0x3E6632), tone(0x55803A), fine), 0.88 * spot.moss);
    b = mix(b, mix(tone(0x2F5630), tone(0x3F6C36), fine), 0.90 * spot.carpet);

    // The carpet throws a shade of its own to where the light does not come from, and frays in it.
    const Spot sunward = at(x - 2.6, y - 2.2);
    const double shade = clamp(sunward.carpet * (0.35 + 0.65 * sunward.high) - 0.8 * spot.carpet, 0, 1);
    a = a * (1 - 0.50 * shade), b = b * (1 - 0.40 * shade);

    // A tail of sand is a low ridge: light where it looks to the sun, and with a sharp dark side.
    const double ridge = (spot.sand - sunward.sand) * (1 - spot.inside) * (1 - spot.carpet);
    a = a * (1 + (ridge > 0 ? 0.16 : 0.34) * ridge);

    if (own >= 0) {  // a slab, and what has come over it
        const Tone stone = mix(tone(0x7A715E), tone(0x968B75), own);
        const double free = 1 - clamp(std::max({0.94 * spot.sand, 0.9 * spot.moss, 0.95 * spot.carpet}), 0, 1);
        a = mix(a, stone, free * (0.80 + 0.2 * fine)), b = mix(b, mix(stone, tone(0x66745A), 0.5), free * (0.75 + 0.2 * fine));
    }
    if (spot.skins > 0) {  // plates of dry mud with their edges curled up, and dark cracks between them
        constexpr double kPlate = 6.5;
        double near = 9, next = 9, tilt = 0, which = 0;
        for (int i = 0; i < 9; i++) {
            const double c = std::floor(x / kPlate) + i % 3 - 1, r = std::floor(y / kPlate) + i / 3 - 1;
            const double dx = x / kPlate - c - 0.15 - 0.7 * hash(c, r, 681), dy = y / kPlate - r - 0.15 - 0.7 * hash(c, r, 682), far = length(dx, dy);
            if (far < near) next = near, near = far, tilt = -(dx + dy), which = hash(c, r, 683);
            else next = std::min(next, far);
        }
        const double edge = next - near, crack = smooth(0.16, 0.05, edge), curl = smooth(0.42, 0.16, edge);
        const Tone plate = mix(tone(0x9C8E76), tone(0xB9AA8C), which) * (1 + 0.34 * curl * clamp(1.6 * tilt, -1, 1));
        a = mix(a, mix(plate, tone(0x2E261D), crack), 0.94 * spot.skins);
    }
    if (spot.inside > 0) {
        a = mix(a, tone(0x5E5140), 0.30 * spot.inside * (1 - spot.sand)), a = mix(a, tone(0x47532F), 0.85 * spot.damp), a = a * (1 - 0.40 * spot.wall);
        b = mix(b, tone(0x4B5038), 0.6 * spot.inside), b = b * (1 - 0.3 * spot.wall);
        a = mix(a, Tone(a * 0.34), spot.shade), b = mix(b, Tone(b * 0.5), spot.shade);  // The land around it takes most of the sky.
    }
    a = a * (1 - 0.30 * spot.root);
    a = mix(a, mix(tone(0x46372A), tone(0x57452F), fine), 0.88 * spot.foot), b = mix(b, mix(tone(0x263520), tone(0x34472A), fine), 0.85 * spot.foot);
    dry = mix(dry, a, spot.there), awake = mix(awake, b, spot.there);
}

}  // namespace reclaim
