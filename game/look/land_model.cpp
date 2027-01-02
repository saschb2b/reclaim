#include "game/look/land_model.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <utility>

#include "game/look/cover.h"
#include "game/look/her_room.h"
#include "game/rules/fallen.h"
#include "game/look/hearths.h"
#include "game/look/home_things.h"
#include "game/look/mud_plates.h"
#include "game/look/river_mud.h"
#include "game/look/old_works.h"
#include "game/look/tones.h"
#include "game/look/trees.h"
#include "game/look/undergrowth.h"
#include "game/look/ways.h"
#include "view/crests.h"
#include "view/ground_work.h"
#include "view/planter.h"
#include "view/prop_builder.h"
#include "view/relief_builder.h"
#include "view/water.h"
#include "view/wind.h"

namespace reclaim {

using namespace beyond;

namespace {

constexpr double kNever = 1.55;  // where no water and no green comes

// Gravel: how far from the edge of its stone a place is, in pixels, and a number for that stone
struct Gravel {
    double in, own;
};
Gravel gravel_at(double x, double y) {
    constexpr double kWide = 6;
    const double column = std::floor(x / kWide), row = std::floor(y / kWide);
    double first = 1e9, second = 1e9, own = 0;
    for (int i = 0; i < 9; i++) {
        const double c = column + i % 3 - 1, r = row + i / 3 - 1;
        const double far = length((c + 0.1 + 0.8 * hash(c, r, 681)) * kWide - x, ((r + 0.1 + 0.8 * hash(c, r, 682)) * kWide - y) * 1.3);
        if (far < first) second = first, first = far, own = hash(c, r, 683);
        else if (far < second) second = far;
    }
    return {second - first, own};
}

// The corners of a body are given like those of a picture, and the mesh has them around each quad (PropBuilder::keep).
void go_around(Corners& corners) {
    for (size_t at = 0; at + 4 <= corners.size(); at += 4) {
        Corner* const quad = &corners[at];
        if (quad[0].z + quad[3].z > quad[1].z + quad[2].z) std::swap(quad[2], quad[3]);
        else std::swap(quad[0], quad[1]);
    }
}

// How light a picture is around each of its places. The painter of the engine lays broad light and dark patches over a floor, and those of two pieces beside each
// other do not go on.
class Broad {
public:
    Broad(const std::vector<float>& of, int width, int part) : part_(part), columns_(width / part), rows_(static_cast<int>(of.size()) / width / part), light_(static_cast<size_t>(columns_ * rows_), 0) {
        for (int y = 0; y < rows_ * part; y++) {
            for (int x = 0; x < columns_ * part; x++) light_[static_cast<size_t>(y / part * columns_ + x / part)] += static_cast<double>(of[static_cast<size_t>(y * width + x)]) / (part * part);
        }
    }
    double at(int x, int y) const {
        const double across = clamp((x + 0.5) / part_ - 0.5, 0, columns_ - 1), down = clamp((y + 0.5) / part_ - 0.5, 0, rows_ - 1);
        const int column = std::min(static_cast<int>(across), std::max(columns_ - 2, 0)), row = std::min(static_cast<int>(down), std::max(rows_ - 2, 0));
        const auto one = [&](int c, int r) { return light_[static_cast<size_t>(std::min(r, rows_ - 1) * columns_ + std::min(c, columns_ - 1))]; };
        return lerp(lerp(one(column, row), one(column + 1, row), across - column), lerp(one(column, row + 1), one(column + 1, row + 1), across - column), down - row);
    }

private:
    int part_, columns_, rows_;
    std::vector<double> light_;
};

// How light each place of it is beside all others of its kind. One kind of ground is painted lighter than another, but here each gets its own colour.
std::vector<float> light_in(const Pixels& picture, const std::vector<uint8_t>& kinds) {
    std::array<double, 256> sums{}, counts{};
    std::vector<float> light(kinds.size());
    for (size_t i = 0; i < kinds.size(); i++) {
        const uint8_t* const at = &picture.rgba[i * 4];
        const double here = at[0] * 0.3 + at[1] * 0.55 + at[2] * 0.15;
        light[i] = static_cast<float>(here), sums[kinds[i]] += here, counts[kinds[i]]++;
    }
    for (size_t i = 0; i < kinds.size(); i++) light[i] *= static_cast<float>(counts[kinds[i]] / std::max(sums[kinds[i]], 1.0));
    return light;
}

// Which slab of the old works lies at each place: 0 for none, or 1 and more by the own number of it. What the painter shows between two of them is no slab.
std::vector<uint8_t> slabs_in(const GroundPlan& plan) {
    std::vector<uint8_t> slabs(plan.grounds.size(), 0);
    for (const GroundPlan::Stone& stone : plan.stones) {
        const auto [left, right] = std::minmax_element(stone.corner_x, stone.corner_x + stone.corners);
        const auto [top, bottom] = std::minmax_element(stone.corner_y, stone.corner_y + stone.corners);
        const uint8_t own = static_cast<uint8_t>(1 + 254 * hash(static_cast<double>(stone.x) + plan.left, static_cast<double>(stone.y) + plan.top, 641));
        for (int y = std::max(static_cast<int>(*top), 0); y <= std::min(static_cast<int>(*bottom), plan.height() - 1); y++) {
            for (int x = std::max(static_cast<int>(*left), 0); x <= std::min(static_cast<int>(*right), plan.width() - 1); x++) {
                bool is_in = true;
                for (int i = 0; i < stone.corners && is_in; i++) {
                    const int next = (i + 1) % stone.corners;
                    is_in = (stone.corner_x[next] - stone.corner_x[i]) * (static_cast<float>(y) + 0.5f - stone.corner_y[i]) >= (stone.corner_y[next] - stone.corner_y[i]) * (static_cast<float>(x) + 0.5f - stone.corner_x[i]);
                }
                if (is_in) slabs[static_cast<size_t>(y * plan.width() + x)] = own;
            }
        }
    }
    return slabs;
}

bool is_same(const Look& a, const Look& b) {
    return a.awake == b.awake && a.garden == b.garden && a.turned == b.turned && a.lit == b.lit && a.taken == b.taken && a.lee_is_east == b.lee_is_east && a.autumn == b.autumn && a.sleeps == b.sleeps && a.inside == b.inside && a.pane == b.pane && a.is_packed == b.is_packed && a.gate == b.gate && a.tea == b.tea && a.in_bed == b.in_bed;
}

// What gets green in days would have to be made anew in every picture. Nobody sees it grow, so it has a few states in a day, and each thing changes at a moment of its own.
int state_of(const Thing& thing, double wake) {
    constexpr double kStates = 32;
    return static_cast<int>(std::floor(wake * kStates + hash(thing.x, thing.y, 79)));
}
bool is_only_older(const Look& now, const Look& shown) {
    Look other = now;
    other.awake = shown.awake;
    return is_same(other, shown);
}

// What stands there stands on the ground.
Built built_on(const Land& land, const Thing& thing, const Look& look, bool leaves) {
    Built built = build(thing, look, leaves);
    // A ledge that no other one goes on from ends in broken rock.
    for (const int side : {-1, 1}) {
        if (thing.kind != Thing::kLedge || thing.look >= 2 || thing.deep < 9) break;
        const double end_x = thing.x + side * thing.r, end_y = thing.y + side * thing.r * thing.wide;
        const bool goes_on = std::any_of(land.things.begin(), land.things.end(), [&](const Thing& other) {
            return other.kind == Thing::kLedge && std::fabs(other.x - side * other.r - end_x) < 6 && std::fabs(other.y - side * other.r * other.wide - end_y) < 9 && other.deep > 0.5 * thing.deep;
        });
        if (!goes_on) add_ledge_end(thing, side, built.body);
    }
    const float ground = static_cast<float>(foot_of(land, thing));
    for (Corners* const corners : {&built.body, &built.plant}) for (Corner& corner : *corners) corner.z += ground;
    return built;
}

}  // namespace

void LandModel::clear() {
    rooms_.clear();
    for (const Piece& piece : pieces_) {
        for (const int texture : {piece.dry, piece.awake, piece.ash}) if (texture) graphics_.remove_texture(texture);
    }
    pieces_.clear();
    slots_.clear();
    built_ = 0;
    is_joined_ = false;
    wake_ = -1;
}

void LandModel::begin(const Rules& state) {
    clear();
    rooms_.settle(kOwnLand);
    land_ = state.land;
    let_ways_run_out(land_);
    first_ = state;
    works_ = std::make_unique<OldWorks>(land_);
    cover_ = std::make_unique<Cover>(land_, *works_);
    for (int top = 0; top < land_.rows; top += kSide) {
        for (int left = 0; left < land_.columns; left += kSide) {
            Piece piece;
            piece.left = left * kCell, piece.top = top * kCell;
            piece.columns = std::min(kSide, land_.columns - left), piece.rows = std::min(kSide, land_.rows - top);
            pieces_.push_back(std::move(piece));
        }
    }
}

bool LandModel::step() {
    if (built_ < pieces_.size()) return build(built_++), true;
    if (is_joined_) return false;
    join();
    return is_joined_ = true;
}

void LandModel::spread(const Corners& corners, bool are_plants, const Piece* except) {
    for (Piece& piece : pieces_) {
        if (&piece == except || !piece.model) continue;
        const RoomModel& model = *piece.model;
        const float left = static_cast<float>(model.left), top = static_cast<float>(model.top), right = static_cast<float>(model.right), bottom = static_cast<float>(model.bottom);
        Corners here;
        for (size_t at = 0; at + 4 <= corners.size(); at += 4) {
            const Corner* const quad = &corners[at];
            const auto [west, east] = std::minmax({quad[0].x, quad[1].x, quad[2].x, quad[3].x});
            const auto [north, south] = std::minmax({quad[0].y, quad[1].y, quad[2].y, quad[3].y});
            if (east > left && west < right && south > top && north < bottom) here.insert(here.end(), quad, quad + 4);
        }
        if (here.empty()) continue;
        piece.model->heights.upper.add(here.data(), here.size() / 4, are_plants ? HeightMap::kPlants : HeightMap::kBodies, &model.props);
        constexpr uint32_t kSoon = 40;  // pictures, so that others can come along
        if (is_joined_ && !piece.renews) piece.renews = pictures_ + kSoon;
    }
}

void LandModel::join() {
    constexpr double kEverywhere = 1e6;
    for (const Piece& piece : pieces_) {
        const RoomModel& model = *piece.model;
        const float left = static_cast<float>(model.left), top = static_cast<float>(model.top), right = static_cast<float>(model.right), bottom = static_cast<float>(model.bottom);
        for (const Props::Kind kind : {Props::kPlants, Props::kBodies}) {
            const Props::Range range = model.props.between(Props::kOnUpper, -kEverywhere, kEverywhere, kind);
            Corners over;
            for (size_t at = static_cast<size_t>(range.first) * 4; at < static_cast<size_t>(range.first + range.count) * 4; at += 4) {
                const Corner* const quad = &model.props.corners[at];
                if (std::any_of(quad, quad + 4, [&](const Corner& one) { return one.x < left || one.x > right || one.y < top || one.y > bottom; })) over.insert(over.end(), quad, quad + 4);
            }
            spread(over, kind == Props::kPlants, &piece);
        }
    }
    // A fire must not stand in its own light, and neither must its stones or its kettle.
    for (const Thing& thing : land_.things) {
        if (thing.kind == Thing::kFire) for (Piece& piece : pieces_) piece.model->heights.upper.let_through(thing.x, thing.y - 1, 19, 15);
    }
    if (land_.is_home) for (Piece& piece : pieces_) piece.model->heights.upper.let_through(kHearth.x, kHearth.y, 17, 12);
}

void LandModel::grow_shade(Slot& slot) {
    slot.has_shade = true;
    const auto first = pieces_[slot.piece].model->props.corners.begin() + static_cast<std::ptrdiff_t>(slot.plant) * 4;
    spread({first, first + static_cast<std::ptrdiff_t>(slot.plants) * 4}, true, nullptr);
}

double LandModel::at_corner(const std::vector<float>& of, const Piece& piece, double x, double y) const {
    const double across = clamp((x - piece.left) / kCell, 0, piece.columns - 0.001), down = clamp((y - piece.top) / kCell, 0, piece.rows - 0.001);
    const int column = static_cast<int>(across), row = static_cast<int>(down), wide = piece.columns + 1;
    const float* const at = &of[static_cast<size_t>(row * wide + column)];
    const double part = across - column;
    return lerp(lerp(static_cast<double>(at[0]), static_cast<double>(at[1]), part), lerp(static_cast<double>(at[wide]), static_cast<double>(at[wide + 1]), part), down - row);
}

LandCorner LandModel::corner_of(const Piece& piece, size_t at) {
    const size_t wide = static_cast<size_t>(piece.columns + 1);
    return {piece.left + static_cast<double>(at % wide) * kCell, piece.top + static_cast<double>(at / wide) * kCell, static_cast<double>(piece.inside[at]),
            static_cast<double>(piece.when[at]), static_cast<double>(piece.green[at]), static_cast<double>(piece.low[at])};
}

void LandModel::read(Piece& piece) const {
    for (int row = 0; row <= piece.rows; row++) {
        for (int column = 0; column <= piece.columns; column++) {
            const double x = piece.left + column * kCell, y = piece.top + row * kCell;
            Water water = land_.is_home ? Water{-999, 0} : water_at(x, y);
            if (land_.boards.wide > 0) water.inside = bed_at(x, y);
            if (works_->is_there()) water.inside = std::max(water.inside, works_->water_in(x, y));
            piece.bed.push_back(static_cast<float>(water.inside));
            piece.inside.push_back(static_cast<float>(land_.shores_lost ? std::min(water.inside, inside_now(x, y, land_.shores_lost)) : water.inside));
            const Coming coming = land_.comes_slowly ? coming_at(x, y) : Coming{std::min(water.when, kNever), std::min(water.when, kNever)};
            piece.when.push_back(static_cast<float>(coming.water)), piece.green.push_back(static_cast<float>(coming.green));
            if (land_.comes_slowly) piece.low.push_back(static_cast<float>(low_at(x, y, water.inside)));
            if (land_.comes_slowly) piece.greens.push_back(green_time(corner_of(piece, piece.inside.size() - 1)));
            double shade = 0;
            for (const Thing& thing : land_.things) {
                if (thing.kind == Thing::kTree && std::fabs(thing.x - x) < 60 && std::fabs(thing.y - y) < 60 && !stays_dead(land_, thing)) shade = std::max(shade, thing.r * (1 - smooth(14, 46, length(x - thing.x, (y - thing.y) * 1.25))));
            }
            piece.shade.push_back(static_cast<float>(shade));
            piece.edge.push_back(static_cast<float>(edge_at(x, y)));
            if (!land_.is_home) continue;
            double litter = 0;
            for (const Thing& thing : land_.things) if (thing.kind == Thing::kTree) litter = std::max(litter, litter_at(thing, x, y));
            piece.litter.push_back(static_cast<float>(litter));
        }
    }
}

// Below an edge the sky is half hidden, so it is dark there at every hour. That says at noon, too, which side is the higher one. Above 0 a place lies in this
// shade, and below 0 on top, where wind and sun have bleached the earth.
double LandModel::edge_at(double x, double y) const {
    double least = 40, side = 0;
    for (const Thing& thing : land_.things) {
        if (thing.kind == Thing::kBank) {
            if (std::fabs(thing.x - x) > 40 || std::fabs(thing.y - y) > 40) continue;
            const double turn = (thing.look - 0.5) * kTau, dx = x - thing.x - thing.r / 2, dy = y - thing.y - thing.wide / 2, far = length(dx, dy);
            if (far < least) least = far, side = (dx * std::cos(turn) + dy * std::sin(turn) > 0 ? 1 : -1) * smooth(3, 14, thing.deep);
        } else if (thing.kind == Thing::kLedge) {
            const double across = clamp(x - thing.x, -thing.r, thing.r), down = y - thing.y - thing.wide * across, far = length(x - thing.x - across, down);
            if (far < least) least = far, side = (down > 0 ? 1 : -1) * smooth(3, 14, thing.deep);
        }
    }
    return side > 0 ? side * (1 - smooth(8, 34, least)) : side * (1 - smooth(2, 26, least));
}

// --- The ground ------------------------------------------------------------------------------------------------------

constexpr double kNearWater = -12;

// Seen over some cells around each corner. Where that is neither all nor nothing, a way runs out into the grass.
void LandModel::wear(Piece& piece) const {
    constexpr int kFar = 3;
    const int left = static_cast<int>(piece.left) / kCell, top = static_cast<int>(piece.top) / kCell;
    for (int row = top; row <= top + piece.rows; row++) {
        for (int column = left; column <= left + piece.columns; column++) {
            double all = 0, worn = 0, paths = 0;
            for (int r = std::max(row - kFar, 0); r < std::min(row + kFar, land_.rows); r++) {
                for (int c = std::max(column - kFar, 0); c < std::min(column + kFar, land_.columns); c++) {
                    const double much = std::max(1 - length(c + 0.5 - column, r + 0.5 - row) / 3.2, 0.0);
                    const Ground ground = land_.ground[static_cast<size_t>(r * land_.columns + c)];
                    all += much;
                    if (ground == Ground::kPath || ground == Ground::kBare) worn += much;
                    if (ground == Ground::kPath) paths += much;
                }
            }
            piece.worn.push_back(static_cast<float>(worn / std::max(all, 1e-6))), piece.paths.push_back(static_cast<float>(worn > 0 ? paths / worn : 0));
        }
    }
}

LandModel::Share LandModel::share_at(const Piece& piece, double x, double y, double inside) const {
    // It is read a little beside the place, now here, now there, so that no border runs along the cells.
    // Gravel and grass beside a dry river run into each other much further.
    const double far = land_.mud.empty() ? 7 : 24, close = land_.mud.empty() ? 0 : 9;
    const auto aside = [&](int seed) { return far * (noise(x / 11, y / 11, seed) - 0.5) + (close > 0 ? close * (noise(x / 3.5, y / 3.5, seed + 650) - 0.5) : 0); };
    const double across = (x + aside(37)) / kCell - 0.5, down = (y + aside(38)) / kCell - 0.5;
    const int column = static_cast<int>(std::floor(across)), row = static_cast<int>(std::floor(down));
    Share share{0, 0, 0, 0, 0, (noise(x / 7, y / 7, 33) - 0.5) * 0.55};
    for (int i = 0; i < 4; i++) {
        const double much = (i % 2 ? across - column : 1 - across + column) * (i / 2 ? down - row : 1 - down + row);
        switch (land_.ground[static_cast<size_t>(std::clamp(row + i / 2, 0, land_.rows - 1) * land_.columns + std::clamp(column + i % 2, 0, land_.columns - 1))]) {
            case Ground::kPath: share.path += much; break;
            case Ground::kBare: share.bare += much; break;
            case Ground::kRock: share.rock += much; break;
            case Ground::kSand: share.sand += much; break;
            case Ground::kBed: share.bed += much; break;
            default: break;
        }
    }
    // Where water has a border, that is the one of its bed. The ground beside it goes on up to there.
    if (inside > kNearWater && share.bed > 0) {
        if (share.bed < 1) for (double* const one : {&share.path, &share.bare, &share.rock, &share.sand}) *one /= 1 - share.bed;
        share.bed = 0;
    }
    // No line runs where a way ends. Feet have left thin spots in the grass beside it, as wide as a hand, with crumbs of earth around them, and tufts stand in its rim.
    if (const double worn = at_corner(piece.worn, piece, x, y); worn > 0.01 && worn < 0.99 && share.rock + share.sand + share.bed <= 0) {
        const double spots = noise(x / 6.5, y / 5, 690) - 0.5, crumbs = noise(x / 1.9, y / 1.7, 691) - 0.5, broad = noise(x / 19, y / 19, 692) - 0.5;
        const double open = clamp(0.5 + 0.54 * (worn - 0.5 + 0.75 * spots + 0.50 * crumbs + 0.35 * broad), 0, 1), paths = at_corner(piece.paths, piece, x, y);
        share.path = open * paths, share.bare = open * (1 - paths), share.rag = -0.01;
    }
    return share;
}

double LandModel::mud_at(double x, double y) const {
    if (land_.mud.empty()) return 0;
    const double across = clamp(x / kCell - 0.5, 0, land_.columns - 1.001), down = clamp(y / kCell - 0.5, 0, land_.rows - 1.001);
    const size_t column = static_cast<size_t>(across), row = static_cast<size_t>(down), wide = static_cast<size_t>(land_.columns);
    const float* const at = &land_.mud[row * wide + column];
    const double part = across - static_cast<double>(column);
    return lerp(lerp(static_cast<double>(at[0]), static_cast<double>(at[1]), part), lerp(static_cast<double>(at[wide]), static_cast<double>(at[wide + 1]), part), down - static_cast<double>(row));
}

double LandModel::shore_at(const Piece& piece, double x, double y) const { return at_corner(piece.bed, piece, x + 0.5, y + 0.5) + (noise(x / 5, y / 5, 34) - 0.5) * 3; }

// The painter of the engine has made soil and sand of it, with all their small heights. Here they get the colours of this land, dry and awake.
void LandModel::paint(Piece& piece, const Pixels& base, const GroundPlan& plan, const std::vector<Share>& shares) {
    const int wide = piece.columns * kCell, high = piece.rows * kCell;
    Pixels dry{wide, high, std::vector<uint8_t>(static_cast<size_t>(wide * high * 4))}, awake = dry;
    // The painter begins each piece with other numbers. What is broad in its light would end at the border, so close to that only the grain is left of it.
    const std::vector<uint8_t> slabs = slabs_in(plan);
    std::vector<uint8_t> kinds = plan.grounds;
    for (size_t i = 0; i < slabs.size(); i++) if (slabs[i]) kinds[i] = GroundStyle::kSunken;
    const std::vector<float> light_in_it = light_in(base, kinds);
    const Broad light_there(light_in_it, wide, 16), light_near(light_in_it, wide, 4);
    size_t to = 0;
    for (int py = 0; py < high; py++) {
        for (int px = 0; px < wide; px++, to += 4) {
            const double x = piece.left + px, y = piece.top + py;
            const double at_border = 1 - smooth(1, 26, std::min({px, py, wide - 1 - px, high - 1 - py})), light_here = at_border > 0 ? lerp(light_there.at(px, py), light_near.at(px, py), at_border) : light_there.at(px, py);
            const double own = clamp(static_cast<double>(light_in_it[to / 4]) / std::max(light_here, 0.01), 0.55, 1.5), grain = lerp(1, own, 0.85);
            const double broad = noise(x / 85, y / 85, 31), fine = noise(x / 17, y / 17, 32), inside = shore_at(piece, x, y);
            const Share& share = shares[to / 4];
            const double shade = std::min(at_corner(piece.shade, piece, x + 0.5, y + 0.5), 1.0), litter = shade * smooth(0.44, 0.62, noise(x / 6, y / 5, 39) + 0.25 * (shade - 0.6));
            const double edge = at_corner(piece.edge, piece, x + 0.5, y + 0.5) * (0.75 + 0.5 * fine);

            // Where two of them meet, neither has the larger part. They fade into each other there, and no line of grass runs between them. Each lies over those before it.
            const double open = smooth(0.36, 0.62, share.open() + share.rag) / std::max(share.bed * share.bed + share.path * share.path + share.bare * share.bare + share.sand * share.sand + share.rock * share.rock, 1e-6);
            const double rock = open * share.rock * share.rock, sands = open * share.sand * share.sand, bares = open * share.bare * share.bare, paths = open * share.path * share.path;
            const auto over = [](double much, double later) { return clamp(much / std::max(1 - later, 1e-6), 0, 1); };
            const double sand = over(sands, rock), bare = over(bares, rock + sands), path = over(paths, rock + sands + bares), bed_there = over(open * share.bed * share.bed, rock + sands + bares + paths);

            // Dry: old gold over grey peat, with the violet of heather in broad patches
            Tone a = mix(tone(0x8A7448), tone(0xA99058), smooth(0.25, 0.75, broad * 0.6 + fine * 0.4));
            a = mix(a, tone(0x7C6058), 0.75 * smooth(0.54, 0.70, noise(x / 110, y / 110, 35) + (fine - 0.5) * 0.24));
            a = mix(a, tone(0x6C5A42), 0.62 * litter);  // what is left of old leaves
            // A bed in which nothing runs: gravel, here coarse and there nearly sand, and dark between the pieces of its mud (mud_plates.h)
            if (bed_there > 0) {
                const Gravel gravel = gravel_at(x, y);
                const Tone sandy = mix(tone(0xA3957B), tone(0x8C8170), smooth(0.35, 0.70, broad * 0.6 + fine * 0.4));
                const Tone stones = mix(mix(tone(0x837A70), tone(0xB3A592), gravel.own), tone(0x5A5146), 0.35 * (1 - smooth(0.2, 1.8, gravel.in)));
                const double coarse = smooth(0.30, 0.55, noise(x / 27, y / 21, 684) + 0.3 * (fine - 0.5));
                const double silt = mud_at(x, y);
                const Tone fines = mix(mix(sandy, stones, 0.15 + 0.40 * coarse), tone(0x81776A), 0.85 * smooth(0.02, 0.40, silt + 0.35 * (fine - 0.5)));  // what the last water has left between the stones
                a = mix(a, mix(fines, tone(0x574E43), 0.80 * smooth(0.45, 0.85, silt)), bed_there);
            }
            a = mix(a, tone(0xAC9163), path);
            a = mix(a, tone(0x9D845C), bare);
            if (sand > 0) a = mix(a, mix(tone(0xAE8A54), tone(0xD0B076), clamp(0.10 + 0.13 * dune_at(x, y) + 0.7 * (broad - 0.4) + 0.3 * (fine - 0.5), 0, 1)), sand);
            a = mix(a, tone(0x7E725F), rock);
            // Awake: deep greens, lighter where it is high
            Tone b = mix(tone(0x3F6A34), tone(0x6C963F), smooth(0.25, 0.8, broad * 0.55 + fine * 0.45));
            b = mix(b, tone(0x2F5A34), 0.6 * smooth(0.5, 0.72, noise(x / 110, y / 110, 35)));
            b = mix(b, tone(0x3A5430), 0.70 * shade);  // moss below the trees, and wet leaves on it
            b = mix(b, tone(0x5E4A30), 0.70 * litter);
            const Tone earth = mix(tone(0x6E5637), tone(0x8A7046), smooth(0.3, 0.75, broad * 0.4 + fine * 0.6));  // no dust any more
            if (bed_there > 0) b = mix(b, mix(tone(0x6E6448), tone(0x565238), fine), 0.9 * bed_there);
            b = mix(b, earth, path * 0.94);
            b = mix(b, mix(earth, tone(0x54663A), 0.45), bare * (0.88 - 0.30 * fine));
            if (sand > 0) b = mix(b, mix(tone(0x9A8650), tone(0xBEA468), fine), sand * (0.22 + 0.68 * bald_at(x, y)));
            b = mix(b, tone(0x6F7355), rock);
            double light = 1;
            if (inside > -9) {
                const double bed = smooth(-3, 2.5, inside);
                Tone mud = mix(tone(0xA8946F), tone(0x7E6A4E), smooth(0, 26, inside));
                mud = mix(mud, tone(0xBFB496), 0.55 * smooth(0.62, 0.80, noise(x / 46, y / 46, 36)));  // salt
                // Between its pieces one sees down to what has not dried. Here and there the wind has filled that with dust.
                const double dust = smooth(0.50, 0.66, noise(x / 23, y / 16, 678) + 0.25 * (fine - 0.5));
                mud = mix(mud, mix(tone(0x4A3A2B), tone(0xA08C6A), 0.85 * dust), smooth(0.5, 4, inside));
                a = mix(a, mud, bed);
                b = mix(b, tone(0x4B4A2E), 0.75 * smooth(-9, -2, inside));  // wet soil at the shore
                b = mix(b, mix(tone(0xA8935F), tone(0x5E5A3E), smooth(2, 20, inside)), bed);
            }
            if (land_.is_home) {  // Its other picture is that of the autumn: the violet has faded, and below the trees lies what they have lost.
                const double litter_here = at_corner(piece.litter, piece, x + 0.5, y + 0.5);
                const double lies = smooth(0.42, 0.78, 0.62 * litter_here + 0.50 * noise(x / 13, y / 10, 62) + 0.14 * (noise(x / 4, y / 3, 63) - 0.5)) * smooth(0, 0.3, litter_here);
                b = mix(mix(tone(0x7A6A44), tone(0x958152), smooth(0.25, 0.75, broad * 0.6 + fine * 0.4)), tone(0x6E6040), 0.5 * smooth(0.54, 0.70, noise(x / 110, y / 110, 35)));
                b = mix(b, tone(0x927B54), std::max(path, bare));
                b = mix(b, tone(0xC6CED2), 0.42 * smooth(0.40, 0.72, 0.7 * broad + 0.3 * fine) * (1 - litter_here));  // the first frost
                b = mix(b, mix(tone(0x7E4E28), tone(0xB07A34), noise(x / 5, y / 4, 64)), 0.80 * lies);
            }
            if (land_.is_home) a = worn_yard(x, y, a), b = worn_yard(x, y, b);
            cover_->paint(x, y, slabs[to / 4] ? slabs[to / 4] / 255.0 : -1, a, b);
            if (const double water = !land_.shores_lost ? inside : inside - at_corner(piece.bed, piece, x + 0.5, y + 0.5) + at_corner(piece.inside, piece, x + 0.5, y + 0.5); inside > -3 && water < inside - 1) {
                // What the lake has left: pale mud at its old shore, broken into pieces (mud_plates.h), a thin green skin on it here and there, and black mud only beside the water. Each time
                // that stood still for a while it has cut a small step, so one sees that it has gone down slowly.
                const double down = way_down(x, y, inside, water), skin = smooth(0.10, 0.25, down) * (1 - smooth(0.45, 0.70, down));
                const double way = (inside + 5 * (noise(x / 40, y / 32, 67) - 0.5) + 1.6 * (noise(x / 7, y / 6, 69) - 0.5)) / 4.2, part = way - std::floor(way), stood = 0.35 + 0.65 * hash(std::floor(way), 3, 70);
                Tone left = mix(tone(0xB6A27E), tone(0x7C6247), smooth(0.40, 0.76, down));
                left = mix(left, tone(0x6B7438), 0.40 * skin * smooth(0.46, 0.66, noise(x / 9, y / 7, 66)));
                left = mix(left, tone(0x54412E), 0.62 * stood * smooth(0.55, 0.86, part) * (1 - smooth(0.95, 1, part)) * smooth(0.10, 0.30, down));
                left = mix(left, tone(0xCDBB95), 0.35 * stood * (1 - smooth(0.05, 0.22, part)) * smooth(0.10, 0.30, down));
                left = mix(left, tone(0x4A3A2B), 0.85 * smooth(0.5, 4, inside) * (1 - smooth(0.42, 0.74, down)));  // between its pieces (mud_plates.h)
                left = mix(left, tone(0x36291E), 0.9 * smooth(0.84, 0.97, down));
                b = mix(b, left, smooth(-2, 2.5, inside) * (1 - smooth(-1.5, 2.5, water)));
            }
            if (edge < 0) a = mix(a, tone(0xC0A46E), -0.45 * edge * (1 - rock)), b = mix(b, tone(0x93A04E), -0.30 * edge * (1 - rock));
            if (edge > 0) a = mix(a, tone(0x4E3B2B), 0.52 * edge), b = mix(b, tone(0x24381F), 0.50 * edge);
            if (land_.is_home && Floor::has(x, y)) {
                const Floor::Tone boards = Floor::at(x + 0.5, y + 0.5);
                a = b = {boards.red, boards.green, boards.blue}, light = 1;
            }
            const Tone tones[2] = {a, b};
            uint8_t* const pictures[2] = {&dry.rgba[to], &awake.rgba[to]};
            for (int i = 0; i < 2; i++) {
                const double much = grain * (i ? 1 : light);
                pictures[i][0] = as_byte(tones[i].red * much), pictures[i][1] = as_byte(tones[i].green * much), pictures[i][2] = as_byte(tones[i].blue * much), pictures[i][3] = 255;
            }
        }
    }

    piece.dry = graphics_.add_texture(dry);
    piece.awake = graphics_.add_texture(awake);
    prepare_burnt(piece);
}

// The light of the sun ends at the roof, but that of the fire and of the window has to find a room below it, with its walls and what stands there.
void LandModel::let_light_in(HeightMap& heights, const RoomModel& model) const {
    if (model.left > kHouse.x || model.right < kHouse.x || model.top > kHouse.y || model.bottom < kHouse.y) return;
    for (int row = 0; row < heights.height; row++) {
        for (int column = 0; column < heights.width; column++) {
            const size_t i = static_cast<size_t>(row * heights.width + column);
            if (!Floor::has(static_cast<double>(heights.x) + column, static_cast<double>(heights.y) + row)) continue;
            for (std::vector<int16_t>* const all : {&heights.rises, &heights.through, &heights.panes}) if (!all->empty()) (*all)[i] = 0;
            if (!heights.under.empty()) heights.under[i] = HeightMap::kOpen;
        }
    }
    Look look;
    look.inside = 1;
    for (const Thing& thing : land_.things) {
        if (thing.kind != Thing::kInside || thing.look == Indoors::kDoorFront) continue;
        Built built = built_on(land_, thing, look, false);
        go_around(built.body);
        heights.add(built.body.data(), built.body.size() / 4, HeightMap::kBodies, &model.props);
    }
}

// --- A piece ---------------------------------------------------------------------------------------------------------

void LandModel::build(size_t number) {
    Piece& piece = pieces_[number];
    read(piece);
    auto model = std::make_unique<RoomModel>();
    const int columns = piece.columns, rows = piece.rows, left = static_cast<int>(piece.left) / kCell, top = static_cast<int>(piece.top) / kCell;
    model->index = static_cast<int>(number);
    model->floor = kOwnLand;
    model->place = {piece.left, piece.top, 0, 0, columns, rows, true, false};
    model->left = piece.left, model->top = piece.top, model->right = piece.left + columns * kTile, model->bottom = piece.top + rows * kTile;
    CellGrid& grid = model->grid;
    grid.width = columns + 2 * kRim, grid.height = rows + 2 * kRim;
    grid.x = piece.left - kRim * kTile, grid.y = piece.top - kRim * kTile;
    // Around it there is nothing of it: another piece begins there, or the land ends.
    grid.cells.assign(static_cast<size_t>(grid.width * grid.height), 0);
    for (int row = 0; row < rows; row++) for (int column = 0; column < columns; column++) grid.cells[static_cast<size_t>((row + kRim) * grid.width + column + kRim)] = kCellCover | kCellInner;
    grid.matters.assign(grid.cells.size() * CellGrid::kStoreys, Matter::kEarth);

    GroundPlan plan;
    plan.columns = columns, plan.rows = rows, plan.number = 1;
    plan.left = static_cast<int>(piece.left), plan.top = static_cast<int>(piece.top), plan.goes_on = plan.is_outdoors = true;
    plan.drawn.assign(static_cast<size_t>(plan.width() * plan.height()), 0xff5a7a9a);
    plan.grounds.resize(plan.drawn.size());
    wear(piece);
    std::vector<Share> shares;  // paint() wants them once more.
    shares.reserve(plan.drawn.size());
    for (int py = 0; py < plan.height(); py++) {
        for (int px = 0; px < plan.width(); px++) {
            const double x = piece.left + px, y = piece.top + py;
            const double inside = shore_at(piece, x, y);
            const Share share = share_at(piece, x, y, inside);
            shares.push_back(share);
            constexpr double kIsIt = 0.49, kIsBed = -0.25;
            const double most = std::max({share.path, share.bare, share.sand, share.rock, share.bed});
            const uint8_t kind = inside > kIsBed ? GroundStyle::kMud : share.open() + share.rag <= kIsIt ? GroundStyle::kPeat :
                share.path == most ? GroundStyle::kDust : share.sand == most ? GroundStyle::kDunes : share.bed == most ? GroundStyle::kMud : GroundStyle::kGround;
            plan.grounds[static_cast<size_t>(py * plan.width() + px)] = land_.is_home && Floor::has(x, y) ? static_cast<uint8_t>(GroundStyle::kDust) : kind;
            GroundPlan::Kind& what = plan.kinds[kind];
            what.is_there = true, what.darkest = 1000, what.brightest = 1500;
        }
    }
    // What a drop of rain or a foot meets there (view/cover.h): what is no grass turns to mud, with puddles in it.
    for (int row = 0; row < rows; row++) {
        for (int column = 0; column < columns; column++) {
            const Ground ground = land_.ground[static_cast<size_t>((top + row) * land_.columns + left + column)];
            grid.matters[grid.cells.size() * CellGrid::kUpper + static_cast<size_t>((row + kRim) * grid.width + column + kRim)] = ground == Ground::kGrass ? Matter::kGrass : ground == Ground::kSand ? Matter::kSand : Matter::kEarth;
        }
    }
    plan.bare.assign(static_cast<size_t>(columns * rows), 1);
    plan.most = plan.bare;
    plan.walls.assign(static_cast<size_t>((columns + 2) * (rows + 2)), 0);
    plan.ways = plan.walls;

    GroundModel& ground = model->ground[1];
    ground.is_whole = plan.bare, ground.is_mostly = plan.most;
    ground.keeps = 0.9f;  // of the softest of it, for the prints of feet
    const bool leaves = rooms_.has_leaves();
    if (works_->is_there()) works_->pave(plan, [&](double x, double y) { return cover_->at(x, y).carpet; });
    model->work = std::make_unique<GroundWork>(graphics_, rooms_.grit(), leaves);
    model->work->add(true, plan);
    while (model->work->find_form(true, ground)) {}
    // The bed of the lake lies lower, and the heath goes up and down a little.
    constexpr int kAround = 2;  // so that the light on both sides of its edge is the same
    ground.form.columns = columns, ground.form.rows = rows, ground.form.around = kAround;
    ground.form.heights.clear();  // Where there is sand the painter has made waves of its own.
    for (int row = -kAround; row <= rows + kAround; row++) {
        for (int column = -kAround; column <= columns + kAround; column++) {
            const double x = piece.left + column * kCell, y = piece.top + row * kCell, inside = land_.is_home ? -999 : water_at(x, y).inside;
            const double dune = land_.is_home ? 0 : dune_at(x, y);
            ground.form.heights.push_back(land_.is_home && Floor::has(x, y) ? 0.6f : static_cast<float>(1.5 * noise(x / 46, y / 46, 51) * (1 - smooth(-20, 0, inside)) - 3.2 * smooth(-3, 22, inside) + dune + cover_->raises(cover_->at(x, y)) + land_.ground_at(x, y)));
        }
    }
    ReliefBuilder relief(grid, {}, true);
    relief.set_ground(true, ground.is_mostly, ground.form, leaves);
    while (relief.step()) {}
    model->relief = relief.take();
    // It has no walls, and where it ends another piece goes on.
    std::vector<Relief::Part>& parts = model->relief.parts;
    parts.erase(std::remove_if(parts.begin(), parts.end(), [](const Relief::Part& part) { return part.pass != Relief::kUpper; }), parts.end());
    // It reaches a little over that end, or one would look through a crack between the two.
    for (Corner& corner : model->relief.corners) {
        constexpr float kOver = 0.8f, kAt = 0.01f;
        const float west = static_cast<float>(piece.left), north = static_cast<float>(piece.top), east = west + static_cast<float>(columns * kTile), south = north + static_cast<float>(rows * kTile);
        const float was_x = corner.x, was_y = corner.y;
        if (corner.x < west + kAt) corner.x = west - kOver;
        else if (corner.x > east - kAt) corner.x = east + kOver;
        if (corner.y < north + kAt) corner.y = north - kOver;
        else if (corner.y > south - kAt) corner.y = south + kOver;
        // Both pieces read the same place in the flat picture where they overlap.
        corner.u += corner.x - was_x;
        corner.v += corner.y - was_y;
    }

    Props& props = model->props;
    props.width = columns, props.height = rows, props.x = piece.left, props.y = piece.top;
    props.cells.resize(static_cast<size_t>(Props::kPlanes * columns * rows));
    PropBuilder builder(props, leaves);
    while (builder.step()) {}
    const size_t first_slot = slots_.size();
    for (const Thing& thing : land_.things) {
        if (thing.x < model->left || thing.x >= model->right || thing.y < model->top - (number < 4 ? 40 : 0) || thing.y >= model->bottom) continue;
        const Growth growth = growth_of(thing, land_);
        const Look look = look_of(thing, growth, first_);
        Built built = built_on(land_, thing, look, leaves);
        PropBuilder::Order order;
        // A tree is where the middle of its trunk is. Turf stands on a ledge up to its back edge, and on a bank all along it, and would be hidden by them. Whoever steps on boards comes after them.
        const double foot = thing.y + (thing.kind == Thing::kTree ? 6 : thing.kind == Thing::kLedge ? -11 - std::fabs(thing.wide) * thing.r : thing.kind == Thing::kBank ? std::min(0.0, thing.wide) - 1 : thing.kind == Thing::kBoards ? -thing.deep / 2 - 6 : 0);
        order.group = Props::kOnUpper, order.row = builder.row_of(foot), order.y = foot, order.x = thing.x;
        if (built.wide > 0) {
            const double turn = (thing.look - 0.5) * kTau, out = thing.kind == Thing::kBank ? 14 : 0, x = thing.x + std::cos(turn) * out, y = thing.y + std::sin(turn) * out;  // Below a bank it lies at the foot.
            builder.add_foot(order.row, x, y - built.deep * 0.4, land_.height_at(x, y), built.wide, built.deep, 110, true);
        }
        if (!changes(thing.kind)) {
            builder.add_body(order, built.body);
            builder.add_plant(order, built.plant);
            continue;
        }
        // As much room in the mesh as it ever needs. All of that lies at one place, by which it is found again.
        Slot slot;
        slot.thing = thing, slot.piece = number, slot.growth = growth;
        size_t most[2] = {built.body.size(), built.plant.size()};  // A tree has always as much.
        for (int i = 0; i < 12 && thing.kind != Thing::kTree; i++) {
            Look other;
            other.awake = i % 2, other.garden = i / 2 % 4, other.lit = i % 3 == 0, other.autumn = i % 5 == 0, other.taken = i > 7, other.lee_is_east = i % 4 < 2, other.inside = thing.kind == Thing::kInside ? 1 : 0.5 * (i / 4 % 3);
            const Built that = built_on(land_, thing, other, leaves);
            most[0] = std::max(most[0], that.body.size()), most[1] = std::max(most[1], that.plant.size());
        }
        const float mark = static_cast<float>(-5000.0 - static_cast<double>(slots_.size()));
        const Corner nowhere{mark, static_cast<float>(thing.y), 0, 0, 0, 0};
        slot.bodies = static_cast<uint32_t>(most[0] / 4), slot.plants = static_cast<uint32_t>(most[1] / 4);
        builder.add_body(order, Corners(most[0], nowhere));
        builder.add_plant(order, Corners(most[1], nowhere));
        slots_.push_back(slot);
    }
    if (works_->is_there()) works_->build(builder, {static_cast<float>(model->left), static_cast<float>(model->top), static_cast<float>(model->right), static_cast<float>(model->bottom)}, leaves);
    for (const Cover::Loose& one : cover_->loose()) {
        if (one.x < model->left || one.x >= model->right || one.y < model->top || one.y >= model->bottom) continue;
        PropBuilder::Order order;
        order.group = Props::kOnUpper, order.row = builder.row_of(one.y), order.y = one.y, order.x = one.x;
        Corners corners;
        add_loose(one.x, one.y, land_.height_at(one.x, one.y), one.r, one.own, corners);
        builder.add_body(order, corners);
    }
    for (const Land::Cobble& one : land_.cobbles) {
        if (one.x < model->left || one.x >= model->right || one.y < model->top || one.y >= model->bottom) continue;
        PropBuilder::Order order;
        order.group = Props::kOnUpper, order.row = builder.row_of(one.y), order.y = one.y, order.x = one.x;
        Corners corners;
        add_loose(one.x, one.y, land_.height_at(one.x, one.y), one.r, one.own, corners);
        builder.add_body(order, corners);
    }
    for (const MudPlate& plate : river_mud(model->left, model->top, model->right, model->bottom, [&](double x, double y) { return mud_at(x, y); })) {
        const double north = plate.y + plate.size * *std::min_element(plate.out_y.begin(), plate.out_y.end());  // Whoever stands on it comes after it.
        PropBuilder::Order order;
        order.group = Props::kOnUpper, order.row = builder.row_of(north) - 1, order.y = north, order.x = plate.x;
        Corners corners;
        add_mud_plate(plate, land_.height_at(plate.x, plate.y), corners);
        builder.add_body(order, corners);
    }
    // Its mud has dried in pieces (mud_plates.h). Where there is water when somebody comes, there are none.
    const auto dry_at = [&](double x, double y) {
        const double bed = water_at(x, y).inside;
        if (land_.is_home || bed < 0.5 || land_.boards.lift(x, y) > 0) return 0.0;
        if (!land_.shores_lost) return first_.awake && come(first_) >= coming_at(x, y).water ? 0.0 : smooth(0, 5, bed);
        const double now = inside_now(x, y, land_.shores_lost);
        return now > -1 || now > bed - 1 ? 0.0 : smooth(0, 5, bed) * (1 - smooth(0.34, 0.80, way_down(x, y, bed, now)));
    };
    constexpr double kAtShore = 0.42, kFarOut = 0.85;  // Where it has been dry for long the pieces are larger.
    constexpr float kMud = 50000;  // Until all of them have their place in the mesh, each has its number there.
    std::vector<Corners> mud;
    for (const MudPlate& plate : mud_plates(model->left, model->top, model->right, model->bottom, land_.shores_lost ? kAtShore : kFarOut, dry_at)) {
        const double across = (plate.x - piece.left) / kCell + kAround, down = (plate.y - piece.top) / kCell + kAround;
        const int column = static_cast<int>(across), row = static_cast<int>(down);
        const float* const at = &ground.form.heights[static_cast<size_t>(row * (columns + 2 * kAround + 1) + column)];
        const float* const below = at + columns + 2 * kAround + 1;
        PropBuilder::Order order;
        const double north = plate.y + plate.size * *std::min_element(plate.out_y.begin(), plate.out_y.end());  // Whoever stands on it comes after it.
        order.group = Props::kOnUpper, order.row = builder.row_of(north) - 1, order.y = north, order.x = plate.x;
        Corners corners;
        add_mud_plate(plate, lerp(lerp(static_cast<double>(at[0]), static_cast<double>(at[1]), across - column), lerp(static_cast<double>(below[0]), static_cast<double>(below[1]), across - column), down - row), corners);
        builder.add_body(order, Corners(corners.size(), Corner{kMud + static_cast<float>(mud.size()), static_cast<float>(plate.y), 0, 0, 0, 0}));
        piece.mud.push_back({land_.shores_lost ? std::numeric_limits<float>::infinity() : static_cast<float>(coming_at(plate.x, plate.y).water), 0, static_cast<uint32_t>(corners.size() / 4)});
        go_around(corners);
        mud.push_back(std::move(corners));
    }
    for (const CampWood& one : camp_wood(land_)) {
        if (one.at.x < model->left || one.at.x >= model->right || one.at.y < model->top || one.at.y >= model->bottom) continue;
        PropBuilder::Order order;
        order.group = Props::kOnUpper, order.row = builder.row_of(one.back), order.y = one.back, order.x = one.at.x;
        builder.add_body(order, one.body);
    }
    plant(piece, *model);
    if (leaves) {
        builder.finish();
    } else {
        // There the meadow lies in the same mesh, in the same order.
        builder.finish(model->meadow);
        for (uint32_t quad = 0; quad < props.corners.size() / 4; quad++) if (props.corners[quad * 4].v < 0) piece.places.push_back(quad);
        model->meadow = {};
        props.plants = kAllPlants;
    }
    for (uint32_t quad = 0; quad < props.corners.size() / 4; quad++) {
        const float x = props.corners[quad * 4].x;
        if (x >= kMud) {
            const size_t which = static_cast<size_t>(std::lround(x - kMud));
            piece.mud[which].first = quad;
            std::copy(mud[which].begin(), mud[which].end(), props.corners.begin() + static_cast<std::ptrdiff_t>(quad) * 4);
            quad += piece.mud[which].quads - 1;
            continue;
        }
        if (x > -5000) continue;
        Slot& slot = slots_[static_cast<size_t>(std::lround(-5000 - x))];
        const bool is_plant = quad < props.starts[static_cast<size_t>(Props::kGroups * props.rows)];
        uint32_t& first = is_plant ? slot.plant : slot.body;
        if (first == 0 || quad < first) first = quad;
    }
    std::sort(piece.mud.begin(), piece.mud.end(), [](const Piece::Mud& a, const Piece::Mud& b) { return a.when < b.when; });
    piece.model = model.get();
    for (size_t i = first_slot; i < slots_.size(); i++) put(slots_[i], look_of(slots_[i].thing, slots_[i].growth, first_)), slots_[i].has_shade = slots_[i].shown.awake > 0.8;

    model->heights.begin(model->relief, model->grid, {static_cast<float>(model->left), static_cast<float>(model->top), static_cast<float>(model->right), static_cast<float>(model->bottom)});
    model->shown = {columns, rows, model->left, model->top};
    model->shown.add(model->relief);
    model->finish_relief();
    // What changes there is sent again, a few of its quads at a time.
    const auto send = [&](const std::vector<Corner>& corners, bool is_loose) {
        model->corners += corners.size();
        return corners.empty() ? 0 : is_loose ? graphics_.add_loose_mesh(corners.data(), corners.size() / 4) : graphics_.add_mesh(corners.data(), corners.size() / 4);
    };
    model->relief_mesh = send(model->relief.corners, false);
    model->heights.add(model->props);
    if (land_.is_home) let_light_in(model->heights.upper, *model);
    model->shown.add(model->props);
    model->scenery.measure_scenery(model->props.corners);
    for (size_t i = first_slot; i < slots_.size(); i++) {
        const Slot& slot = slots_[i];
        if (slot.thing.kind == Thing::kTree) continue;  // Its leaves stay where they are.
        const float x = static_cast<float>(slot.thing.x), y = static_cast<float>(slot.thing.y);
        constexpr float kWide = 70, kFar = 60, kHigh = 95;
        ModelPieces::Box around;
        around.take(x - kWide, y - kFar, 0), around.take(x + kWide, y + kFar / 2, kHigh);
        model->scenery.let_move(slot.body, slot.bodies, around), model->scenery.let_move(slot.plant, slot.plants, around);
    }
    model->props_mesh = send(model->props.corners, true);
    model->meadow_mesh = send(model->meadow.corners, true);
    while (model->work->step(model->ground)) {}
    model->work.reset();
    paint(piece, model->ground[1].picture, plan, shares);
    model->ground[1].shown = 1;

    // Its fine skin is drawn with this (RoomBuilder::lay_tiles).
    std::vector<Vertex> corners;
    for (int row = 0; row < rows; row++) {
        const float x = static_cast<float>(piece.left), y = static_cast<float>(piece.top + row * kTile), wide = static_cast<float>(columns * kTile), from = static_cast<float>(row) / static_cast<float>(rows),
                    to = static_cast<float>(row + 1) / static_cast<float>(rows);
        corners.push_back({x, y, 0xffffffff, 0, from});
        corners.push_back({x + wide, y, 0xffffffff, 1, from});
        corners.push_back({x + wide, y + kTile, 0xffffffff, 1, to});
        corners.push_back({x, y + kTile, 0xffffffff, 0, to});
    }
    model->ground[1].tiles = graphics_.add_block();
    graphics_.fill_block(model->ground[1].tiles, corners.data(), rows);
    model->liquids[1] = land_.is_home ? Liquid::kNone : Liquid::kBlue;
    model->wet.assign(static_cast<size_t>(columns * rows), 0);
    if (!land_.is_home) {
        for (int cell = 0; cell < columns * rows; cell++) {
            const double x = piece.left + (cell % columns + 0.5) * kCell, y = piece.top + (cell / columns + 0.5) * kCell, inside = at_corner(piece.inside, piece, x, y);
            model->floods.push_back(inside > -3);
            if (inside > 0) piece.floods.emplace_back(static_cast<float>(at_corner(piece.when, piece, x, y)), static_cast<uint32_t>(cell));
        }
        std::sort(piece.floods.begin(), piece.floods.end());
        piece.pool = std::make_unique<Pool>(graphics_);
        piece.pool->open(piece.left, piece.top, columns, rows, piece.inside, piece.when, land_.comes_slowly ? 1.6 * kWaterRises : 0.075, land_.comes_slowly);
        model->pools[1] = {piece.pool->texture(), {static_cast<float>(model->left), static_cast<float>(model->top), static_cast<float>(model->right), static_cast<float>(model->bottom)}};
    }
    rooms_.show(std::move(model));
}

// --- What changes ----------------------------------------------------------------------------------------------------

LandModel::Growth LandModel::growth_of(const Thing& thing, const Land& land) {
    Growth growth;
    growth.when = land.is_home ? kNever : land.comes_slowly ? coming_at(thing.x, thing.y).green + 0.5 : std::min(water_at(thing.x, thing.y).when, kNever);
    growth.sleeps = land.comes_slowly && thing.kind == Thing::kTree && !stays_dead(land, thing);
    return growth;
}

Look LandModel::look_of(const Thing& thing, const Growth& growth, const Rules& state) {
    Look look;
    const bool is_slow = state.land.comes_slowly;
    look.awake = state.awake ? smooth(growth.when, growth.when + (is_slow ? 1.05 : 0.22), state.wake) : 0;
    if (state.land.is_home) look.awake = 1, look.autumn = state.autumn;
    if (thing.kind == Thing::kGate) look.gate = state.gate;
    if (thing.kind == Thing::kInside) look.tea = state.tea, look.in_bed = state.in_bed, look.taken = state.hero.jar, look.is_packed = state.knife;
    if (is_slow && thing.kind == Thing::kTree) {
        // It shows buds on the first day, short strands on the second, and many long ones on the third.
        look.sleeps = growth.sleeps, look.awake = state.awake && growth.sleeps ? clamp((state.wake - growth.when + 0.20) / 2.0, 0, 1) : 0;
    }
    if (thing.kind == Thing::kStone) look.awake = state.awake ? smooth(0, 0.02, state.wake) : 0;
    if (thing.kind == Thing::kBush || thing.kind == Thing::kHouse) look.awake = look.awake > 0.3 ? 1 : 0;
    if (thing.kind == Thing::kThorn) look.garden = state.garden;
    if (thing.kind == Thing::kMill) look.turned = state.turns_mill() ? std::fmod(state.time * 1.1, kTau) : 0.3;
    if (thing.kind == Thing::kPod && is_slow) look.awake = state.awake ? smooth(kIsleIsOne - 0.01, kIsleIsOne + 0.02, state.wake) : 0;
    if (thing.kind == Thing::kPod) look.taken = state.have[kRoot];
    look.lit = thing.kind == Thing::kHouse ? state.night() > 0.4 && Hearths::is_lived_in(state) : thing.kind == Thing::kInside ? state.autumn && state.hearth_lit : Hearths::burns(thing, state);
    look.lee_is_east = state.wind.lee_is_east;
    if (state.land.is_home) {
        look.pane = thing.kind == Thing::kInside && state.indoors.much > 0 ? static_cast<int>(std::lround(20 * clamp(state.dark, 0, 1))) : 0;
        look.inside = thing.kind == Thing::kHouse ? smooth(0, 1, state.indoors.much) : thing.kind == Thing::kInside && state.indoors.much > 0 ? 1 : 0;
    }
    return look;
}

void LandModel::put(Slot& slot, const Look& look) {
    Built built = built_on(land_, slot.thing, look, rooms_.has_leaves());
    go_around(built.body);
    slot.shown = look;
    fill(slot, std::move(built));
}

void LandModel::lay_trees(const Rectangle& seen) {
    if (!rooms_.has_leaves()) return;
    constexpr float kFar = 90;  // so far its shadow reaches
    for (Slot& slot : slots_) {
        const float x = static_cast<float>(slot.thing.x), y = static_cast<float>(slot.thing.y);
        if (slot.is_laid || slot.thing.kind != Thing::kTree || x < seen.left - kFar || x > seen.right + kFar || y < seen.top - kFar || y > seen.bottom + kFar) continue;
        Built built;
        Season season;
        if (slot.shown.autumn) season = late_autumn();
        add_tree_from_above(slot.thing, slot.shown.awake, season, built.plant);
        const float ground = static_cast<float>(foot_of(land_, slot.thing));
        for (Corner& corner : built.plant) corner.z += ground;
        // Those further below come first, and nobody misses them.
        if (built.plant.size() > slot.plants * 4) built.plant.erase(built.plant.begin(), built.plant.end() - static_cast<ptrdiff_t>(slot.plants * 4));
        fill(slot, std::move(built));
        slot.is_laid = true;
    }
}

void LandModel::raise_trees() {
    for (Slot& slot : slots_) if (std::exchange(slot.is_laid, false)) put(slot, slot.shown);
}

void LandModel::fill(const Slot& slot, Built built) {
    RoomModel& model = *pieces_[slot.piece].model;
    const Corner nowhere{static_cast<float>(slot.thing.x), static_cast<float>(slot.thing.y), 0, 0, 0, 0};
    built.body.resize(slot.bodies * 4, nowhere);
    built.plant.resize(slot.plants * 4, nowhere);
    const std::pair<const Corners*, uint32_t> parts[] = {{&built.body, slot.body}, {&built.plant, slot.plant}};
    for (const auto& [corners, first] : parts) {
        if (corners->empty()) continue;
        std::copy(corners->begin(), corners->end(), model.props.corners.begin() + static_cast<ptrdiff_t>(first * 4));
        if (model.props_mesh) graphics_.change_mesh(model.props_mesh, first, corners->data(), corners->size() / 4);
    }
}

// How far what has to come has come. On the heath that is the water. At her home it is the autumn, and that is there from one picture to the next.
double LandModel::come(const Rules& state) {
    constexpr double kAll = 2;
    if (state.land.is_home) return state.autumn ? kAll : -1;
    return state.awake ? state.wake : -1;
}

// What the water has reached is no piece any more. It lies so far beside the land that nobody sees it, and comes back if the day begins again.
void LandModel::soften(Piece& piece, const Piece::Mud& mud, bool is_wet) {
    constexpr float kBeside = 8192;
    std::vector<Corner>& corners = piece.model->props.corners;
    for (size_t at = mud.first * 4; at < (mud.first + mud.quads) * 4; at++) corners[at].x += is_wet ? -kBeside : kBeside;
    if (piece.model->props_mesh) graphics_.change_mesh(piece.model->props_mesh, mud.first, &corners[mud.first * 4], mud.quads);
}

void LandModel::follow(const Rules& state, const Rectangle& seen) {
    const double wake = come(state);
    Wake::at = static_cast<float>(wake);
    Wake::grows = land_.comes_slowly ? 2.0f : 0.05f, Wake::brown = land_.comes_slowly ? static_cast<float>(1 - smooth(0.9, 2.1, wake)) : 0;
    if (wake != wake_) {
        // The clock runs for days, and the water is there on the first evening. Whoever draws what is around it has to look again only when it has moved.
        bool has_moved = land_.is_home;
        for (Piece& piece : pieces_) {
            if (!piece.model || land_.is_home) continue;
            const size_t before = piece.flooded;
            while (piece.flooded < piece.floods.size() && static_cast<double>(piece.floods[piece.flooded].first) <= wake) piece.model->wet[piece.floods[piece.flooded++].second] = 1;
            while (piece.flooded > 0 && static_cast<double>(piece.floods[piece.flooded - 1].first) > wake) piece.model->wet[piece.floods[--piece.flooded].second] = 0;
            has_moved = has_moved || piece.flooded != before;
            while (piece.gone < piece.mud.size() && static_cast<double>(piece.mud[piece.gone].when) <= wake) soften(piece, piece.mud[piece.gone++], true);
            while (piece.gone > 0 && static_cast<double>(piece.mud[piece.gone - 1].when) > wake) soften(piece, piece.mud[--piece.gone], false);
        }
        for (Piece& piece : pieces_) if (piece.pool && piece.pool->follow(wake)) has_moved = true;
        if (has_moved) rooms_.change_water();
        wake_ = wake;
    }
    pictures_++;
    for (size_t number = 0; number < slots_.size(); number++) {
        Slot& slot = slots_[number];
        if (!pieces_[slot.piece].model) continue;
        // A tree has thousands of leaves, and nobody sees how each of them unfolds. So they take turns.
        if (slot.thing.kind == Thing::kTree && (number + pictures_) % 4 && pictures_ % slots_.size() != number) continue;
        constexpr float kFar = 130;
        const float x = static_cast<float>(slot.thing.x), y = static_cast<float>(slot.thing.y);
        const bool is_near = x > seen.left - kFar && x < seen.right + kFar && y > seen.top - kFar && y < seen.bottom + kFar;
        // What is further away changes later, one after the other, so that all of it has when somebody comes there.
        const bool is_its_turn = is_near || pictures_ % slots_.size() == number;
        if (const Look look = is_its_turn ? look_of(slot.thing, slot.growth, state) : slot.shown; !is_same(look, slot.shown)) {
            const bool is_quick = !land_.comes_slowly || slot.thing.kind == Thing::kStone || slot.thing.kind == Thing::kPod;
            const int now = state_of(slot.thing, wake);
            if (is_quick || slot.state != now || !is_only_older(look, slot.shown)) put(slot, look), slot.state = now;
        }
        constexpr double kHasLeaves = 0.8;
        if (slot.thing.kind == Thing::kTree && !slot.has_shade && slot.shown.awake > kHasLeaves) grow_shade(slot);
    }
    for (Piece& piece : pieces_) {
        if (!piece.renews || pictures_ < piece.renews) continue;
        rooms_.renew(*piece.model);
        piece.renews = 0;
        break;  // the next one in the next picture
    }
    follow_fire(state, seen);
}

// --- The flat picture ------------------------------------------------------------------------------------------------

void LandModel::lay(Scene& scene, const Rules& state) {
    const Rectangle seen{scene.atlas.x, scene.atlas.y, scene.atlas.x + static_cast<float>(scene.atlas.part.width), scene.atlas.y + static_cast<float>(scene.atlas.part.height)};
    const double wake = come(state);
    // A quad for each cell that somebody sees, whose corners are covered as `much` says: by a picture, or by plain white. Each corner is asked for once.
    const auto by_cells = [&](bool has_picture, auto&& much, uint32_t colour = 0xffffff) {
        const Graphics::Plain plain = graphics_.plain();
        for (const Piece& piece : pieces_) {
            if (!piece.model) continue;
            const auto cells = [](double way, int most) { return std::clamp(static_cast<int>(std::floor(way / kCell)), 0, most); };
            const int left = cells(seen.left - piece.left, piece.columns), right = cells(seen.right - piece.left + kCell, piece.columns);
            const int top = cells(seen.top - piece.top, piece.rows), bottom = cells(seen.bottom - piece.top + kCell, piece.rows);
            if (left >= right || top >= bottom) continue;
            const size_t wide = static_cast<size_t>(piece.columns + 1), across = static_cast<size_t>(right - left + 1);
            much_.clear();
            for (int row = top; row <= bottom; row++) {
                const size_t first = static_cast<size_t>(row) * wide;
                for (int column = left; column <= right; column++) much_.push_back(static_cast<uint8_t>(clamp(much(piece, first + static_cast<size_t>(column)), 0, 1) * 255));
            }
            for (int row = top; row < bottom; row++) {
                for (int column = left; column < right; column++) {
                    const uint8_t* const at = &much_[static_cast<size_t>(row - top) * across + static_cast<size_t>(column - left)];
                    const uint32_t there[4] = {at[0], at[1], at[across + 1], at[across]};
                    if (!(there[0] | there[1] | there[2] | there[3])) continue;
                    Vertex* const corner = graphics_.quads(1, has_picture ? piece.awake : plain.texture);
                    for (int i = 0; i < 4; i++) {
                        const int c = column + (i == 1 || i == 2), r = row + (i > 1);
                        corner[i] = {static_cast<float>(piece.left + c * kCell), static_cast<float>(piece.top + r * kCell), there[i] << 24 | colour, has_picture ? static_cast<float>(c) / static_cast<float>(piece.columns) : plain.u,
                                     has_picture ? static_cast<float>(r) / static_cast<float>(piece.rows) : plain.v};
                    }
                }
            }
        }
    };
    const auto cover = [&](const Piece& piece, int texture) {
        const float left = static_cast<float>(piece.left), top = static_cast<float>(piece.top), right = left + static_cast<float>(piece.columns * kCell), bottom = top + static_cast<float>(piece.rows * kCell);
        if (left > seen.right || top > seen.bottom || right < seen.left || bottom < seen.top) return;
        Vertex* const corner = graphics_.quads(1, texture);
        corner[0] = {left, top, 0xffffffff, 0, 0}, corner[1] = {right, top, 0xffffffff, 1, 0}, corner[2] = {right, bottom, 0xffffffff, 1, 1}, corner[3] = {left, bottom, 0xffffffff, 0, 1};
    };
    if (!land_.is_home && wake > 0 && scene.water.wants_shapes()) {
        graphics_.begin_recording();
        scene.atlas.use(graphics_, Atlas::kUpper);
        by_cells(false, [&](const Piece& piece, size_t at) {
            const double shape = 0.5 + static_cast<double>(piece.inside[at]) / 14;
            return std::min(shape, 0.5 + (wake - static_cast<double>(piece.when[at])) * 14);
        });
        scene.water.add(RoomTiles::kWater, graphics_.end_recording());
    }
    scene.begin_flat(Atlas::kUpper);
    const bool is_slow = land_.comes_slowly, is_through = wake >= (is_slow ? kNeverComes : 1.5);
    for (const Piece& piece : pieces_) if (piece.model) cover(piece, is_through && piece.awake ? piece.awake : piece.dry);
    if (wake > 0 && is_slow) {
        // A place is dry, then wet and dark, and green long after that.
        by_cells(false, [&](const Piece& piece, size_t at) { return wet_there(corner_of(piece, at), wake); }, 0x1c130b);
        by_cells(true, [&](const Piece& piece, size_t at) { return green_there(piece.greens[at], is_bed(static_cast<double>(piece.inside[at])), wake); });
    }
    if (wake > 0 && !is_slow && !is_through) by_cells(true, [&](const Piece& piece, size_t at) { return (wake - static_cast<double>(piece.when[at])) * 12; });
    graphics_.set_filter(true);
    for (const Piece& piece : pieces_) if (piece.model) cover(piece, piece.ash);
    graphics_.set_filter(false);
    scene.end_flat();
}

}  // namespace reclaim
