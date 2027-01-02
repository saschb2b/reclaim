#include "game/look/the_deep.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <tuple>

namespace reclaim {

using namespace beyond;

namespace {

// --- Shaders ---------------------------------------------------------------------------------------------------------

// The camera of the game tells no depths, so these are made here, from how far away something is.
constexpr char kVertex[] = R"(precision highp float;
attribute vec3 in_Position;
attribute vec4 in_Colour;
attribute vec2 in_TextureCoord;
uniform mat4 gm_Matrices[5];
varying vec3 at;
varying vec4 colour;
varying vec2 place;
void main() {
    at = in_Position;
    colour = in_Colour;
    place = in_TextureCoord;
    gl_Position = gm_Matrices[4] * vec4(at, 1.0);
    const float kNear = 250.0, kFar = 5200.0;
    gl_Position.z = (gl_Position.w * (kFar + kNear) - 2.0 * kFar * kNear) / (kFar - kNear);
})";

constexpr char kRock[] = R"(precision highp float;
varying vec3 at;
varying vec4 colour;     // with its own shade, and how much of the pattern one sees: of the rock below a half, and of the floor above it
varying vec2 place;
uniform sampler2D Page;
uniform vec3 Light, Deep;
uniform float Fades;     // 1 for the pillars, which get lost in the haze from their tops on
void main() {
    float lost = 0.9 * (1.0 - exp(-pow(-min(at.z, 0.0) / 1900.0, 1.5)));
    vec4 page = texture2D(Page, place);
    bool is_floor = colour.a > 0.5;
    float much = is_floor ? colour.a * 2.0 - 1.0 : colour.a * 2.0;
    float own = is_floor ? page.g : page.r;
    vec3 seen = colour.rgb * (1.0 + 1.3 * much * (own - 0.5));
    seen = mix(seen, vec3(0.86, 0.92, 0.90), lost);
    gl_FragColor = vec4(seen * mix(Light, Deep, smoothstep(0.0, 1500.0, -at.z)), mix(1.0, 1.0 - smoothstep(0.02, 1.0, place.y), Fades));
})";

// The water at the bottom, and the pale air around it. Each point of light is there for a moment only, and now and then the air closes over all of it.
constexpr char kWater[] = R"(precision highp float;
varying vec3 at;
varying vec4 colour;
varying vec2 place;
uniform sampler2D Page;
uniform vec3 Deep;
uniform float Time, Shines;
void main() {
    float far = length(place);
    vec2 drift = vec2(Time * 0.0016, 0.0);
    float air = 0.65 * texture2D(Page, at.xy / 3600.0 + drift).b + 0.35 * texture2D(Page, at.xy / 1300.0 - 0.7 * drift).b;
    vec3 pale = mix(vec3(0.92, 1.03, 1.04), vec3(1.16, 1.22, 1.20), smoothstep(0.30, 0.72, air));
    pale = mix(pale, vec3(1.10, 1.15, 1.14), 0.85 * exp(-0.40 * far * far));
    float shore = far + 0.50 * (texture2D(Page, place * 0.13 + 0.3).b - 0.5) + 0.10 * (texture2D(Page, place * 0.6).b - 0.5);
    float water = 1.0 - smoothstep(0.62, 1.0, shore);
    vec3 blue = mix(vec3(0.03, 0.38, 0.80), vec3(0.20, 0.66, 0.92), smoothstep(0.1, 0.8, shore));
    vec2 q = place * vec2(8.0, 13.0), cell = floor(q), off = fract(q) - 0.5;
    vec4 own = texture2D(Page, (cell + 0.5) / 64.0);
    float turn = fract(own.a * 7.3 + Time * (0.16 + 0.2 * own.b));
    float there = smoothstep(0.0, 0.05, turn) * smoothstep(0.24, 0.10, turn) * step(0.35, fract(own.a * 31.7));
    float comes = 0.3 + 0.7 * smoothstep(-0.5, 0.7, sin(Time * 0.43) + 0.5 * sin(Time * 0.27 + 2.0));
    float spark = smoothstep(0.5, 0.1, length(off * vec2(0.9, 1.7))) * there * comes * Shines * smoothstep(0.9, 0.6, shore);
    vec3 seen = mix(pale, blue, water * (0.94 - 0.5 * smoothstep(0.62, 0.9, air))) * Deep;
    gl_FragColor = vec4(mix(seen, vec3(1.0, 0.99, 0.94), spark), 1.0);
})";

constexpr char kMist[] = R"(precision highp float;
varying vec3 at;
varying vec4 colour;     // thin where it touches the rock
varying vec2 place;
uniform sampler2D Page;
uniform vec3 Deep;
uniform float Time;
void main() {
    vec2 q = place + vec2(Time * 0.0022, 0.0);
    float large = texture2D(Page, q).b, small = texture2D(Page, q * 2.7 + vec2(0.3, Time * 0.0011)).b;
    float thick = smoothstep(0.50, 0.92, large * 0.72 + small * 0.28);
    gl_FragColor = vec4(colour.rgb * Deep * (0.94 + 0.12 * small), thick * colour.a);
})";

// The patterns, painted once on a page that goes on at all its sides: red is rock, in short upright strokes, green is a floor with flat ones, blue are clouds, and alpha is
// a number for each place.
constexpr char kPainter[] = R"(precision highp float;
varying vec2 v_Place;
float grain(vec2 p, float own) {
    p = mod(p + own * 17.0, 289.0);
    float a = mod((34.0 * p.x + 1.0) * p.x, 289.0) + p.y;
    return mod(mod((34.0 * a + 1.0) * a, 289.0) * 41.0, 289.0) / 289.0;
}
float noise(vec2 p, vec2 round, float own) {
    vec2 i = floor(p), f = p - i;
    f *= f * (3.0 - 2.0 * f);
    return mix(mix(grain(mod(i, round), own), grain(mod(i + vec2(1.0, 0.0), round), own), f.x), mix(grain(mod(i + vec2(0.0, 1.0), round), own), grain(mod(i + vec2(1.0, 1.0), round), own), f.x), f.y);
}
// Strokes of a broad brush: each has a length, a place and a tone of its own, and a soft end.
float strokes(vec2 at, vec2 many, float own) {
    float column = floor(at.x * many.x), moved = grain(vec2(column, 3.0), own), row = at.y * many.y + moved, i = floor(row), f = row - i;
    float here = grain(vec2(column, mod(i, many.y)), own + 1.0), next = grain(vec2(column, mod(i + 1.0, many.y)), own + 1.0);
    float side = abs(fract(at.x * many.x) - 0.5) * 2.0;
    return mix(here, next, smoothstep(0.82, 1.0, f)) - 0.18 * smoothstep(0.72, 1.0, side);
}
void main() {
    vec2 p = v_Place;
    vec2 bent = p + vec2(0.012 * (noise(p * vec2(6.0, 9.0), vec2(6.0, 9.0), 5.0) - 0.5), 0.0);
    float rock = 0.38 * strokes(bent, vec2(22.0, 9.0), 1.0) + 0.20 * strokes(bent, vec2(58.0, 17.0), 4.0) + 0.30 * noise(p * vec2(44.0, 14.0), vec2(44.0, 14.0), 7.0) + 0.12 * noise(p * vec2(24.0, 70.0), vec2(24.0, 70.0), 8.0) + 0.05;
    vec2 flat_ = vec2(p.y, p.x) + vec2(0.01 * (noise(p * 8.0, vec2(8.0), 9.0) - 0.5), 0.0);
    float floor_ = 0.34 * noise(p * vec2(9.0, 13.0), vec2(9.0, 13.0), 11.0) + 0.14 * strokes(flat_, vec2(60.0, 17.0), 12.0) + 0.28 * noise(p * vec2(26.0, 38.0), vec2(26.0, 38.0), 14.0) + 0.24 * noise(p * vec2(80.0, 110.0), vec2(80.0, 110.0), 15.0);
    float cloud = 0.0, much = 0.52, many = 4.0;
    for (int i = 0; i < 5; i++) { cloud += much * noise(p * many, vec2(many), 20.0 + float(i)); much *= 0.5; many *= 2.0; }
    gl_FragColor = vec4(rock, floor_, clamp(1.35 * cloud - 0.18, 0.0, 1.0), grain(floor(p * 64.0), 33.0));
})";

