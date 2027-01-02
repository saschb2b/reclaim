#include "game/look/land_map.h"

#include <algorithm>
#include <cmath>
#include <numeric>

namespace reclaim {

using namespace beyond;

namespace {

constexpr int kFinest = 2;         // pixels of the sheet for one of the land, if the land is not too large for that
constexpr int kLargestSheet = 4096;
constexpr int kPortions = 4;       // of the shadows that are still missing, in one step
constexpr int kRough = 256;

constexpr char kVertex[] = R"(precision highp float;
uniform mat4 ToScreen;
attribute vec3 in_Position;
attribute vec4 in_Colour;
attribute vec2 in_TextureCoord;
varying vec2 v_Place;

void main() {
    gl_Position = ToScreen * vec4(in_Position, 1.0);
    v_Place = in_TextureCoord;
})";

constexpr char kFragment[] = R"(precision highp float;
uniform sampler2D gm_BaseTexture;
uniform sampler2D u_Mask;   // where she has been, water
uniform sampler2D u_Way;    // how much of the way one sees
uniform sampler2D u_Rough;  // the edge of what she has seen
varying vec2 v_Place;       // on the land, from 0 to 1

uniform vec2 u_Step;   // a quarter of a pixel of the screen, there
uniform vec2 u_Sheet;  // so much of the sheet the land fills
uniform vec2 u_Grain;  // so many times the rough picture lies on the land

void main() {
    vec3 land = vec3(0.0);
    for (int y = 0; y < 4; y++) {
        for (int x = 0; x < 4; x++) land += texture2D(gm_BaseTexture, clamp(v_Place + (vec2(float(x), float(y)) - 1.5) * u_Step, 0.0, 1.0) * u_Sheet).rgb;
    }
    land *= 1.25 / 16.0;
    vec4 mask = texture2D(u_Mask, v_Place);
    float light = dot(land, vec3(0.30, 0.59, 0.11));
    // Reeds stand in the water and are not blue.
    float water = smoothstep(0.35, 0.65, mask.b) * smoothstep(0.00, 0.05, land.b - land.r), path = texture2D(u_Way, v_Place).r * (1.0 - water);
    // Green is loud on a whole page, so it gives up more of its colour than the rest.
    float green = smoothstep(0.0, 0.10, land.g - max(land.r, land.b));
    vec3 pale = mix(vec3(light) * vec3(1.05, 1.0, 0.90), land, mix(0.78, 0.55, green));
    // Darker than the game, with all of its shadows. What is bright gives way, so that nothing in the land is as white as a sign.
    pale *= (0.62 + 0.55 * smoothstep(0.02, 0.34, light)) * mix(0.80, 0.76, green) / (1.0 + 1.5 * max(light - 0.42, 0.0));
    // The palest line on the land, and no paler where the ground is light itself
    pale = mix(pale, vec3(0.98, 0.89, 0.72) * (0.50 + 0.32 * light), path * 0.80);
    vec3 wet = mix(vec3(light), land, 1.05) * vec3(0.62, 0.88, 0.84);
    pale = mix(pale, wet, water);
    // One rough edge: the brush was nearly dry there.
    float rough = texture2D(u_Rough, v_Place * u_Grain).r * 0.7 + texture2D(u_Rough, v_Place.yx * u_Grain * 2.7).r * 0.3;
    float edge = mask.r + (rough - 0.5) * 0.85;
    float there = smoothstep(0.46, 0.54, edge) * (0.45 + 0.55 * smoothstep(0.45, 0.95, mask.r));
    vec2 inside = step(vec2(0.0), v_Place) * step(v_Place, vec2(1.0));
    gl_FragColor = vec4(pale * there * inside.x * inside.y, 1.0);
})";

uint8_t byte(double n) { return static_cast<uint8_t>(std::lround(clamp(n, 0, 1) * 255)); }

// The mean of a grid of cells around each of them, twice, which is nearly as soft as a real blur
void soften(std::vector<float>& cells, int columns, int rows, int reach) {
    std::vector<float> next(cells.size());
    for (int pass = 0; pass < 4; pass++) {
        const bool is_across = pass % 2 == 0;
        const int lines = is_across ? rows : columns, most = is_across ? columns : rows, one = is_across ? 1 : columns, line = is_across ? columns : 1;
        for (int i = 0; i < lines; i++) {
            const auto at = [&](int j) { return static_cast<size_t>(i * line + std::clamp(j, 0, most - 1) * one); };
            float sum = 0;
            for (int j = -reach; j <= reach; j++) sum += cells[at(j)];
            for (int j = 0; j < most; j++) {
                next[at(j)] = sum / static_cast<float>(2 * reach + 1);
                sum += cells[at(j + reach + 1)] - cells[at(j - reach)];
            }
        }
        cells.swap(next);
    }
}

