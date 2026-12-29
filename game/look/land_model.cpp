#include "game/look/fallen.h"
#include "game/look/land_model.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

#include "game/look/hearths.h"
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

struct Tone {
    double red, green, blue;
};
constexpr Tone tone(uint32_t colour) { return {static_cast<double>(colour >> 16), static_cast<double>(colour >> 8 & 255), static_cast<double>(colour & 255)}; }
Tone mix(const Tone& a, const Tone& b, double part) { return {lerp(a.red, b.red, part), lerp(a.green, b.green, part), lerp(a.blue, b.blue, part)}; }
uint8_t byte(double value) { return static_cast<uint8_t>(clamp(value, 0, 255)); }

// How far from the next crack in dried mud a place is, in pixels, and a number for the clod that it lies on
struct Clod {
    double crack, own;
};
Clod clod_at(double x, double y) {
    constexpr double kWide = 13;
    const double column = std::floor(x / kWide), row = std::floor(y / kWide);
    double first = 1e9, second = 1e9, own = 0;
    for (int i = 0; i < 9; i++) {
        const double c = column + i % 3 - 1, r = row + i / 3 - 1;
        const double far = length((c + 0.15 + 0.7 * hash(c, r, 61)) * kWide - x, ((r + 0.15 + 0.7 * hash(c, r, 62)) * kWide - y) * 1.15);
        if (far < first) second = first, first = far, own = hash(c, r, 63);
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

bool is_same(const Look& a, const Look& b) {
    return a.awake == b.awake && a.garden == b.garden && a.turned == b.turned && a.lit == b.lit && a.taken == b.taken && a.lee_is_east == b.lee_is_east && a.autumn == b.autumn && a.sleeps == b.sleeps;
}

// What stands there stands on the ground.
Built built_on(const Land& land, const Thing& thing, const Look& look, bool leaves) {
    Built built = build(thing, look, leaves);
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

void LandModel::read(Piece& piece) const {
    for (int row = 0; row <= piece.rows; row++) {
        for (int column = 0; column <= piece.columns; column++) {
            const double x = piece.left + column * kCell, y = piece.top + row * kCell;
            const Water water = land_.is_home ? Water{-999, 0} : water_at(x, y);
            piece.inside.push_back(static_cast<float>(water.inside));
            const Coming coming = land_.comes_slowly ? coming_at(x, y) : Coming{std::min(water.when, kNever), std::min(water.when, kNever)};
            piece.when.push_back(static_cast<float>(coming.water)), piece.green.push_back(static_cast<float>(coming.green));
            // Where it is low the rain of the first evening stays longest. All of that ground falls towards the water.
            if (land_.comes_slowly) piece.low.push_back(static_cast<float>(clamp(0.75 * smooth(-190, -12, water.inside) + 0.9 * (noise(x / 74, y / 58, 47) - 0.5) + 0.35 * (noise(x / 21, y / 17, 48) - 0.5) + 0.12, 0, 1)));
            double shade = 0;
            for (const Thing& thing : land_.things) {
                if (thing.kind == Thing::kTree && std::fabs(thing.x - x) < 60 && std::fabs(thing.y - y) < 60 && !stays_dead(land_, thing)) shade = std::max(shade, thing.r * (1 - smooth(14, 46, length(x - thing.x, (y - thing.y) * 1.25))));
            }
            piece.shade.push_back(static_cast<float>(shade));
            if (!land_.is_home) continue;
            double litter = 0;
            for (const Thing& thing : land_.things) if (thing.kind == Thing::kTree) litter = std::max(litter, litter_at(thing, x, y));
            piece.litter.push_back(static_cast<float>(litter));
        }
    }
}

// --- The ground ------------------------------------------------------------------------------------------------------

LandModel::Share LandModel::share_at(double x, double y) const {
    const double across = x / kCell - 0.5, down = y / kCell - 0.5, rag = (noise(x / 7, y / 7, 33) - 0.5) * 0.55;
    const int column = static_cast<int>(std::floor(across)), row = static_cast<int>(std::floor(down));
    Share share{rag, rag, rag, rag};
    for (int i = 0; i < 4; i++) {
        const double much = (i % 2 ? across - column : 1 - across + column) * (i / 2 ? down - row : 1 - down + row);
        switch (land_.ground[static_cast<size_t>(std::clamp(row + i / 2, 0, land_.rows - 1) * land_.columns + std::clamp(column + i % 2, 0, land_.columns - 1))]) {
            case Ground::kPath: share.path += much; break;
            case Ground::kBare: share.bare += much; break;
            case Ground::kRock: share.rock += much; break;
            case Ground::kSand: share.sand += much; break;
            default: break;
        }
    }
    return share;
}

double LandModel::shore_at(const Piece& piece, double x, double y) const { return at_corner(piece.inside, piece, x + 0.5, y + 0.5) + (noise(x / 5, y / 5, 34) - 0.5) * 3; }

// The painter of the engine has made soil and sand of it, with all their small heights. Here they get the colours of this land, dry and awake.
void LandModel::paint(Piece& piece, const Pixels& base, const std::vector<uint8_t>& kinds) {
    const int wide = piece.columns * kCell, high = piece.rows * kCell;
    Pixels dry{wide, high, std::vector<uint8_t>(static_cast<size_t>(wide * high * 4))}, awake = dry;
    // The painter begins each piece with other numbers. What is broad in its light would end at the border, so close to that only the grain is left of it.
    const std::vector<float> light_in_it = light_in(base, kinds);
    const Broad light_there(light_in_it, wide, 16), light_near(light_in_it, wide, 4);
    size_t to = 0;
    for (int py = 0; py < high; py++) {
        for (int px = 0; px < wide; px++, to += 4) {
            const double x = piece.left + px, y = piece.top + py;
            const double at_border = 1 - smooth(1, 26, std::min({px, py, wide - 1 - px, high - 1 - py})), light_here = at_border > 0 ? lerp(light_there.at(px, py), light_near.at(px, py), at_border) : light_there.at(px, py);
            const double own = clamp(static_cast<double>(light_in_it[to / 4]) / std::max(light_here, 0.01), 0.55, 1.5), grain = lerp(1, own, 0.85);
            const double broad = noise(x / 85, y / 85, 31), fine = noise(x / 17, y / 17, 32), inside = shore_at(piece, x, y);
            const Share share = share_at(x, y);
            const double shade = std::min(at_corner(piece.shade, piece, x + 0.5, y + 0.5), 1.0), litter = shade * smooth(0.44, 0.62, noise(x / 6, y / 5, 39) + 0.25 * (shade - 0.6));
            const double path = smooth(0.36, 0.62, share.path), bare = smooth(0.36, 0.62, share.bare), rock = smooth(0.3, 0.7, share.rock), sand = smooth(0.36, 0.62, share.sand);

            // Dry: old gold over grey peat, with the violet of heather in broad patches
            Tone a = mix(tone(0x8A7448), tone(0xA99058), smooth(0.25, 0.75, broad * 0.6 + fine * 0.4));
            a = mix(a, tone(0x7C6058), 0.75 * smooth(0.54, 0.70, noise(x / 110, y / 110, 35) + (fine - 0.5) * 0.24));
            a = mix(a, tone(0x6C5A42), 0.62 * litter);  // what is left of old leaves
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
            b = mix(b, earth, path * 0.94);
            b = mix(b, mix(earth, tone(0x54663A), 0.45), bare * (0.88 - 0.30 * fine));
            b = mix(b, tone(0x6F7355), rock);
            if (sand > 0) b = mix(b, mix(tone(0x9A8650), tone(0xBEA468), fine), sand * (0.22 + 0.68 * bald_at(x, y)));
            double light = 1;
            if (inside > -9) {
                const Clod clod = clod_at(x + 4 * fine, y);
                const double bed = smooth(-3, 2.5, inside);
                Tone mud = mix(tone(0xA8946F), tone(0x7E6A4E), smooth(0, 26, inside));
                mud = mix(mud, tone(0xBFB496), 0.55 * smooth(0.62, 0.80, noise(x / 46, y / 46, 36)));  // salt
                const double crack = 1 - smooth(0.5, 1.9, clod.crack);
                mud = mix(mud, tone(0x4E3B2B), 0.80 * crack * smooth(1, 9, inside));
                light = lerp(1, 0.93 + 0.14 * clod.own, bed);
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
            const Tone tones[2] = {a, b};
            uint8_t* const pictures[2] = {&dry.rgba[to], &awake.rgba[to]};
            for (int i = 0; i < 2; i++) {
                const double much = grain * (i ? 1 : light);
                pictures[i][0] = byte(tones[i].red * much), pictures[i][1] = byte(tones[i].green * much), pictures[i][2] = byte(tones[i].blue * much), pictures[i][3] = 255;
            }
        }
    }

    piece.dry = graphics_.add_texture(dry);
    piece.awake = graphics_.add_texture(awake);
    prepare_burnt(piece);
}

// --- What grows ------------------------------------------------------------------------------------------------------

void LandModel::plant(Piece& piece, RoomModel& model) {
    using U = Undergrowth;
    Planter planter(piece.top, piece.rows * kCell);
    U(land_, static_cast<int>(piece.left) / kCell, static_cast<int>(piece.top) / kCell, piece.columns, piece.rows, piece.inside).plant(planter);
    model.meadow = planter.take();
    piece.grass = model.meadow.corners;
    const bool leaves = rooms_.has_leaves();

    // Which of them wait for the water, and in which cell each stands that can burn
    const size_t cells = static_cast<size_t>(piece.columns * piece.rows);
    std::vector<uint32_t> cell_of(piece.grass.size() / 4, ~0u);
    piece.starts.assign(cells + 1, 0);
    std::vector<const Thing*> ledges;
    for (const Thing& thing : land_.things) {
        const double wide = std::fabs(thing.r) + (thing.kind == Thing::kBank ? 10 : 0);
        if ((thing.kind == Thing::kLedge || thing.kind == Thing::kBank) && thing.x + wide > piece.left && thing.x - wide < piece.left + piece.columns * kCell) ledges.push_back(&thing);
    }
    for (size_t card = 0; card < cell_of.size(); card++) {
        Corner* const corner = &piece.grass[card * 4];
        const double at_x = static_cast<double>(corner->x), at_y = static_cast<double>(corner->y);
        const float grows = corner->z;
        double high = land_.height_at(at_x, at_y);
        bool is_on_stone = false;
        for (const Thing* const ledge : ledges) {
            const double turf = turf_over(land_, *ledge, at_x, at_y);
            high = std::max(high, turf), is_on_stone |= turf == -2;
        }
        for (int i = 1; i < 4 && is_on_stone; i++) corner[i].x = corner->x, corner[i].y = corner->y, corner[i].u = corner->u;  // Nothing grows there.
        const float ground = static_cast<float>(high);
        for (int i = 0; i < 4; i++) corner[i].z = ground;
        if (grows < U::kIsDry / 2) continue;
        const bool is_awake = grows > (U::kIsDry + U::kIsAwake) / 2;
        const double x = static_cast<double>(corner->x), y = static_cast<double>(corner->y);
        Meadow::Growing how = is_awake ? Meadow::kComes : Meadow::kGoes;
        double when = std::max(at_corner(piece.when, piece, x, y) + 0.05 * hash(x, y, 44), 0.0);
        if (land_.comes_slowly) {
            const int kind = static_cast<int>(corner->colour >> 24 & 7);
            const double own = hash(x, y, 44), water = at_corner(piece.when, piece, x, y), green = at_corner(piece.green, piece, x, y);
            // One kind after the other: grass, what lies low, clover, ferns, and flowers at last
            constexpr struct { double from, over; } kTurn[] = {{0.30, 0.45}, {1.75, 0.9}, {0.5, 0.6}, {0.7, 0.7}, {1.7, 0.8}, {0.35, 0.7}, {0, 0}, {0, 0.55}};
            if (grows > (U::kIsTaken + U::kIsShoot) / 2) how = Meadow::kComes, when = green - 0.06 + 0.12 * own;
            else if (grows > (U::kIsLeft + U::kIsTaken) / 2) how = Meadow::kPasses, when = water + 0.001 * own;
            else if (grows > (U::kIsAwake + U::kIsLeft) / 2) how = Meadow::kLands, when = water + 0.003;
            else if (is_awake) when = green + kTurn[kind].from + kTurn[kind].over * own + (at_corner(piece.inside, piece, x, y) > 0 ? 1.1 : 0);  // Reed has to come up from below the water.
            else when = at_corner(piece.inside, piece, x, y) > -3 ? water + 0.01 * own : green + (own < 0.36 ? 0.1 : 0.7 + 1.2 * own);  // The night's rain lays a third of the straw flat. The rest stays until the green is higher.
            when = std::min(when, kNeverComes);
        }
        // In the pictures of the lighter qualities straw is greener than the straw of the others.
        const bool is_straw = (corner->colour >> 24 & 7) == static_cast<uint32_t>(MeadowCard::kStraw);
        for (int i = 0; i < 4 && is_straw && !leaves; i++) corner[i].colour &= ~0xffu;
        for (int i = 0; i < 4; i++) corner[i].v = leaves ? Meadow::growing(how, when, false) : Meadow::growing(how, when, corner[i].v);
        const size_t cell = static_cast<size_t>(std::clamp(static_cast<int>((y - piece.top) / kCell), 0, piece.rows - 1) * piece.columns + std::clamp(static_cast<int>((x - piece.left) / kCell), 0, piece.columns - 1));
        cell_of[card] = static_cast<uint32_t>(cell);
        piece.starts[cell + 1]++;
    }
    for (size_t i = 0; i < cells; i++) piece.starts[i + 1] += piece.starts[i];
    piece.cards.resize(piece.starts[cells]);
    std::vector<uint32_t> next = piece.starts;
    for (size_t card = 0; card < cell_of.size(); card++) if (cell_of[card] != ~0u) piece.cards[next[cell_of[card]]++] = static_cast<uint32_t>(card);
    piece.singed.assign(piece.cards.size(), 0);
    model.meadow.corners = piece.grass;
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
    for (int py = 0; py < plan.height(); py++) {
        for (int px = 0; px < plan.width(); px++) {
            const double x = piece.left + px, y = piece.top + py;
            const Share share = share_at(x, y);
            constexpr double kIsIt = 0.49, kIsBed = -0.25;
            const uint8_t kind = shore_at(piece, x, y) > kIsBed ? GroundStyle::kMud : share.path > kIsIt ? GroundStyle::kDust : share.sand > kIsIt ? GroundStyle::kDunes :
                share.bare > kIsIt ? GroundStyle::kGround : GroundStyle::kPeat;
            plan.grounds[static_cast<size_t>(py * plan.width() + px)] = kind;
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
            ground.form.heights.push_back(static_cast<float>(1.5 * noise(x / 46, y / 46, 51) * (1 - smooth(-20, 0, inside)) - 3.2 * smooth(-3, 22, inside) + dune + land_.height_at(x, y)));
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
        if (corner.x < west + kAt) corner.x = west - kOver;
        else if (corner.x > east - kAt) corner.x = east + kOver;
        if (corner.y < north + kAt) corner.y = north - kOver;
        else if (corner.y > south - kAt) corner.y = south + kOver;
    }

    Props& props = model->props;
    props.width = columns, props.height = rows, props.x = piece.left, props.y = piece.top;
    props.cells.resize(static_cast<size_t>(Props::kPlanes * columns * rows));
    PropBuilder builder(props, leaves);
    while (builder.step()) {}
    const size_t first_slot = slots_.size();
    for (const Thing& thing : land_.things) {
        if (thing.x < model->left || thing.x >= model->right || thing.y < model->top - (number < 4 ? 40 : 0) || thing.y >= model->bottom) continue;
        const Look look = look_of(thing, first_);
        Built built = built_on(land_, thing, look, leaves);
        PropBuilder::Order order;
        // A tree is where the middle of its trunk is. Turf stands on a ledge up to its back edge, and on a bank all along it, and would be hidden by them.
        const double foot = thing.y + (thing.kind == Thing::kTree ? 6 : thing.kind == Thing::kLedge ? -11 - std::fabs(thing.wide) * thing.r : thing.kind == Thing::kBank ? std::min(0.0, thing.wide) - 1 : 0);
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
        slot.thing = thing, slot.piece = number;
        size_t most[2] = {built.body.size(), built.plant.size()};  // A tree has always as much.
        for (int i = 0; i < 12 && thing.kind != Thing::kTree; i++) {
            Look other;
            other.awake = i % 2, other.garden = i / 2 % 4, other.lit = i % 3 == 0, other.autumn = i % 5 == 0, other.taken = i > 7, other.lee_is_east = i % 4 < 2;
            const Built that = reclaim::build(thing, other, leaves);
            most[0] = std::max(most[0], that.body.size()), most[1] = std::max(most[1], that.plant.size());
        }
        const float mark = static_cast<float>(-5000.0 - static_cast<double>(slots_.size()));
        const Corner nowhere{mark, static_cast<float>(thing.y), 0, 0, 0, 0};
        slot.bodies = static_cast<uint32_t>(most[0] / 4), slot.plants = static_cast<uint32_t>(most[1] / 4);
        builder.add_body(order, Corners(most[0], nowhere));
        builder.add_plant(order, Corners(most[1], nowhere));
        slots_.push_back(slot);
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
        if (x > -5000) continue;
        Slot& slot = slots_[static_cast<size_t>(std::lround(-5000 - x))];
        const bool is_plant = quad < props.starts[static_cast<size_t>(Props::kGroups * props.rows)];
        uint32_t& first = is_plant ? slot.plant : slot.body;
        if (first == 0 || quad < first) first = quad;
    }
    piece.model = model.get();
    for (size_t i = first_slot; i < slots_.size(); i++) put(slots_[i], look_of(slots_[i].thing, first_)), slots_[i].has_shade = slots_[i].shown.awake > 0.8;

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
    paint(piece, model->ground[1].picture, plan.grounds);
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
            model->floods.push_back(at_corner(piece.inside, piece, piece.left + (cell % columns + 0.5) * kCell, piece.top + (cell / columns + 0.5) * kCell) > -3);
        }
        piece.pool = std::make_unique<Pool>(graphics_);
        piece.pool->open(piece.left, piece.top, columns, rows, piece.inside, piece.when, land_.comes_slowly ? 0.035 : 0.075, land_.comes_slowly);
        model->pools[1] = {piece.pool->texture(), {static_cast<float>(model->left), static_cast<float>(model->top), static_cast<float>(model->right), static_cast<float>(model->bottom)}};
    }
    rooms_.show(std::move(model));
}

// --- What changes ----------------------------------------------------------------------------------------------------

Look LandModel::look_of(const Thing& thing, const Rules& state) {
    Look look;
    const bool is_slow = state.land.comes_slowly;
    const Coming coming = is_slow ? coming_at(thing.x, thing.y) : Coming{};
    const double when = state.land.is_home ? kNever : is_slow ? coming.green + 0.5 : std::min(water_at(thing.x, thing.y).when, kNever);
    look.awake = state.awake ? smooth(when, when + (is_slow ? 1.05 : 0.22), state.wake) : 0;
    if (state.land.is_home) look.awake = 1, look.autumn = state.autumn;
    if (is_slow && thing.kind == Thing::kTree) look.sleeps = !stays_dead(state.land, thing), look.awake *= look.sleeps;
    if (thing.kind == Thing::kStone) look.awake = state.awake ? smooth(0, 0.02, state.wake) : 0;
    if (thing.kind == Thing::kBush || thing.kind == Thing::kHouse) look.awake = look.awake > 0.3 ? 1 : 0;
    if (thing.kind == Thing::kThorn) look.garden = state.garden;
    if (thing.kind == Thing::kMill) look.turned = state.awake && state.wake > (is_slow ? coming.water + 0.02 : 0.72) ? std::fmod(state.time * 1.1, kTau) : 0.3;
    if (thing.kind == Thing::kPod && is_slow) look.awake = state.awake ? smooth(0.60, 0.68, state.wake) : 0;  // in the first night, when the isle is one
    if (thing.kind == Thing::kPod) look.taken = state.have[kRoot];
    look.lit = thing.kind == Thing::kHouse ? state.night() > 0.4 && Hearths::is_lived_in(state) : Hearths::burns(thing, state);
    look.lee_is_east = state.wind.lee_is_east;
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

void LandModel::follow(const Rules& state, const Rectangle& seen) {
    const double wake = come(state);
    Wake::at = static_cast<float>(wake);
    Wake::grows = land_.comes_slowly ? 0.9f : 0.05f, Wake::brown = land_.comes_slowly ? static_cast<float>(1 - smooth(0.9, 2.1, wake)) : 0;
    if (wake != wake_) {
        for (Piece& piece : pieces_) {
            if (!piece.model || land_.is_home) continue;
            for (int row = 0; row < piece.rows; row++) {
                for (int column = 0; column < piece.columns; column++) {
                    const double x = piece.left + (column + 0.5) * kCell, y = piece.top + (row + 0.5) * kCell;
                    piece.model->wet[static_cast<size_t>(row * piece.columns + column)] = at_corner(piece.inside, piece, x, y) > 0 && at_corner(piece.when, piece, x, y) <= wake;
                }
            }
        }
        for (Piece& piece : pieces_) if (piece.pool) piece.pool->follow(wake);
        rooms_.change_water();
        wake_ = wake;
    }
    pictures_++;
    for (size_t number = 0; number < slots_.size(); number++) {
        Slot& slot = slots_[number];
        if (!pieces_[slot.piece].model) continue;
        // A tree has thousands of leaves, and nobody sees how each of them unfolds. So they take turns.
        if (slot.thing.kind == Thing::kTree && (number + pictures_) % 4 && pictures_ % slots_.size() != number) continue;
        const Look look = look_of(slot.thing, state);
        constexpr float kFar = 130;
        const float x = static_cast<float>(slot.thing.x), y = static_cast<float>(slot.thing.y);
        const bool is_near = x > seen.left - kFar && x < seen.right + kFar && y > seen.top - kFar && y < seen.bottom + kFar;
        // What is further away changes later, one after the other, so that all of it has when somebody comes there.
        if ((is_near || pictures_ % slots_.size() == number) && !is_same(look, slot.shown)) put(slot, look);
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
    // Calls visit(piece, column, row) for the cells of all pieces that somebody sees.
    const auto each = [&](auto&& visit) {
        for (const Piece& piece : pieces_) {
            if (!piece.model) continue;
            const auto cells = [](double way, int most) { return std::clamp(static_cast<int>(std::floor(way / kCell)), 0, most); };
            const int left = cells(seen.left - piece.left, piece.columns), right = cells(seen.right - piece.left + kCell, piece.columns);
            const int top = cells(seen.top - piece.top, piece.rows), bottom = cells(seen.bottom - piece.top + kCell, piece.rows);
            for (int row = top; row < bottom; row++) for (int column = left; column < right; column++) visit(piece, column, row);
        }
    };
    const auto cover = [&](const Piece& piece, int texture) {
        const float left = static_cast<float>(piece.left), top = static_cast<float>(piece.top), right = left + static_cast<float>(piece.columns * kCell), bottom = top + static_cast<float>(piece.rows * kCell);
        if (left > seen.right || top > seen.bottom || right < seen.left || bottom < seen.top) return;
        Vertex* const corner = graphics_.quads(1, texture);
        corner[0] = {left, top, 0xffffffff, 0, 0}, corner[1] = {right, top, 0xffffffff, 1, 0}, corner[2] = {right, bottom, 0xffffffff, 1, 1}, corner[3] = {left, bottom, 0xffffffff, 0, 1};
    };
    // A quad for each cell, whose corners are covered as `much` says: by a picture, or by plain white
    const auto by_cells = [&](bool has_picture, auto&& much, uint32_t colour = 0xffffff) {
        each([&](const Piece& piece, int column, int row) {
            uint32_t there[4];
            const size_t wide = static_cast<size_t>(piece.columns + 1), first = static_cast<size_t>(row) * wide + static_cast<size_t>(column);
            const size_t places[4] = {first, first + 1, first + wide + 1, first + wide};
            for (int i = 0; i < 4; i++) there[i] = static_cast<uint32_t>(clamp(much(piece, places[i]), 0, 1) * 255);
            if (!(there[0] | there[1] | there[2] | there[3])) return;
            const Graphics::Plain plain = graphics_.plain();
            Vertex* const corner = graphics_.quads(1, has_picture ? piece.awake : plain.texture);
            for (int i = 0; i < 4; i++) {
                const int c = column + (i == 1 || i == 2), r = row + (i > 1);
                corner[i] = {static_cast<float>(piece.left + c * kCell), static_cast<float>(piece.top + r * kCell), there[i] << 24 | colour, has_picture ? static_cast<float>(c) / static_cast<float>(piece.columns) : plain.u,
                             has_picture ? static_cast<float>(r) / static_cast<float>(piece.rows) : plain.v};
            }
        });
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
    // A place is dry, then wet and dark, and green long after that.
    const auto greened = [&](const Piece& piece, size_t at) {
        const double green = static_cast<double>(piece.green[at]) + 0.25 * hash(static_cast<double>(at), piece.left + piece.top * 3, 45);
        return static_cast<double>(piece.inside[at]) > -2 ? (wake - static_cast<double>(piece.when[at])) * 30 : std::pow(clamp((wake - green) / 1.6, 0, 1), 0.8);
    };
    if (wake > 0 && is_slow) {
        // Clay takes the water up far beyond its edge, and more slowly than that gets there. And all of the land is dark from the rain, until it dries from its high places down.
        const double fell = smooth(0.006, 0.04, wake);
        by_cells(false, [&](const Piece& piece, size_t at) {
            const double low = static_cast<double>(piece.low[at]), inside = static_cast<double>(piece.inside[at]), dries = 0.16 + 0.42 * low;
            const double from_rain = 0.40 * fell * (1 - smooth(dries, dries + 0.16, wake));
            const double takes = fell * clamp((wake + 0.24 - static_cast<double>(piece.when[at])) * 7, 0, 1), wide = 24 + 34 * low;
            const double from_water = 0.62 * takes * (0.45 * smooth(-wide, -wide * 0.35, inside) + 0.55 * smooth(-wide * 0.45, -2, inside));
            return std::max(from_rain, from_water);
        }, 0x1c130b);
        by_cells(true, greened);
    }
    if (wake > 0 && !is_slow && !is_through) by_cells(true, [&](const Piece& piece, size_t at) { return (wake - static_cast<double>(piece.when[at])) * 12; });
    graphics_.set_filter(true);
    for (const Piece& piece : pieces_) if (piece.model) cover(piece, piece.ash);
    graphics_.set_filter(false);
    scene.end_flat();
}

}  // namespace reclaim