constexpr char kPainterVertex[] = R"(precision highp float;
uniform mat4 gm_Matrices[5];
attribute vec3 in_Position;
attribute vec4 in_Colour;
attribute vec2 in_TextureCoord;
varying vec2 v_Place;
void main() {
    gl_Position = gm_Matrices[4] * vec4(in_Position, 1.0);
    v_Place = in_TextureCoord;
})";

// --- The body --------------------------------------------------------------------------------------------------------

constexpr int kShores = 4;
constexpr double kDeep[] = {0, TheDeep::kFirst, 1100, 1700, 2400, 3300};
constexpr double kPatternOfRock = 190, kPatternOfFloor = 260;

using Tone = Colour;
Tone mixed(const Tone& a, const Tone& b, double part) { return a * static_cast<float>(1 - part) + b * static_cast<float>(part); }
Tone times(const Tone& a, double much) { return a * static_cast<float>(much); }
Tone both(const Tone& a, const Tone& b) { return {a.red * b.red, a.green * b.green, a.blue * b.blue}; }
float number(double value) { return static_cast<float>(value); }
uint32_t packed(const Tone& tone, double last) {
    const auto byte = [](double part) { return static_cast<uint32_t>(std::lrint(255 * std::clamp(part, 0.0, 1.0))); };
    return byte(last) << 24 | byte(static_cast<double>(tone.blue)) << 16 | byte(static_cast<double>(tone.green)) << 8 | byte(static_cast<double>(tone.red));
}

// From brown to white, and from straw to a pale green
constexpr Tone kWalls[] = {{0.50f, 0.38f, 0.31f}, {0.62f, 0.51f, 0.46f}, {0.68f, 0.64f, 0.62f}, {0.78f, 0.78f, 0.77f}, {0.86f, 0.89f, 0.89f}};
constexpr Tone kFloors[] = {{0.70f, 0.60f, 0.37f}, {0.63f, 0.69f, 0.44f}, {0.62f, 0.76f, 0.58f}, {0.66f, 0.82f, 0.72f}};
constexpr Tone kPale{0.80f, 0.87f, 0.88f};

struct Spot { double x, y, z; };

class Maker {
public:
    std::vector<Corner> corners;
    uint32_t count() const { return static_cast<uint32_t>(corners.size() / 4); }
    void add(const Spot& at, const Tone& tone, double pattern, double u = 0, double v = 0) { corners.push_back({number(at.x), number(at.y), number(at.z), packed(tone, pattern), number(u), number(v)}); }
    void face(const Spot& a, const Spot& b, const Spot& c, const Spot& d, const Tone& tone) { for (const Spot* const at : {&a, &b, &c, &d}) add(*at, tone, 0); }
};

// The line of a shore's edge, smoother the deeper it is
double even_coast(double x, double wide) {
    double sum = 0;
    for (int i = -4; i <= 4; i++) sum += rim::coast(x + wide * i / 4);
    return sum / 9;
}
struct Ring { double wide, out, sways, long_, begins; };
constexpr Ring kRings[] = {{0, 0, 0, 1, 0}, {70, 82, 26, 420, 0.9}, {160, 122, 22, 560, 2.1}, {240, 148, 20, 700, 4.0}, {320, 168, 18, 860, 5.2}};
constexpr double kLeans = 14;  // so much further out is the foot of a wall than its edge

// Everything about one column of the land: where each shore ends, and how much further south one has to go there for each pixel away from the edge.
struct Column {
    double edge[kShores + 1], steep[kShores + 1];
    explicit Column(double x) {
        for (int i = 0; i <= kShores; i++) {
            const Ring& ring = kRings[i];
            const double wide = std::max(ring.wide, 8.0), slope = (even_coast(x + 20, wide) - even_coast(x - 20, wide)) / 40, at = x - rim::kNose.x;
            steep[i] = std::sqrt(1 + std::min(slope * slope, 9.0));
            if (!i) { edge[i] = rim::coast(x); continue; }
            // Before the nose all of them are narrow, so that one sees past them down to the water. To both sides they get wider.
            const double free = smooth(40, 420, std::fabs(at)), out = ring.out * (1 + 0.55 * free) + free * ring.sways * (std::sin(at / ring.long_ * 2.3 + ring.begins) + 0.25 * std::sin(at / ring.long_ * 5.9 + 2 * ring.begins)) + 4 * std::sin(at / 31 + ring.begins);
            edge[i] = std::max(even_coast(x, ring.wide) + out * steep[i], edge[i - 1] + (kLeans + 9) * steep[i]);
        }
    }
    double foot(int shore) const { return edge[shore - 1] + kLeans * steep[shore - 1]; }
};

// So much of the white that the river has left is there
double stained(double x, double wide) {
    const double at = (x - rim::kMouth.x - 5 * std::sin(x / 9)) / wide;
    return std::exp(-at * at);
}