// Short strokes of a dry brush, all in about one direction, which goes on over the edges of the picture
Pixels rough_picture() {
    std::vector<float> all(kRough * kRough, 0.5f);
    uint32_t seed = 9173;
    const auto chance = [&] { return seed = seed * 1664525u + 1013904223u, static_cast<double>(seed >> 8) / static_cast<double>(1u << 24); };
    for (int i = 0; i < 5200; i++) {
        const double x = chance() * kRough, y = chance() * kRough, turn = -0.75 + 0.7 * (chance() - 0.5), far = 5 + 22 * chance(), thick = 0.6 + 2.2 * chance();
        const float shade = static_cast<float>(chance());
        for (double along = 0; along < far; along += 0.7) {
            for (double beside = -thick; beside <= thick; beside += 0.7) {
                const int column = static_cast<int>(x + std::cos(turn) * along - std::sin(turn) * beside + 2 * kRough) % kRough, row = static_cast<int>(y + std::sin(turn) * along + std::cos(turn) * beside + 2 * kRough) % kRough;
                all[static_cast<size_t>(row * kRough + column)] = shade;
            }
        }
    }
    Pixels picture{kRough, kRough, {}};
    for (const float one : all) picture.rgba.insert(picture.rgba.end(), {byte(static_cast<double>(one)), 0, 0, 255});
    return picture;
}

}  // namespace

// Register the program with the rest of the land, before the loading picture.
LandMap::LandMap(Drawing& drawing, LandView& view)
    : graphics_(drawing.graphics), drawing_(drawing), view_(view), shader_(graphics_.add_shader("Map", kVertex, kFragment)) {}

void LandMap::make_mask() {
    const Land& land = state_.land;
    std::vector<float> been(land.cells()), water(land.cells());
    for (size_t i = 0; i < land.cells(); i++) {
        been[i] = i < state_.seen.size() ? state_.seen[i] : 0;
        water[i] = state_.awake && land.depth[i] > 0 && static_cast<double>(land.when[i]) <= state_.wake;
    }
    // The land has no edge that one sees: it gets dark before that.
    for (int row = 0; row < land.rows; row++) {
        for (int column = 0; column < land.columns; column++) {
            const int far = std::min({row, column, land.rows - 1 - row, land.columns - 1 - column});
            if (far < 3) been[static_cast<size_t>(row * land.columns + column)] = 0;
        }
    }
    soften(been, land.columns, land.rows, 3);
    Pixels picture{land.columns, land.rows, {}};
    for (size_t i = 0; i < land.cells(); i++) picture.rgba.insert(picture.rgba.end(), {byte(static_cast<double>(been[i])), 0, byte(static_cast<double>(water[i])), 255});
    if (mask_) graphics_.remove_texture(mask_);
    mask_ = graphics_.add_texture(picture);
}