// Stone stands in upright columns, and each has a tone and a place of its own. Where the sea stood for a while, all of them are cut at one height.
void add_wall(Maker& to, int shore, double left, double right) {
    constexpr double kSizes[] = {1, 1.7, 2.6, 3.8};
    const double size = kSizes[shore], top = -kDeep[shore], bottom = -kDeep[shore + 1], deep = static_cast<double>(shore) / kShores;
    // The same cuts all the way round
    std::vector<double> cuts{top};
    if (!shore) cuts.push_back(-24);  // earth over the rock
    for (double z = top - (shore ? 40 : 90) * size; z > bottom + 60 * size; z -= size * (44 + 50 * hash(z, shore, 71))) cuts.push_back(z);
    cuts.push_back(bottom - 6);
    struct Row { double z; size_t part; bool is_first; };
    std::vector<Row> rows;
    for (size_t part = 0; part + 1 < cuts.size(); part++) {
        const int steps = std::max(2, static_cast<int>(std::ceil((cuts[part] - cuts[part + 1]) / (42 * size))) + 1);
        for (int i = 0; i < steps; i++) rows.push_back({lerp(cuts[part], cuts[part + 1], static_cast<double>(i) / (steps - 1)), part, i == 0});
    }
    struct Line { double x, groove; Column at; double block; std::vector<double> out; };
    const auto stands_out = [&](double x, double block, size_t part, double z) {
        const double down = (top - z) / (top - bottom);
        size_t from = part;  // A column goes on through some of the cuts, so each breaks at heights of its own.
        while (from > (shore ? 0u : 1u) && hash(block, static_cast<double>(from), shore + 30) < 0.62) from--;
        const double row = static_cast<double>(from);
        if (!shore && !part) return 2.5 + 1.5 * hash(block, 3, 11);  // Earth and roots hang over the rock.
        double out = kLeans * down + 9 * size * (noise(x / (70 * size), shore * 9 + 0.5, 31) - 0.5) + 6.5 * size * (hash(block, row, shore + 40) - 0.35) + 3 * size * (noise(static_cast<double>(part) * 0.7, shore, 77) - 0.5);
        if (hash(block, row, shore + 60) > 0.9) out -= 6 * size;  // This piece has fallen.
        return std::max(out * smooth(0, 60 * size, top - z) - 3 * smooth(0, 8, top - z), -9.0);
    };
    const auto line_at = [&](double x, double block, double groove) {
        Line line{x, groove, Column(x), block, {}};
        for (const Row& row : rows) line.out.push_back(stands_out(x, block, row.part, row.z) - groove * 3.4 * std::min(size, 2.0) * smooth(0, 12, top - row.z));
        return line;
    };
    std::vector<Line> lines;
    const double wide_ = 19 * size;
    for (double i = std::floor(left / wide_); i * wide_ < right; i++) {
        const auto begins = [&](double n) { return (n + 0.62 * hash(n, shore, 5)) * wide_; };
        const double a = begins(i), b = begins(i + 1), soft = std::min(1.6 * size, 0.2 * (b - a));
        lines.push_back(line_at(a, i, 1));
        lines.push_back(line_at(a + soft, i, 0));
        if (b - a > 15 * size) lines.push_back(line_at((a + b) / 2, i, 0));
        lines.push_back(line_at(b - soft, i, 0));
        if ((i + 1) * wide_ >= right) lines.push_back(line_at(b, i + 1, 1));
    }
    double along = 0;
    for (size_t i = 0; i + 1 < lines.size(); i++) {
        const Line &a = lines[i], &b = lines[i + 1];
        const double far = (b.x - a.x) * (a.at.steep[shore] + b.at.steep[shore]) / 2, block = a.block;
        for (size_t r = 0; r + 1 < rows.size(); r++) {
            const auto spot = [&](const Line& line, size_t row) { return Spot{line.x, line.at.edge[shore] + line.out[row] * line.at.steep[shore], rows[row].z}; };
            const Spot p[] = {spot(a, r), spot(b, r), spot(b, r + 1), spot(a, r + 1)};
            const double ax = p[1].x - p[3].x, ay = p[1].y - p[3].y, az = p[1].z - p[3].z, bx = p[2].x - p[0].x, by = p[2].y - p[0].y, bz = p[2].z - p[0].z;
            double nx = ay * bz - az * by, ny = az * bx - ax * bz, nz = ax * by - ay * bx;
            const double n = std::max(std::sqrt(nx * nx + ny * ny + nz * nz), 1e-9);
            nx /= n, ny /= n, nz /= n;
            const bool is_ledge = rows[r + 1].is_first;
            const bool is_below = is_ledge && a.out[r + 1] + b.out[r + 1] <= a.out[r] + b.out[r];  // of what stands out above it
            // The west side of the hole lies in the sun and throws some of it back.
            double light = 0.80 + 0.30 * std::max(0.0, -0.80 * nx + 0.60 * ny) - 0.22 * std::max(0.0, nx) + 0.20 * std::max(0.0, nz);
            light = lerp(light, 1, 0.55 * deep);
            const double own = 0.84 + 0.30 * hash(block, 1, shore + 90) + 0.10 * (hash(block, static_cast<double>(rows[r].part), shore + 91) - 0.5);
            const bool is_earth = !shore && !rows[r].part && !is_ledge;
            const auto corner = [&](const Spot& at, const Line& line, size_t row, double u) {
                const double down = (top - at.z) / (top - bottom);
                Tone tone = mixed(kWalls[shore], kWalls[shore + 1], 0.75 * down);
                tone = both(tone, mixed({1, 1, 1}, {1.10f, 0.97f, 0.93f}, hash(block, 2, shore + 92)));
                tone = mixed(tone, {0.88f, 0.87f, 0.80f}, 0.75 * stained(at.x, 17 + 10 * down) * (0.5 + 0.5 * hash(block, 4)));
                if (is_ledge && !is_below) tone = mixed(tone, kFloors[std::min(shore, kShores - 1)], 0.55);
                double shade = (is_below ? 0.45 : light) * own * (1 - 0.30 * line.groove * (1 - 0.6 * deep));
                if (!is_ledge && row > 0 && rows[row].is_first) shade *= 1 - 0.20 * smooth(0, 5 * size, line.out[row - 1] - line.out[row]);
                if (is_earth) tone = mixed({0.47f, 0.31f, 0.20f}, {0.30f, 0.20f, 0.15f}, smooth(0, -20, at.z)), shade = 0.9 + 0.2 * hash(block, 7);
                if (!shore && !is_earth) shade *= lerp(0.62, 1, smooth(-22, -90, at.z));  // in the shade of what hangs over
                to.add(at, times(tone, shade), (is_ledge ? 0.5 + 0.5 * 0.4 : 0.5 * (is_earth ? 0.5 : lerp(0.42, 0.22, deep))), u / (kPatternOfRock * size) + 0.37 * hash(block, 8), at.z / (kPatternOfRock * size));
            };
            corner(p[0], a, r, along), corner(p[1], b, r, along + far), corner(p[2], b, r + 1, along + far), corner(p[3], a, r + 1, along);
        }
        along += far;
    }
}

void add_floor(Maker& to, int shore, double left, double right) {
    const double size = 1 + 0.8 * (shore - 1), step = 9 * size, z = -kDeep[shore], deep = static_cast<double>(shore - 1) / (kShores - 1);
    constexpr double kParts[] = {0, 0.10, 0.26, 0.45, 0.65, 0.84, 1};
    const double line = 3.2 * size;  // pale, where the ground ends
    const auto tone_at = [&](double x, double y, double from, double end, double edge) {
        const double much = noise(x / (70 * size), y / (34 * size), shore + 12), own = noise(x / (23 * size), y / (15 * size), shore + 15);
        Tone tone = mixed(kFloors[shore - 1], shore < kShores ? kFloors[shore] : kPale, 0.55 * smooth(0.35, 0.75, much));
        tone = times(tone, 0.93 + 0.14 * own);
        tone = times(tone, lerp(lerp(0.70, 0.9, deep), 1, smooth(0, 20 * size, y - from)));
        // The bed of the river, and the basin into which it fell
        const double basin = length((x - rim::kMouth.x) / (30 * size), (y - from - 22 * size) / (19 * size)), runs = std::fabs(x - rim::kMouth.x - 5 * std::sin(y / 11)) / (6 * size);
        tone = mixed(tone, {0.84f, 0.83f, 0.75f}, 0.75 * std::max(smooth(1.15, 0.9, basin), smooth(1.4, 0.8, runs)));
        if (basin < 0.8) tone = times(tone, 0.86);
        (void)end;
        return mixed(tone, {0.90f, 0.86f, 0.74f}, 0.62 * edge);
    };
    const auto row = [&](double x) {
        const Column at(x);
        struct Row { double x, from, end; };
        return Row{x, at.foot(shore) - 26 * size, at.edge[shore]};
    };
    auto a = row(std::floor(left / step) * step);
    while (a.x < right) {
        const auto b = row(a.x + step);
        const auto put = [&](const decltype(a)& of, double part, double edge) {
            const double y = part > 1 ? of.end + 1.5 : lerp(of.from, of.end - line, part);
            to.add({of.x, y, z}, tone_at(of.x, y, of.from + 26 * size, of.end, edge), 0.5 + 0.5 * lerp(0.55, 0.3, deep), of.x / (kPatternOfFloor * size), y / (kPatternOfFloor * size));
        };
        for (size_t i = 0; i + 1 < std::size(kParts); i++) put(a, kParts[i], 0), put(b, kParts[i], 0), put(b, kParts[i + 1], 0), put(a, kParts[i + 1], 0);
        put(a, 1, 1), put(b, 1, 1), put(b, 2, 1), put(a, 2, 1);
        a = b;
    }
}

// Turf that hangs over the edge of the ground: a closed band that follows it, and tufts of it
void add_turf(Maker& to, double left, double right) {
    const auto tone_at = [](double x) { return mixed({0.80f, 0.64f, 0.34f}, {0.60f, 0.56f, 0.29f}, noise(x / 40, 1.5, 6)); };
    const auto hangs = [](double x) { return 2.5 + 4 * noise(x / 15, 0.5, 4); };
    const auto spot = [](double x, double out, double z) { return Spot{x, rim::coast(x) + out, z}; };
    for (double x = std::floor(left / 4) * 4; x < right; x += 4) {
        const double b = x + 4;
        const auto corner = [&](double at, double out, double z, double light) { to.add(spot(at, out, z), times(tone_at(at), light), 0.5 + 0.5 * 0.5, at / 60, out / 60); };
        corner(x, -1.6, 0, 1.05), corner(b, -1.6, 0, 1.05), corner(b, 2.2, -0.5, 1), corner(x, 2.2, -0.5, 1);
        corner(x, 2.2, -0.5, 1), corner(b, 2.2, -0.5, 1), corner(b, 3.4, -hangs(b), 0.66), corner(x, 3.4, -hangs(x), 0.66);
    }
    for (double x = std::floor(left / 2.1) * 2.1; x < right; x += 2.1) {
        const double wide = 1 + 1.3 * hash(x, 1), long_ = hangs(x) + 1 + 9 * hash(x, 2) * hash(x, 3), sways = 3 * (hash(x, 6) - 0.5), light = 0.8 + 0.35 * hash(x, 5);
        const Spot tip = spot(x + sways, 4.2 + 1.5 * hash(x, 4), -long_);
        const Tone tone = times(tone_at(x), light);
        to.add(spot(x - wide, 2.3, -0.6), times(tone, 1.1), 0), to.add(spot(x + wide, 2.3, -0.6), times(tone, 1.1), 0), to.add(tip, times(tone, 0.6), 0), to.add(tip, times(tone, 0.6), 0);
    }
}

// --- What people have built --------------------------------------------------------------------------------------------

constexpr double kSmall = 0.6;  // All of it is smaller than it would be up here, so the shore seems to lie still deeper.