// The rules lay a way as wide as somebody needs it, all along, and it ends as round as it is wide. Feet tread it narrower here and broader there, leave a ragged edge,
// and where they part it gets lost in the ground.
void LandMap::make_way() {
    constexpr int kFine = 4;                       // times as fine as the cells
    constexpr double kEnds = 0.15, kGoesOn = 0.25, kYard = 0.5;  // so much of the ground around is a way at its end, in its middle, and in a yard
    const Land& land = state_.land;
    std::vector<float> near(land.cells()), bare(land.cells());
    for (size_t i = 0; i < land.cells(); i++) near[i] = land.ground[i] == Ground::kPath, bare[i] = land.ground[i] == Ground::kBare;
    std::vector<float> far = near;
    soften(near, land.columns, land.rows, 1);
    soften(far, land.columns, land.rows, 5);
    std::vector<float> yard(land.cells());
    for (size_t i = 0; i < land.cells(); i++) yard[i] = far[i] > kYard;
    soften(bare, land.columns, land.rows, 5);
    soften(yard, land.columns, land.rows, 5);
    const auto at = [&](const std::vector<float>& of, double x, double y) {
        const double across = clamp(x / kCell - 0.5, 0, land.columns - 1.001), down = clamp(y / kCell - 0.5, 0, land.rows - 1.001);
        const int column = static_cast<int>(across), row = static_cast<int>(down);
        const size_t first = static_cast<size_t>(row * land.columns + column), wide = static_cast<size_t>(land.columns);
        return lerp(lerp(static_cast<double>(of[first]), static_cast<double>(of[first + 1]), across - column), lerp(static_cast<double>(of[first + wide]), static_cast<double>(of[first + wide + 1]), across - column), down - row);
    };
    Pixels picture{land.columns * kFine, land.rows * kFine, {}};
    picture.rgba.resize(land.cells() * static_cast<size_t>(kFine * kFine * 4));
    size_t to = 0;
    for (int row = 0; row < picture.height; row++) {
        for (int column = 0; column < picture.width; column++, to += 4) {
            const double x = (column + 0.5) * kCell / kFine, y = (row + 0.5) * kCell / kFine, share = at(near, x, y);
            if (share < 0.05) continue;
            const double around = at(far, x, y), broad = noise(x / 46, y / 46, 61), rag = noise(x / 9, y / 9, 62), grain = noise(x / 3.2, y / 3.2, 63);
            // Between the houses all of the ground is trodden, and no way is left to see.
            const double goes_on = smooth(kEnds, kGoesOn, around) * (1 - smooth(0.02, 0.2, at(yard, x, y))) * (1 - smooth(0.1, 0.8, at(bare, x, y) / std::max(1 - around, 0.1)));
            const double from = 0.55 + 0.36 * (broad - 0.5) + 0.26 * (rag - 0.5) + 0.18 * (grain - 0.5) + 0.36 * (1 - goes_on);
            picture.rgba[to] = byte(smooth(from - 0.12, from + 0.16, share) * (0.72 + 0.28 * smooth(0.25, 0.75, rag * 0.5 + broad * 0.5)) * goes_on);
        }
    }
    // A roof hides the way below it.
    for (const Thing& thing : land.things) {
        if (thing.kind != Thing::kHouse && thing.kind != Thing::kMill) continue;
        const auto place = [](double way, int most) { return std::clamp(static_cast<int>(std::lround(way * kFine / kCell)), 0, most); };
        const int left = place(thing.x - thing.wide / 2 - 4, picture.width), right = place(thing.x + thing.wide / 2 + 4, picture.width);
        for (int row = place(thing.y - 38, picture.height); row < place(thing.y + 4, picture.height); row++) {
            for (int column = left; column < right; column++) picture.rgba[static_cast<size_t>(row * picture.width + column) * 4] = 0;
        }
    }
    if (way_) graphics_.remove_texture(way_);
    way_ = graphics_.add_texture(picture);
}

void LandMap::begin(const Rules& state, Point middle) {
    stop();
    const bool is_other = !sheet_ || state.land.is_home != state_.land.is_home || state.land.cells() != state_.land.cells();
    if (is_other || state.awake != state_.awake || state.autumn != state_.autumn || (state.awake && std::fabs(state.wake - state_.wake) > 0.05)) is_whole_ = false;
    state_ = state;
    state_.rain = state_.wet = state_.clouds = 0;
    if (!rough_) rough_ = graphics_.add_texture(rough_picture());
    make_mask();
    if (is_other) make_way();
    const Rectangle part = view_.above();
    const double fine = std::min<double>(kFinest, static_cast<double>(kLargestSheet) / std::max(state.land.width, state.land.height));
    tile_ = {static_cast<int>(std::lround(static_cast<double>(part.right) * fine)), static_cast<int>(std::lround(static_cast<double>(part.bottom) * fine))};
    wide_ = static_cast<double>(part.right), high_ = static_cast<double>(part.bottom);
    columns_ = static_cast<int>(std::ceil(state.land.width / wide_)), rows_ = static_cast<int>(std::ceil(state.land.height / high_));
    const Size sheet{columns_ * tile_.width, rows_ * tile_.height};
    if (!sheet_) sheet_ = graphics_.add_surface(sheet.width, sheet.height);
    else if (graphics_.width(sheet_) != sheet.width || graphics_.height(sheet_) != sheet.height) graphics_.resize_surface(sheet_, sheet.width, sheet.height);
    middle_ = middle;
    lacks_shadows_ = view_.prepare_above(state_);
    list_tiles();
}