struct Builder {
    Maker& to;
    double deep;  // from 0 to 1. Further down everything is paler
    Tone seen(const Tone& tone, double light) const { return mixed(times(tone, light), kPale, 0.16 + 0.42 * deep); }
    void face(const Spot& a, const Spot& b, const Spot& c, const Spot& d, const Tone& tone, double light) const { to.face(a, b, c, d, seen(tone, light)); }
    void box(double left, double up, double right, double down, double low, double top, const Tone& tone) const {
        face({right, up, top}, {right, down, top}, {right, down, low}, {right, up, low}, tone, 0.58);
        face({left, up, top}, {left, down, top}, {left, down, low}, {left, up, low}, tone, 0.80);
        face({left, down, top}, {right, down, top}, {right, down, low}, {left, down, low}, tone, 0.68);
        face({left, up, top}, {right, up, top}, {right, down, top}, {left, down, top}, tone, 1.05);
    }
    void house(double x, double y, double z, double size, double own) const {
        constexpr Tone kRoofs[] = {{0.86f, 0.43f, 0.26f}, {0.84f, 0.60f, 0.27f}, {0.45f, 0.55f, 0.36f}};
        const Tone roof = times(kRoofs[static_cast<int>(own * 2.99)], 0.9 + 0.2 * hash(own, 1));
        const bool is_turned = hash(own, 2) < 0.4;
        const double wide = (is_turned ? 13 : 20) * size, deep_ = (is_turned ? 18 : 12) * size, wall = 12 * size, high = 24 * size, out = 4 * size, ridge = (is_turned ? 0 : 14) * size, along = (is_turned ? 12 : 0) * size;
        for (const double soft : {1.25, 1.0}) face({x - wide * soft, y - 4 * size, z + 0.3}, {x + wide * soft, y - 4 * size, z + 0.3}, {x + wide * soft, y + deep_ * soft + 8 * size, z + 0.3}, {x - wide * soft, y + deep_ * soft + 8 * size, z + 0.3}, {0.36f, 0.31f, 0.24f}, soft > 1 ? 1.35 : 1);
        box(x - wide, y - deep_, x + wide, y + deep_, z, z + wall, {0.50f, 0.40f, 0.32f});
        box(x - 4 * size, y + deep_, x + 4 * size, y + deep_ + 0.8 * size, z, z + 9 * size, {0.22f, 0.16f, 0.13f});
        const Spot a{x - wide - out, y - deep_ - out, z + wall}, b{x + wide + out, y - deep_ - out, z + wall}, c{x + wide + out, y + deep_ + out, z + wall}, d{x - wide - out, y + deep_ + out, z + wall};
        const Spot e{x - ridge, y - along, z + high}, f{x + ridge, y + along, z + high};
        if (is_turned) face(a, b, e, e, roof, 0.95), face(d, c, f, f, roof, 0.84), face(a, e, f, d, roof, 1.14), face(b, e, f, c, roof, 0.74);
        else face(a, b, f, e, roof, 1.06), face(d, c, f, e, roof, 0.84), face(a, e, e, d, roof, 1.14), face(b, f, f, c, roof, 0.72);
        box(x + 7 * size, y - 3 * size, x + 11 * size, y + size, z + wall, z + high + 5 * size, {0.45f, 0.40f, 0.37f});
    }
    void tree(double x, double y, double z, double size, double own) const {
        const Tone leaves = mixed({0.38f, 0.44f, 0.24f}, {0.62f, 0.52f, 0.26f}, own * own);
        constexpr int kSides = 6;
        const auto at = [&](int i, double wide, double high) { const double a = kTau * i / kSides + own * 3; return Spot{x + wide * std::cos(a), y + wide * std::sin(a), z + high}; };
        for (int i = 0; i < kSides; i++) {
            const double light = 0.86 - 0.24 * std::cos(kTau * (i + 0.5) / kSides + own * 3) + 0.05 * (i % 2);
            face(at(i, 4.5 * size, 9 * size), at(i + 1, 4.5 * size, 9 * size), at(i + 1, 7 * size, 3 * size), at(i, 7 * size, 3 * size), leaves, 0.82 * light);
            if (i % 2 == 0) face({x, y, z + 11 * size}, at(i, 4.5 * size, 9 * size), at(i + 1, 4.5 * size, 9 * size), at(i + 2, 4.5 * size, 9 * size), leaves, 1.1 * light);
        }
    }
    void stone(double x, double y, double z, double size, double own) const {
        constexpr int kSides = 5;
        const Tone tone = times(mixed(kWalls[0], kWalls[1], own), 1.0);
        const auto at = [&](int i, double wide, double high) { const double a = kTau * (i % kSides) / kSides + own * 7, far = wide * (0.75 + 0.5 * hash(own, i % kSides)); return Spot{x + far * std::cos(a), y + 0.8 * far * std::sin(a), z + high}; };
        for (int i = 0; i < kSides; i++) {
            const double light = 0.84 - 0.26 * std::cos(kTau * (i + 0.5) / kSides + own * 7);
            face(at(i, 0.62 * size, 0.8 * size), at(i + 1, 0.62 * size, 0.8 * size), at(i + 1, size, 0), at(i, size, 0), tone, light);
            face({x, y, z + 0.9 * size}, at(i, 0.62 * size, 0.8 * size), at(i + 1, 0.62 * size, 0.8 * size), at(i + 1, 0.62 * size, 0.8 * size), tone, 1.25 + 0.08 * (i % 2));
        }
    }
    void boat(double x, double y, double z, double turn, double size) const {
        constexpr int kParts = 8;
        const double c = std::cos(turn), s = std::sin(turn);
        const auto rim = [&](double t, double side, double wide, double up) {
            const double far = (t - 0.5) * 50 * size, half = size * wide * std::pow(std::max(0.0, 1 - std::pow(std::fabs(2 * t - 1), 2.4)), 0.8);
            return Spot{x + c * far + s * side * half, y + s * far - c * side * half, z + up * size};
        };
        const Tone hull{0.80f, 0.36f, 0.20f}, dark{0.30f, 0.22f, 0.18f}, wood{0.72f, 0.55f, 0.35f};
        for (const double side : {1.0, -1.0}) for (int i = 0; i < kParts; i++) {
            const double a = static_cast<double>(i) / kParts, b = static_cast<double>(i + 1) / kParts;
            face(rim(a, side, 12, 9), rim(b, side, 12, 9), rim(b, side, 9, 0), rim(a, side, 9, 0), dark, 0.9);
        }
        for (int i = 0; i < kParts; i++) {
            const double a = static_cast<double>(i) / kParts, b = static_cast<double>(i + 1) / kParts;
            face(rim(a, -1, 12, 9), rim(b, -1, 12, 9), rim(b, 1, 12, 9), rim(a, 1, 12, 9), hull, 1.15);
            face(rim(a, -1, 8.5, 9.3), rim(b, -1, 8.5, 9.3), rim(b, 1, 8.5, 9.3), rim(a, 1, 8.5, 9.3), dark, 1);
        }
        for (const double t : {0.33, 0.60}) face(rim(t, -1, 10, 9.6), rim(t + 0.1, -1, 10, 9.6), rim(t + 0.1, 1, 10, 9.6), rim(t, 1, 10, 9.6), wood, 1.1);
    }
    void rope(const Spot& from, const Spot& to_, double hangs) const {
        for (int i = 0; i < 6; i++) {
            const auto at = [&](int n, double more) { const double t = n / 6.0; return Spot{lerp(from.x, to_.x, t) + more, lerp(from.y, to_.y, t) + more, lerp(from.z, to_.z, t) - 4 * hangs * t * (1 - t)}; };
            face(at(i, 0), at(i + 1, 0), at(i + 1, 1.3), at(i, 1.3), {0.88f, 0.78f, 0.58f}, 1);
        }
    }
};

// A landing stage for a lake that is gone. Its first posts stand on the shore, the others end in the air.
constexpr double kStage = rim::kNose.x - 42;
void add_harbour(const Builder& build) {
    const Column at(kStage);
    const double z = -kDeep[1], top = z + 11, wide = 6.5, from = at.edge[1] - 30, end = at.edge[1] + 34, arm = at.edge[1] + 20;
    const Tone wood{0.74f, 0.57f, 0.37f}, dark{0.34f, 0.25f, 0.19f};
    for (double y = from + 3; y < end; y += 12) for (const double side : {-1.0, 1.0}) {
        const double x = kStage + side * (wide - 1);
        build.box(x - 1, y - 1, x + 1, y + 1, y < at.edge[1] ? z : z - 26 - 16 * hash(y, side), top + 4, dark);
    }
    for (int i = 0; from + 3.2 * i < end; i++) {
        if (i == 13 || i == 17) continue;  // Two boards are gone.
        const double y = from + 3.2 * i;
        build.box(kStage - wide, y, kStage + wide, y + 2.5, top - 1, top, times(wood, 0.88 + 0.24 * hash(i, 3)));
    }
    for (int i = 0; i < 13; i++) {
        const double x = kStage - 24 - 3.2 * i + 18;
        build.box(x, arm, x + 2.5, arm + 9, top - 1, top, times(wood, 0.88 + 0.24 * hash(i, 4)));
    }
    build.boat(kStage + 27, at.edge[1] - 15, z, 1.9, kSmall), build.boat(kStage - 26, at.edge[1] - 13, z, 0.35, kSmall);
    // The third one hangs on two ropes, where the water would carry it.
    build.boat(kStage + 22, end - 7, z - 16, 1.35, kSmall);
    build.rope({kStage + wide, end - 18, top + 3}, {kStage + 20, end - 18, z - 11}, 3), build.rope({kStage + wide, end - 2, top + 3}, {kStage + 24, end + 5, z - 11}, 3);
}

// What has broken off beside the nose lies below: stones, and a piece of the meadow that still has its fence
void add_fallen(const Builder& build) {
    const double x = rim::kNose.x + 108, z = -kDeep[1], foot = Column(x).foot(1);
    for (int i = 0; i < 24; i++) {
        const double at = x - 46 + 92 * hash(i, 21), y = Column(at).foot(1) + 2 + 24 * hash(i, 22) * hash(i, 28);
        build.stone(at, y, z, 4 + 11 * hash(i, 23) * hash(i, 24), hash(i, 27));
    }
    const double left = x + 4, right = x + 62, top = foot + 18, bottom = foot + 46;
    const auto lies = [&](double across, double down) { return Spot{lerp(left, right, across) + 8 * down, lerp(top, bottom, down) + 7 * across, z + 13 - 9 * down + 3 * across}; };
    const Tone grass{0.70f, 0.58f, 0.32f}, earth{0.40f, 0.27f, 0.19f}, wood{0.42f, 0.32f, 0.24f};
    constexpr int kCuts = 9;
    for (int i = 0; i < kCuts; i++) {
        const auto cut = [](int n, int side) { const double end = std::fabs(2.0 * n / kCuts - 1); return 0.14 * hash(n, side, 31) + 0.30 * end * end * end; };
        const double a = static_cast<double>(i) / kCuts, b = static_cast<double>(i + 1) / kCuts;
        const Spot p[] = {lies(a, cut(i, 1)), lies(b, cut(i + 1, 1)), lies(b, 1 - cut(i + 1, 2)), lies(a, 1 - cut(i, 2))};
        build.face(p[0], p[1], p[2], p[3], grass, 0.96 + 0.16 * hash(i, 33));
        build.face(p[3], p[2], {p[2].x, p[2].y, p[2].z - 6}, {p[3].x, p[3].y, p[3].z - 6}, earth, 0.9);
    }
    for (int i = 0; i < 6; i++) {
        const Spot at = lies(0.06 + 0.165 * i, 0.42 + 0.05 * std::sin(2.1 * i));
        build.box(at.x - 1.3, at.y - 1.3, at.x + 1.3, at.y + 1.3, at.z, at.z + 9, wood);
        if (i == 5 || i == 2) continue;
        const Spot next = lies(0.06 + 0.165 * (i + 1), 0.42 + 0.05 * std::sin(2.1 * (i + 1)));
        build.face({at.x, at.y - 0.9, at.z + 7}, {next.x, next.y - 0.9, next.z + 7}, {next.x, next.y + 0.9, next.z + 7}, {at.x, at.y + 0.9, at.z + 7}, wood, 1.2);
    }
}

// The third shore is made of single pillars. From up here one sees only their green tops, and how they get lost in the haze below.
void add_pillar(Maker& to, double x, double y, double top, double wide, double own) {
    constexpr int kSides = 9;
    const double bottom = top - 420;
    const auto at = [&](int i, double part) {
        const double a = kTau * (i % kSides) / kSides, far = wide * (0.82 + 0.36 * hash(own * 9, i % kSides)) * (1 + 0.5 * part * part);
        return Spot{x + far * std::cos(a), y + far * std::sin(a), lerp(top, bottom, part)};
    };
    constexpr double kCuts[] = {0, 0.12, 0.3, 0.55, 1};
    const auto put = [&](const Spot& p, const Tone& tone) { to.add(p, tone, 0.5 * 0.25, (p.x + 0.7 * p.y) / 700, (top - p.z) / (top - bottom)); };
    for (int i = 0; i < kSides; i++) {
        const double light = 0.90 - 0.14 * std::cos(kTau * (i + 0.5) / kSides) + 0.08 * hash(i, own * 5);
        for (size_t n = 0; n + 1 < std::size(kCuts); n++) {
            const Tone tone = times(kWalls[3], light * (0.94 + 0.12 * hash(i, static_cast<double>(n), 8)));
            put(at(i, kCuts[n]), tone), put(at(i + 1, kCuts[n]), tone), put(at(i + 1, kCuts[n + 1]), tone), put(at(i, kCuts[n + 1]), tone);
        }
        const auto green = [&](const Spot& p, double much) { to.add(p, times(kFloors[2], much), 0.5 + 0.5 * 0.2, p.x / 500, 0); };
        green({x, y, top + 6}, 1.02), green(at(i, 0), 0.92), green(at(i + 1, 0), 0.92), green(at(i + 1, 0), 0.92);
    }
    const Builder build{to, 0.55};
    for (int i = 0; i < 5; i++) build.tree(x + wide * 0.62 * std::cos(i * 2.4 + own * 6), y + wide * 0.62 * std::sin(i * 2.4 + own * 6), top, 1.4 + 0.8 * hash(own, i), hash(i, own));
}

}  // namespace

// --- Making it -------------------------------------------------------------------------------------------------------

void TheDeep::open(Graphics& graphics, const Size& canvas, double fine) {
    close();
    graphics_ = &graphics, size_ = canvas;
    if (rock_ < 0) {
        painter_ = graphics.add_shader("Deep, its patterns", kPainterVertex, kPainter);
        rock_ = graphics.add_shader("Deep, rock", kVertex, kRock), water_ = graphics.add_shader("Deep, water", kVertex, kWater), mist_ = graphics.add_shader("Deep, mist", kVertex, kMist);
    }
    canvas_ = graphics.add_surface(canvas.width, canvas.height);
    graphics.set_detail(canvas_, {number(fine), number(fine)});
    graphics.add_depth(canvas_);
    make_page();
    if (!mesh_) make_body();
}

void TheDeep::close() {
    if (!graphics_) return;
    for (int* const one : {&canvas_, &page_}) if (*one) graphics_->remove_texture(*one), *one = 0;
    if (mesh_) graphics_->remove_block(mesh_), mesh_ = 0;
    graphics_ = nullptr;
}

void TheDeep::make_page() {
    constexpr int kPage = 1024;
    Graphics& g = *graphics_;
    const Graphics::Settings before = g.settings();
    page_ = g.add_surface(kPage, kPage);
    g.set_target(page_);
    g.set_view(0, 0, kPage, kPage, {0, 0, kPage, kPage});
    g.set_blending(false);
    g.set_shader(painter_);
    Vertex* const corner = g.quads(1, g.plain().texture);
    corner[0] = {0, 0, 0xffffffff, 0, 0}, corner[1] = {kPage, 0, 0xffffffff, 1, 0}, corner[2] = {kPage, kPage, 0xffffffff, 1, 1}, corner[3] = {0, kPage, 0xffffffff, 0, 1};
    g.set_shader(-1);
    g.reset_target();
    g.set_settings(before);
    g.add_smaller(page_);
}