// From the middle outwards
void LandMap::list_tiles() {
    left_.resize(static_cast<size_t>(columns_ * rows_));
    std::iota(left_.begin(), left_.end(), 0);
    const auto far = [&](int tile) { return length((tile % columns_ + 0.5) * wide_ - middle_.x, (tile / columns_ + 0.5) * high_ - middle_.y); };
    std::sort(left_.begin(), left_.end(), [&](int one, int other) { return far(one) > far(other); });
}

// Whoever looks at the map while the land gets its leaves sees it at once, and then all of it again with the shadows of these.
void LandMap::go_on() {
    if (!lacks_shadows_) return;
    for (int i = 0; i < kPortions; i++) {
        if (view_.prepare_above(state_)) continue;
        lacks_shadows_ = false;
        return list_tiles();
    }
}

bool LandMap::step() {
    if (left_.empty()) return false;
    const int column = left_.back() % columns_, row = left_.back() / columns_;
    if (!is_drawing_) view_.begin_above(tile_);
    is_drawing_ = true;
    const int canvas = view_.draw_above(state_, column * wide_, row * high_);
    graphics_.copy(sheet_, column * tile_.width, row * tile_.height, canvas, {0, 0, tile_.width, tile_.height});
    left_.pop_back();
    if (!left_.empty()) return true;
    is_whole_ = true;
    if (is_drawing_) view_.end_above();
    is_drawing_ = false;
    return false;
}

void LandMap::stop() {
    if (is_drawing_) view_.end_above();
    is_drawing_ = false;
    left_.clear();
    lacks_shadows_ = false;
}

void LandMap::draw(Point middle, double near, const Size& size) {
    const Graphics::Settings before = graphics_.settings();
    const double wide = state_.land.width, high = state_.land.height;
    const float left = static_cast<float>((middle.x - size.width / near / 2) / wide), top = static_cast<float>((middle.y - size.height / near / 2) / high);
    const float right = static_cast<float>((middle.x + size.width / near / 2) / wide), bottom = static_cast<float>((middle.y + size.height / near / 2) / high);
    const float step[] = {static_cast<float>(0.25 / near / wide), static_cast<float>(0.25 / near / high)};
    const float sheet[] = {static_cast<float>(wide / (columns_ * wide_)), static_cast<float>(high / (rows_ * high_))};
    constexpr double kGrain = 420;  // pixels of the land
    const float grain[] = {static_cast<float>(wide / kGrain), static_cast<float>(high / kGrain)};
    graphics_.set_filter(true);
    graphics_.set_blending(false);
    graphics_.set_shader(shader_);
    graphics_.set_uniform(graphics_.find_uniform(shader_, "u_Step"), step, 2);
    graphics_.set_uniform(graphics_.find_uniform(shader_, "u_Sheet"), sheet, 2);
    graphics_.set_uniform(graphics_.find_uniform(shader_, "u_Grain"), grain, 2);
    graphics_.set_stage(graphics_.find_sampler(shader_, "u_Mask"), mask_, Graphics::kFiltered);
    graphics_.set_stage(graphics_.find_sampler(shader_, "u_Way"), way_, Graphics::kFiltered);
    graphics_.set_stage(graphics_.find_sampler(shader_, "u_Rough"), rough_, Graphics::kFiltered | Graphics::kRepeated);
    Vertex* const corner = graphics_.quads(1, sheet_);
    const float w = static_cast<float>(size.width), h = static_cast<float>(size.height);
    corner[0] = {0, 0, 0xffffffff, left, top}, corner[1] = {w, 0, 0xffffffff, right, top}, corner[2] = {w, h, 0xffffffff, right, bottom}, corner[3] = {0, h, 0xffffffff, left, bottom};
    graphics_.set_shader(-1);
    graphics_.set_settings(before);
}

void LandMap::close() {
    stop();
    is_whole_ = false;
    if (sheet_) graphics_.remove_texture(sheet_);
    if (mask_) graphics_.remove_texture(mask_);
    if (way_) graphics_.remove_texture(way_);
    sheet_ = mask_ = way_ = 0;
}

}  // namespace reclaim