void TheDeep::make_body() {
    Maker to;
    ground_.clear(), body_.clear(), smokes_.clear();
    const auto piece = [&](uint32_t first) {
        Piece all;
        all.first = first, all.count = to.count() - first, all.low = 1e9, all.high = -1e9;
        all.part = {1e9f, 1e9f, -1e9f, -1e9f};
        for (size_t i = 4 * static_cast<size_t>(first); i < to.corners.size(); i++) {
            const Corner& at = to.corners[i];
            all.part = {std::min(all.part.left, at.x), std::min(all.part.top, at.y), std::max(all.part.right, at.x), std::max(all.part.bottom, at.y)};
            all.low = std::min(all.low, static_cast<double>(at.z)), all.high = std::max(all.high, static_cast<double>(at.z));
        }
        return all;
    };
    // So far to both sides one can see at each depth, wherever she walks. The nearest comes first and hides most of the rest.
    const double west = rim::kGate.x - 120, east = rim::kMouth.x + 220;
    const auto reach = [](double deep) { return 560 + 0.95 * deep; };
    for (double x = west - 560; x < east + 560; x += 400) {
        const uint32_t first = to.count();
        for (double at = x; at < x + 400; at += 5) {
            const auto edge = [](double of) { return rim::coast(of) - 1.2; };
            to.face({at, edge(at) - 2600, 0}, {at + 5, edge(at + 5) - 2600, 0}, {at + 5, edge(at + 5), 0}, {at, edge(at), 0}, {});
        }
        ground_.push_back(piece(first));
    }
    for (int shore = 0; shore < kShores; shore++) {
        const double far = reach(kDeep[shore + 1]), wide = 320 + 260 * shore, above = reach(kDeep[shore]);
        for (double x = west - far; x < east + far; x += wide) {
            uint32_t first = to.count();
            if (!shore && x + wide > west - above && x < east + above) add_turf(to, x, x + wide);
            add_wall(to, shore, x, x + wide);
            body_.push_back(piece(first));
            first = to.count();
            add_floor(to, shore + 1, x, x + wide);
            const double size = kSmall * (1 + 0.10 * shore), z = -kDeep[shore + 1];
            const Builder build{to, static_cast<double>(shore) / (kShores - 1)};
            if (!shore && x <= kStage && kStage < x + wide) add_harbour(build), add_fallen(build);
            for (int i = 0; i < 6; i++) {  // houses
                const double at = x + wide * (i + 0.2 + 0.6 * hash(x, i, shore)) / 6, own = hash(at, 3);
                const Column here(at);
                const double from = here.foot(shore + 1) + 22 * size, room = here.edge[shore + 1] - 20 * size - from;
                const bool is_quiet = std::fabs(at - rim::kMouth.x) < 50 * (1 + shore) || (!shore && at > kStage - 46 && at < kStage + 230);
                if (room < 0 || is_quiet || hash(at, 9) > (shore ? 0.72 : 0.62)) continue;
                const double y = from + room * (0.15 + 0.6 * hash(at, 4));
                const double large = size * (0.78 + 0.44 * hash(at, 10));
                build.house(at, y, z, large, own);
                if (hash(at, 5) < 0.7) smokes_.push_back({at + 9 * large, y - large, z + 29 * large, size});
                for (int n = 0; n < 2; n++) if (hash(at, n, 6) < 0.6) build.tree(at + (n ? 1 : -1) * (30 + 8 * hash(at, n)) * size, y + 9 * (hash(at, n, 7) - 0.5) * size, z, size * (0.8 + 0.4 * hash(at, n, 8)), hash(at, n, 9));
            }
            if (!shore) for (const auto& [beside, down, own] : {std::tuple(-58.0, -56.0, 0.1), std::tuple(-20.0, -66.0, 0.5), std::tuple(40.0, -62.0, 0.2)}) {
                const double at = kStage + beside;
                if (at < x || at >= x + wide) continue;
                const double y = Column(at).edge[1] + down + 8;
                build.house(at, y, z, size * (1.1 - 0.4 * own), own), smokes_.push_back({at + 9 * size, y - size, z + 29 * size, size});
            }
            for (int i = 0; i < static_cast<int>(wide / (shore ? 20 : 11)); i++) {  // and trees, in groups
                const double at = x + wide * hash(x, i, 20 + shore), much = noise(at / (60 + 50 * shore), shore + 0.5, 23);
                if (much < 0.52) continue;
                const Column here(at);
                const double from = here.foot(shore + 1) + 7, room = here.edge[shore + 1] - 14 - from, y = from + room * std::pow(hash(at, i, 21), 1.7);
                const bool is_quiet = std::fabs(at - rim::kMouth.x) < 34 * (1 + shore) || (!shore && at > kStage - 74 && at < kStage + 74 && y > here.edge[1] - 78) || (!shore && std::fabs(at - rim::kNose.x - 120) < 70);
                if (room > 0 && !is_quiet) build.tree(at, y, z, size * (0.7 + 0.7 * hash(at, 22)), hash(at, 24));
            }
            body_.push_back(piece(first));
        }
    }
    std::vector<Point> stand;
    const uint32_t pillars = to.count();
    for (int i = 0; i < 220 && stand.size() < 44; i++) {
        const double at = rim::kNose.x + (i % 2 ? 1 : -1) * (300 + 2700 * hash(i, 51)), down = Column(at).edge[kShores] + 50 + 620 * hash(i, 52) * hash(i, 56);
        if (length(at - rim::kNose.x, down - rim::kNose.y - 237) < 480) continue;
        if (std::any_of(stand.begin(), stand.end(), [&](const Point& other) { return length(other.x - at, other.y - down) < 190; })) continue;
        stand.push_back({at, down});
        add_pillar(to, at, down, -1750 - 750 * hash(i, 53), 34 + 40 * hash(i, 54), hash(i, 55));
    }
    pillars_ = piece(pillars);
    // The bottom. The water lies where one looks straight down from the nose.
    uint32_t first = to.count();
    const double x = rim::kNose.x + 30, y = rim::kNose.y + 257 - 20, wide = 190, high = 112, z = -kDeep[kShores + 1];
    for (const auto& [across, down] : {std::pair(-1.0, -0.4), {1.0, -0.4}, {1.0, 1.0}, {-1.0, 1.0}}) to.add({x + across * 6000, y + down * 5000, z}, {0.74f, 0.85f, 0.85f}, 1, across * 6000 / wide, down * 5000 / high);
    bottom_ = piece(first);
    for (int i = 0; i < 2; i++) {
        first = to.count();
        const int shore = i ? 3 : 1;
        const double deep = i ? -2050 : -880, far = reach(-deep), step = i ? 120 : 70, size = i ? 900 : 520;
        constexpr double kOut[] = {26, 90, 260, 700, 1500}, kThick[] = {0, 0.8, 1, 0.7, 0};
        for (double at = west - far; at < east + far; at += step) for (size_t n = 0; n + 1 < std::size(kOut); n++) {
            const auto put = [&](double column, size_t row) {
                const Column here(column);
                const double south = here.edge[shore] + kOut[row] * (i ? 1.6 : 1) * here.steep[shore];
                to.add({column, south, deep}, {0.82f, 0.88f, 0.87f}, kThick[row] * (i ? 0.55 : 0.50), column / size, south / size);
            };
            put(at, n), put(at + step, n), put(at + step, n + 1), put(at, n + 1);
        }
        veils_[i] = piece(first);
    }
    quads_ = to.count();
    mesh_ = graphics_->add_mesh(to.corners.data(), to.corners.size() / 4);
}

// --- Drawing it ------------------------------------------------------------------------------------------------------

void TheDeep::draw(const TiltedCamera& camera, const Hour& hour, double time) {
    if (!mesh_) return;
    Graphics& g = *graphics_;
    const Graphics::Settings before = g.settings();
    g.set_target(canvas_);
    g.set_view(0, 0, number(camera.width()), number(camera.height()), {0, 0, size_.width, size_.height});
    g.clear(0);
    g.clear_depth();
    draw_body(camera, hour, time);
    g.reset_target();
    g.set_settings(before);
    g.set_shader(-1);
    g.set_blending(true);
    g.set_blend_factors(2, 6, 1, 2);
    g.set_filter(true);
    Vertex* const corner = g.quads(1, canvas_);
    const float wide = number(camera.width()), high = number(camera.height());
    corner[0] = {0, 0, 0xffffffff, 0, 0}, corner[1] = {wide, 0, 0xffffffff, 1, 0}, corner[2] = {wide, high, 0xffffffff, 1, 1}, corner[3] = {0, high, 0xffffffff, 0, 1};
    g.set_settings(before);
}

void TheDeep::draw_body(const TiltedCamera& camera, const Hour& hour, double time) {
    Graphics& g = *graphics_;
    const Matrix flat_view = g.matrix(Graphics::kView), flat_projection = g.matrix(Graphics::kProjection);
    g.set_matrix(Graphics::kWorld, {});
    g.set_matrix(Graphics::kView, camera.ground());
    g.set_matrix(Graphics::kProjection, camera.projection());
    const LightThere there = light_beside_noon(hour);
    // The hole lies in its own shade, so the light there has less colour than that of the sun. Nothing in it is as light as she is.
    const auto calm = [](const Colour& own, float much, float bright) {
        const float grey = 0.3f * own.red + 0.55f * own.green + 0.15f * own.blue;
        return (own * much + Colour{grey, grey, grey} * (1 - much)) * bright;
    };
    const Colour light = calm(there.around * 0.72f + there.key * 0.28f, 0.45f, 0.64f), deep = calm(there.around * 0.86f + there.key * 0.14f, 0.18f, 0.74f);
    const auto give = [&](int shader, const char* name, const Colour& colour) {
        const float all[] = {colour.red, colour.green, colour.blue};
        g.set_uniform(g.find_uniform(shader, name), all, 3);
    };
    const auto give_one = [&](int shader, const char* name, double value) {
        const float one = number(value);
        g.set_uniform(g.find_uniform(shader, name), &one, 1);
    };
    const auto use = [&](int shader) {
        g.set_shader(shader);
        g.set_stage(g.find_sampler(shader, "Page"), page_, Graphics::kFiltered | Graphics::kRepeated);
    };
    const Matrix to = camera.to_picture();
    const auto draw = [&](const std::vector<Piece>& pieces) {
        for (const Piece& one : pieces) if (TiltedCamera::sees(to, one.part, one.low, one.high)) g.draw_mesh(mesh_, one.first, one.count, g.plain().texture);
    };
    g.set_filter(true);
    g.set_blending(false);
    g.set_depth(Graphics::kTested | Graphics::kHiding);
    use(rock_);
    give(rock_, "Light", light), give(rock_, "Deep", deep);
    // The land itself hides what lies below it, and is no part of this picture.
    g.set_colour_writes(false, false, false, false);
    draw(ground_);
    g.set_colour_writes(true, true, true, true);
    give_one(rock_, "Fades", 0);
    draw(body_);
    use(water_);
    give(water_, "Deep", deep), give_one(water_, "Time", time), give_one(water_, "Shines", 1 - 0.75 * static_cast<double>(hour.dark));
    draw({bottom_});
    g.set_blending(true);
    g.set_blend_factors(5, 6, 1, 2);
    use(rock_);
    give_one(rock_, "Fades", 1);
    draw({pillars_});
    g.set_depth(Graphics::kTested);
    use(mist_);
    give(mist_, "Deep", deep), give_one(mist_, "Time", time);
    draw({veils_[1], veils_[0]});
    g.set_shader(-1);
    g.set_matrix(Graphics::kView, flat_view);
    g.set_matrix(Graphics::kProjection, flat_projection);
    g.set_depth(0);
    draw_smoke(camera, deep, time);
}

// A thin white line from each hearth, soft at both sides, that leans the more the higher it gets
void TheDeep::draw_smoke(const TiltedCamera& camera, const Colour& light, double time) const {
    const Graphics::Plain plain = graphics_->plain();
    constexpr int kParts = 9;
    for (const Smoke& smoke : smokes_) {
        const TiltedCamera::Point foot = camera.project(smoke.x, smoke.y, smoke.z);
        if (foot.x < -20 || foot.x > camera.width() + 20 || foot.y < -10 || foot.y > camera.height() + 20) continue;
        struct Cut { double x, y, wide, much; } cuts[kParts + 1];
        for (int i = 0; i <= kParts; i++) {
            const double t = static_cast<double>(i) / kParts, sways = std::sin(5.5 * t - 1.1 * time + smoke.x) * 7 * t + 22 * t * t;
            const TiltedCamera::Point at = camera.project(smoke.x + sways * smoke.size, smoke.y, smoke.z + 130 * t * smoke.size);
            cuts[i] = {at.x, at.y, (2.4 + 6.5 * t) * smoke.size * at.size, 0.95 * smooth(0, 0.08, t) * smooth(1, 0.35, t)};
        }
        for (int i = 0; i < kParts; i++) for (const double side : {-1.0, 1.0}) {
            Vertex* const corner = graphics_->quads(1, plain.texture);
            const auto at = [&](const Cut& cut, double out) { return Vertex{number(cut.x + side * out * cut.wide), number(cut.y), packed(light * 1.15f, cut.much * (1 - out)), plain.u, plain.v}; };
            corner[0] = at(cuts[i], 0), corner[1] = at(cuts[i], 1), corner[2] = at(cuts[i + 1], 1), corner[3] = at(cuts[i + 1], 0);
        }
    }
}

}  // namespace reclaim
