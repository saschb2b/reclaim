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

constexpr char kRock[] = R"(#extension GL_OES_standard_derivatives : enable
precision highp float;
varying vec3 at;
varying vec4 colour;     // with its own shade, and how much of the pattern one sees: of the rock below a half, and of the floor above it
varying vec2 place;
uniform sampler2D Page;
uniform vec3 Light, Deep;
uniform float Fades;     // 1 for the pillars, which get lost in the haze from their tops on
uniform vec3 Eye, Sun, Warm;  // where one looks from, where a low sun stands, and its light. By day that is none, because the tones already have it
uniform float Reach;     // so deep the low sun gets
void main() {
    float lost = 0.9 * (1.0 - exp(-pow(-min(at.z, 0.0) / 1600.0, 1.5)));
    vec4 page = texture2D(Page, place);
    bool is_floor = colour.a > 0.5;
    float much = is_floor ? colour.a * 2.0 - 1.0 : colour.a * 2.0;
    float own = is_floor ? page.g : page.r;
    vec3 seen = colour.rgb * (1.0 + 1.3 * much * (own - 0.5));
    seen = mix(seen, vec3(0.86, 0.92, 0.90), lost);
    vec3 front = normalize(cross(dFdx(at), dFdy(at)));
    front *= dot(front, Eye - at) < 0.0 ? -1.0 : 1.0;
    float sunny = max(dot(front, Sun), 0.0) * smoothstep(-1.3 * Reach, -0.5 * Reach, at.z);
    gl_FragColor = vec4(seen * (mix(Light, Deep, smoothstep(0.0, 1500.0, -at.z)) + Warm * sunny), mix(1.0, 1.0 - smoothstep(0.30, 0.95, place.y), Fades));
})";

// The lake at the bottom. Each point of light is there for a moment only, and now and then the air closes over some of it.
constexpr char kWater[] = R"(precision highp float;
varying vec3 at;
varying vec4 colour;
varying vec2 place;      // from the middle of the lake, 1 for each 100
uniform sampler2D Page;
uniform vec3 Deep;
uniform float Time, Shines;
void main() {
    vec2 drift = vec2(Time * 0.0016, 0.0);
    float air = 0.65 * texture2D(Page, at.xy / 3600.0 + drift).b + 0.35 * texture2D(Page, at.xy / 1300.0 - 0.7 * drift).b;
    // Its shore has bays, and lies flat on the ground: wide, and not deep.
    vec2 e = place / vec2(6.0, 1.75);
    float far = length(e) + 0.85 * (texture2D(Page, place * vec2(0.033, 0.05) + vec2(0.37, 0.21)).b - 0.5) + 0.10 * (texture2D(Page, place * 0.19).b - 0.5);
    float sunny = smoothstep(0.35, -0.75, e.x + 0.3 * e.y);
    // White stone all around it. The water stood higher once, and has left a line for each time it rested.
    float own = texture2D(Page, place * vec2(0.30, 0.42)).g;
    vec3 pale = mix(vec3(0.90, 1.00, 1.01), vec3(1.10, 1.17, 1.15), smoothstep(0.30, 0.72, air));
    float line = smoothstep(0.30, 0.0, abs(fract(far * 9.0 + 0.5 * own) - 0.5));
    vec3 stone = vec3(1.16, 1.21, 1.18) * (0.72 + 0.56 * texture2D(Page, place * vec2(0.22, 0.34)).r) * (1.0 - 0.10 * line) * mix(0.93, 1.03, sunny);
    vec3 seen = mix(stone, pale, smoothstep(1.10, 1.60, far + 0.35 * (own - 0.5)));
    // Green where one sees the ground, and blue where one does not
    vec3 blue = mix(vec3(0.05, 0.34, 0.66), vec3(0.10, 0.53, 0.82), smoothstep(0.35, 0.85, far));
    blue = mix(blue, vec3(0.38, 0.84, 0.90), smoothstep(0.86, 0.99, far));
    blue *= 0.94 + 0.16 * texture2D(Page, place * vec2(0.10, 0.9) + 3.0 * drift).b;
    blue = mix(blue, vec3(0.62, 0.86, 0.98), 0.50 * sunny * smoothstep(0.42, 0.62, texture2D(Page, place * vec2(0.13, 0.75) - 2.0 * drift).b));
    // Sparks in uneven groups, where a breath of wind goes over the water. Each has a size and a place of its own.
    vec2 q = place * vec2(5.3, 13.0) + 0.9 * texture2D(Page, place * 0.11).br, cell = floor(q);
    vec4 one = texture2D(Page, (cell + 0.5) / 64.0), other = texture2D(Page, (cell + vec2(23.5, 41.5)) / 64.0);
    vec2 off = fract(q) - 0.5 - 0.55 * (vec2(one.a, other.a) - 0.5);
    float breath = smoothstep(0.50, 0.68, texture2D(Page, place * vec2(0.055, 0.12) + vec2(Time * 0.004, 0.3)).b);
    float turn = fract(one.a * 7.3 + Time * (0.14 + 0.2 * one.b));
    float there = smoothstep(0.0, 0.05, turn) * smoothstep(0.24, 0.10, turn) * step(mix(0.96, 0.28, sunny * breath), fract(other.a * 31.7));
    float comes = 0.6 + 0.4 * smoothstep(-0.5, 0.7, sin(Time * 0.43) + 0.5 * sin(Time * 0.27 + 2.0));
    float large = 0.45 + 0.75 * other.a * other.a;
    float spark = smoothstep(0.42, 0.05, length(off * vec2(0.8, 1.9)) / large) * there * comes * Shines * smoothstep(0.97, 0.88, far);
    seen = mix(seen, blue, smoothstep(1.015, 0.975, far));
    // The air lies over all of it, and thicker to the far shore. The water has half as much of it as the rock beside it, so it stays the strongest colour down here.
    float hazy = 0.38 + 0.20 * smoothstep(0.5, -1.0, e.y);
    seen = mix(seen, pale, clamp(hazy + 0.20 * smoothstep(0.55, 0.9, air), 0.0, 0.72)) * Deep;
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
// Broken stone: planes of many shapes, each with a tone of its own, and dark where two of them meet
float broken(vec2 p, float many, float own) {
    vec2 at = p * many, i = floor(at), f = at - i;
    float first = 9.0, second = 9.0, tone = 0.0;
    for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) {
        vec2 n = vec2(float(x), float(y)), c = mod(i + n, many), to = n + 0.1 + 0.8 * vec2(grain(c, own), grain(c, own + 1.0)) - f;
        float far = abs(to.x) + abs(to.y) * 0.8 + 0.35 * max(abs(to.x), abs(to.y));
        if (far < first) { second = first; first = far; tone = grain(c, own + 2.0) + 0.35 * (to.y - 0.6 * to.x); } else if (far < second) second = far;
    }
    return tone - 0.45 * smoothstep(0.16, 0.0, second - first);
}
void main() {
    vec2 p = v_Place;
    vec2 bent = p + 0.016 * vec2(noise(p * 12.0, vec2(12.0), 5.0) - 0.5, noise(p * 12.0, vec2(12.0), 6.0) - 0.5);
    float rock = 0.34 * broken(bent, 13.0, 1.0) + 0.26 * broken(bent, 34.0, 4.0) + 0.28 * noise(p * vec2(30.0, 22.0), vec2(30.0, 22.0), 7.0) + 0.16 * noise(p * vec2(90.0, 60.0), vec2(90.0, 60.0), 8.0) + 0.05;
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
constexpr Tone kWalls[] = {{0.47f, 0.38f, 0.33f}, {0.66f, 0.59f, 0.54f}, {0.77f, 0.75f, 0.71f}, {0.86f, 0.88f, 0.86f}, {0.92f, 0.96f, 0.95f}};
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
constexpr double kEyeHigh = 381, kEyeSouth = 257;  // where the eye of the game is, from the middle of its picture
Point eye_of(const TiltedCamera& camera) { return {camera.x + camera.sides().left + camera.own_width() / 2, camera.y + camera.sides().top + camera.own_height() / 2 + kEyeSouth}; }
constexpr double kLineStep = 10;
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

constexpr double kSizes[] = {1, 1.45, 1.9, 2.4};  // of the stones of each wall

// What has come down from a wall lies before it: a slope of grass and stones, here and there up to a third as high as the wall.
struct Slope {
    double high, wide;
    Slope(int shore, double x, const Column& at) {
        const double size = kSizes[shore - 1], from = at.foot(shore), room = (at.edge[shore] - from) / at.steep[shore - 1];
        const double much = smooth(0.25, 0.75, 0.86 * noise(x / (130 * size), shore + 0.5, 41) + 0.14 * noise(x / (52 * size), shore + 0.5, 42));
        const double quiet = smooth(26 * size, 76 * size, std::fabs(x - rim::kMouth.x));  // The basin of the river lies open,
        const double free = shore == 1 ? smooth(70, 150, std::fabs(x - rim::kNose.x + 20)) : 1;  // and so does the harbour.
        wide = std::max(room, 0.0) * lerp(0.16, 0.28 + 0.36 * much, free) * lerp(0.3, 1, quiet);
        high = std::min((kDeep[shore] - kDeep[shore - 1]) * (0.05 + 0.29 * much) * lerp(0.15, 1, quiet), 4.2 * wide);
    }
    double at(double part) const { return high * std::pow(1 - std::clamp(part, 0.0, 1.0), 1.35); }
};

// How a wall is built, from the top: earth, rough broken rock without any order, and below it columns. That is how lava cools, from above quickly and from below slowly.
struct Wall {
    int shore;
    double size, top, high, deep;
    explicit Wall(int which) : shore(which), size(kSizes[which]), top(-kDeep[which]), high(kDeep[which + 1] - kDeep[which]), deep(static_cast<double>(which) / kShores) {}
    double rough(double x) const { return high * (0.25 + 0.20 * noise(x / (90 * size), shore + 0.5, 51) + 0.05 * (noise(x / (16 * size), shore + 0.5, 52) - 0.5)); }  // so far down it goes
    double bay(double x, double down) const {  // what stands out as a whole
        return (kLeans * down / high + 15 * size * (noise(x / (105 * size), shore * 9 + 0.5, 31) - 0.5) * smooth(0, 0.16 * high, down));
    }
    // So light is a face that looks there. The west side of the hole lies in the sun and throws some of it back.
    double light(double nx, double ny, double nz) const {
        const double all = 0.74 + 0.34 * std::max(0.0, -0.80 * nx + 0.60 * ny) - 0.26 * std::max(0.0, nx) + 0.32 * std::max(0.0, nz) - 0.20 * std::max(0.0, -nz);
        return lerp(all, 1, 0.62 * deep);
    }
    Tone tone(double x, double down, double own) const {
        const double part = std::clamp(down / high, 0.0, 1.0);
        Tone all = mixed(kWalls[shore], kWalls[shore + 1], 0.75 * part);
        all = both(all, mixed({0.95f, 1.00f, 1.05f}, {1.09f, 0.98f, 0.91f}, own));
        return mixed(all, {0.88f, 0.87f, 0.80f}, 0.75 * stained(x, 17 + 10 * part) * (0.5 + 0.5 * hash(own, 4)));
    }
};

double add_wall(Maker& to, int shore, double left, double right, double along) {  // gives back how far along the wall it has come
    const Wall wall(shore);
    const double size = wall.size;
    const int rows = static_cast<int>(std::ceil(0.36 * wall.high / (10.5 * size))), more = 5;
    struct Line {
        double x, along, rough;
        Column at;
        std::vector<Spot> spots;
    };
    const auto line_at = [&](double x, double come) {
        Line line{x, come, wall.rough(x), Column(x), {}};
        for (int r = 0; r <= rows + more; r++) {
            const bool is_rough = r <= rows;
            double down = is_rough ? line.rough * r / rows : lerp(line.rough, wall.high + 6, static_cast<double>(r - rows) / more);
            if (is_rough && r && r < rows) down += 6.5 * size * (hash(x, r, shore + 53) - 0.5);
            // Blocks of two sizes, and each has come forward or fallen out
            const double row = std::floor(down / (19 * size)), block = std::floor(x / (27 * size) + 0.5 * hash(row, shore, 54)), small = std::floor(down / (8 * size)), piece = std::floor(x / (11 * size) + 0.5 * hash(small, shore, 55));
            double rough = 9 * (hash(block, row, shore + 56) - 0.55) + 5 * (hash(piece, small, shore + 57) - 0.5) + 7 * (noise(x / (34 * size), down / (26 * size), shore + 58) - 0.5);
            if (!is_rough) rough = 0.2 * rough - 9;  // The columns stand before it.
            else rough += 4.5 * smooth(0.6, 1, static_cast<double>(r) / rows);
            const double out = wall.bay(x, down) + rough * size * smooth(0, 34 * size, down) + (shore || down > 24 ? 0 : r ? 2.0 : -2.5);
            line.spots.push_back({x, line.at.edge[shore] + std::max(out, -11 * size) * line.at.steep[shore], wall.top - down});
        }
        return line;
    };
    Line a = line_at(left, along);
    while (a.x < right) {
        // Where a piece has broken off, the line bends so fast that the wall needs narrower parts to follow the turf.
        const bool is_bitten = !shore && std::any_of(std::begin(rim::kBroken), std::end(rim::kBroken), [&](const rim::Broken& one) { return std::fabs(a.x - rim::kCorner.x - one.x) < 0.9 * one.wide; });
        const double far = (is_bitten ? 3.5 : 10.5) * size * (0.75 + 0.5 * hash(a.x, shore, 59)) / a.at.steep[shore];
        const double x = a.x + 1.4 * far > right ? right : a.x + far;
        const Line b = line_at(x, a.along + (x - a.x) * a.at.steep[shore]);
        for (int r = 0; r < rows + more; r++) {
            const size_t i = static_cast<size_t>(r);
            const Spot p[] = {a.spots[i], b.spots[i], b.spots[i + 1], a.spots[i + 1]};
            const double ax = p[1].x - p[3].x, ay = p[1].y - p[3].y, az = p[1].z - p[3].z, bx = p[2].x - p[0].x, by = p[2].y - p[0].y, bz = p[2].z - p[0].z;
            double nx = ay * bz - az * by, ny = az * bx - ax * bz, nz = ax * by - ay * bx;
            const double n = std::max(std::sqrt(nx * nx + ny * ny + nz * nz), 1e-9), own = hash(a.x, r, shore + 60);
            nx /= n, ny /= n, nz /= n;
            const double middle = wall.top - (p[0].z + p[3].z) / 2;
            const bool is_rough = r < rows, is_earth = !shore && middle < 13 + 16 * noise(a.x / 21, 0.5, 61);
            double shade = std::min(lerp(0.78, wall.light(nx, ny, nz), is_rough ? 0.85 : 1), 0.97) * (0.965 + 0.07 * own);
            Tone tone = wall.tone(a.x, middle, 0.35 + 0.3 * own);
            if (!is_rough) shade *= lerp(0.50, 0.80, wall.deep);
            if (is_earth) tone = mixed({0.42f, 0.29f, 0.20f}, {0.36f, 0.25f, 0.18f}, own), shade = 0.90 + 0.1 * hash(a.x, r, 65);
            for (int k = 0; k < 4; k++) {
                const Line& line = k == 1 || k == 2 ? b : a;
                const double down = wall.top - p[k].z;
                const double hangs = !shore ? lerp(0.58, 1, smooth(12, 62, down)) : 1;  // in the shade of what hangs over
                // Yellow and grey growths come in large patches, where rain runs down.
                const double grows = 0.7 * noise(p[k].x / (52 * size), down / (60 * size), shore + 62) + 0.3 * noise(p[k].x / (17 * size), down / (24 * size), shore + 63) - 0.25 * down / wall.high;
                const Tone grown = is_rough && !is_earth ? mixed(tone, {0.62f, 0.53f, 0.30f}, 0.42 * smooth(0.42, 0.66, grows)) : tone;
                to.add(p[k], times(grown, shade * hangs), 0.5 * (is_earth ? 0.5 : lerp(0.62, 0.34, wall.deep)), line.along / (kPatternOfRock * size) + 0.31, p[k].z / (kPatternOfRock * size));
            }
        }
        a = b;
    }
    return a.along;
}

// One column with six sides, broken off at the top. It is made of pieces that lie on each other, and no two have quite the same tone.
void add_column(Maker& to, const Wall& wall, const Point& middle, const Point& out, double wide, double from, double till, double own, double dark) {
    const Point along{out.y, -out.x};
    const double turned = 0.5 * (hash(own, 1) - 0.5), tilt = 0.25 * wide * (hash(own, 2) - 0.5);
    double far[6];
    for (int i = 0; i < 6; i++) far[i] = wide * (0.86 + 0.28 * hash(own, i, 3));
    const auto corner = [&](int i, double down) {
        i %= 6;
        const double a = kTau * (i + 0.5) / 6 + turned, side = far[i] * std::cos(a), front = far[i] * std::sin(a) + kLeans * (down - from) / wall.high;
        return Spot{middle.x + along.x * side + out.x * front, middle.y + along.y * side + out.y * front, wall.top - down};
    };
    const auto top = [&](int i) { Spot at = corner(i, from); at.z += tilt * std::cos(kTau * i / 6); return at; };
    const double strength = 0.5 * lerp(0.50, 0.28, wall.deep);
    const Tone tone = times(wall.tone(middle.x, from, hash(own, 4)), (0.86 + 0.24 * hash(own, 5)) * dark);
    std::vector<double> cuts{from};
    for (int i = 0; i < 3; i++) {
        const double next = cuts.back() + wall.size * (46 + 120 * hash(own, i, 6));
        if (next < till - 30 * wall.size) cuts.push_back(next);
    }
    cuts.push_back(till);
    for (size_t n = 0; n + 1 < cuts.size(); n++) for (int i = 0; i < 6; i++) {
        const double a = kTau * (i + 1) / 6 + turned, nx = along.x * std::cos(a) + out.x * std::sin(a), ny = along.y * std::cos(a) + out.y * std::sin(a);
        if (nx * out.x + ny * out.y < -0.35) continue;  // One never sees its back.
        const double light = wall.light(nx, ny, 0) * (0.93 + 0.14 * hash(own, static_cast<double>(n), 7)) * (0.95 + 0.1 * hash(own, i, 8));
        const Spot p[] = {n ? corner(i, cuts[n]) : top(i), n ? corner(i + 1, cuts[n]) : top(i + 1), corner(i + 1, cuts[n + 1]), corner(i, cuts[n + 1])};
        for (int k = 0; k < 4; k++) {
            const double down = wall.top - p[k].z, foot = lerp(0.66, 1, smooth(0, 60 * wall.size, till - down)), joint = k < 2 && n ? 0.84 : 1;
            to.add(p[k], times(tone, light * foot * joint), strength, (k == 1 || k == 2 ? wide : 0) / (120 * wall.size) + 0.61 * hash(own, i, 9), p[k].z / (430 * wall.size) + hash(own, 10));
        }
    }
    const bool is_green = noise(middle.x / (70 * wall.size), from / (70 * wall.size), 64) > 0.70;
    const Tone flat_ = is_green ? times(mixed(tone, kFloors[std::min(wall.shore, kShores - 1)], 0.28), 0.98) : times(tone, 1.0 / (0.86 + 0.24 * hash(own, 5)) * (0.88 + 0.16 * hash(own, 12)));
    for (const int k : {0, 3}) for (const int i : {k, k + 1, k + 2, (k + 3) % 6}) {
        const Spot at = top(i);
        to.add(at, flat_, 0.5 + 0.5 * 0.35, at.x / (kPatternOfFloor * wall.size), at.y / (kPatternOfFloor * wall.size));
    }
}

// Three rows of them: one reaches up to the rough rock, one is broken off where it liked, and of the last there are only stumps.
void add_columns(Maker& to, int shore, double left, double right) {
    const Wall wall(shore);
    const double size = wall.size;
    for (int row = 0; row < (shore > 1 ? 2 : 3); row++) {
        double x = left + row * 3.7 * size;
        while (x < right) {
            const Column at(x);
            const double own = 100 * hash(x, row, shore + 70), wide = size * (4.6 + 4.6 * smooth(0.2, 0.8, noise(x / (44 * size), row + 0.5, shore + 71)) + 1.6 * hash(own, 13)), steep = at.steep[shore];
            const double rough = wall.rough(x), slope = Slope(shore + 1, x, at).high, ends = wall.high - 0.72 * slope + 8 * size;
            const double group = noise(x / (62 * size), 0.5, shore + 72), step = hash(own, 14);
            double from = rough - 9 * size;
            if (row == 0 && step > 0.93) from += (30 + 90 * hash(own, 15)) * size;
            if (row == 1) from = lerp(rough, wall.high, 0.02 + 0.95 * smooth(0.30, 0.72, group) + 0.07 * (step - 0.5));
            if (row == 2) from = wall.high - slope - wall.high * (0.17 * noise(x / (38 * size), 4.5, shore + 73) + 0.06 * step - 0.05);
            from = std::max(from, rough - 9 * size);
            const bool is_in_the_way = row == 2 && (slope > 0.17 * wall.high || (!shore && std::fabs(x - rim::kNose.x + 20) < 90));
            if (from < ends - 12 * size && !is_in_the_way) {
                const double slant = (rim::coast(x + 20) - rim::coast(x - 20)) / 40, far = std::sqrt(1 + slant * slant);
                const double stands = wall.bay(x, from) + size * (-9 + lerp(8.5, 5, wall.deep) * row + 2.5 * (hash(own, 16) - 0.5));
                add_column(to, wall, {x, at.edge[shore] + stands * steep}, {-slant / far, 1 / far}, wide, from, ends + 10 * size, own, lerp(0.86, 1, row / 2.0));
            }
            x += 1.66 * wide / steep;
        }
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

// One bunch of grass: blades that come out of one place, bend over and hang
void add_bunch(Maker& to, const Spot& root, double large, double own, const Tone& tone, bool stands) {
    const int blades = 4 + static_cast<int>(3 * hash(own, 8));
    const double sways = 3 * (hash(own, 5) - 0.5);
    for (int n = 0; n < blades; n++) {
        const double side = (n + 0.5) / blades - 0.5, long_ = large * (2.5 + 7 * hash(own, n, 9) * hash(own, n, 13) + 2.5 * hash(own, n, 9)), wide = large * (0.45 + 0.45 * hash(own, n, 10)), light = 0.84 + 0.32 * hash(own, n, 11);
        const double from = root.x + 3.4 * large * side, knee = from + 3.0 * large * side + 0.4 * sways, tip = knee + 3.4 * large * side + sways;
        const double out = stands ? 0.15 * long_ : 1.5 + 0.34 * long_ + 1.2 * hash(own, n, 12), rises = stands ? 0.62 * long_ : 0.10 * long_, ends = stands ? 0.80 * long_ : -0.72 * long_;
        const auto put = [&](double at, double reach, double z, double shade) { to.add({at, root.y + reach, root.z + z}, times(tone, light * shade), 0); };
        put(from - wide, 0, 0, stands ? 0.72 : 0.96), put(from + wide, 0, 0, stands ? 0.72 : 0.96), put(knee + 0.8 * wide, out, rises, 1.10), put(knee - 0.8 * wide, out, rises, 1.10);
        put(knee - 0.8 * wide, out, rises, 1.10), put(knee + 0.8 * wide, out, rises, 1.10), put(tip, out + 0.18 * long_, ends, stands ? 1.2 : 0.66), put(tip, out + 0.18 * long_, ends, stands ? 1.2 : 0.66);
    }
}

// Turf that hangs over the edge of the ground: bunches of it, some long and some short, and bare earth between them
void add_turf(Maker& to, double left, double right) {
    const auto tone_at = [](double x) { return mixed({0.76f, 0.62f, 0.33f}, {0.53f, 0.52f, 0.27f}, noise(x / 31, 1.5, 6)); };
    const auto grows = [](double x) { return smooth(0.24, 0.50, 0.6 * noise(x / 29, 0.5, 4) + 0.4 * noise(x / 10, 0.5, 5)) * smooth(20, 46, std::fabs(x - rim::kMouth.x)); };  // 0 where it is bare, as in the bed of the river
    const auto spot = [](double x, double out, double z) { return Spot{x, rim::coast(x) + out, z}; };
    for (double x = std::floor(left / 2) * 2; x < right; x += 2) {
        const double b = x + 2;
        const auto inner = [&](double at) { return -1.9 - (0.8 + 6 * grows(at)) * noise(at / 11, 0.5, 8) * noise(at / 3.3, 0.5, 18); };
        const auto corner = [&](double at, double out, double z, double light) { to.add(spot(at, out, z), times(mixed(z > -0.1 ? Tone{0.68f, 0.54f, 0.34f} : Tone{0.46f, 0.33f, 0.22f}, tone_at(at), (z > -0.1 ? 0.3 : 0.0) + 0.7 * grows(at)), light), 0.5 + 0.5 * 0.5, at / 60, out / 60); };
        const auto lips = [&](double at) { return 0.5 + 1.7 * grows(at); };
        const auto hangs = [&](double at) { return 1.5 + 7 * grows(at) * noise(at / 6, 0.5, 9); };
        corner(x, inner(x), 0.4, 1), corner(b, inner(b), 0.4, 1), corner(b, lips(b), 0.15, 0.94), corner(x, lips(x), 0.15, 0.94);
        corner(x, lips(x), 0.15, 0.94), corner(b, lips(b), 0.15, 0.94), corner(b, lips(b) + 1.2, -hangs(b), 0.60), corner(x, lips(x) + 1.2, -hangs(x), 0.60);
    }
    for (double i = std::floor(left / 2.3); i * 2.3 < right; i++) {
        const double x = (i + 0.9 * hash(i, 1)) * 2.3, much = grows(x), own = 50 * hash(i, 3);
        if (hash(i, 2) > 0.08 + 0.92 * much) continue;
        const double large = (0.5 + 1.0 * hash(i, 4) * hash(i, 14)) * (0.6 + 0.6 * much);
        add_bunch(to, spot(x, 0.6, 0.2), large, own, times(tone_at(x + 30 * (hash(i, 6) - 0.5)), 0.82 + 0.34 * hash(i, 7)), false);
        if (hash(i, 15) < 0.6) add_bunch(to, spot(x + 1, -0.6, 0.4), 0.8 * large, own + 7, times(tone_at(x), 0.86 + 0.34 * hash(i, 16)), true);
    }
    // Where a piece has broken off, it has not gone far.
    for (const rim::Broken& one : rim::kBroken) {
        const double x = rim::kCorner.x + one.x;
        if (x < left || x >= right) continue;
        constexpr int kCuts = 10, kRows = 3;
        // It hangs on the edge with its whole upper side, bends over, and its lower end is torn.
        const auto lies = [&](int n, int row) {
            const double t = static_cast<double>(n) / kCuts, down = static_cast<double>(row) / kRows, at = x + one.wide * 0.9 * (t - 0.5), long_ = std::pow(std::max(0.0, std::sin(kPi * (0.06 + 0.88 * t))), 0.6) * (0.72 + 0.5 * hash(n, one.x, 1));
            return spot(at + 2 * down, 1.2 + 0.85 * one.deep * long_ * std::pow(down, 0.8), 0.3 - 22 * long_ * std::pow(down, 1.5));
        };
        for (int n = 0; n < kCuts; n++) for (int row = 0; row < kRows; row++) {
            const Spot p[] = {lies(n, row), lies(n + 1, row), lies(n + 1, row + 1), lies(n, row + 1)};
            for (int k = 0; k < 4; k++) to.add(p[k], times(tone_at(p[k].x), 0.98 - 0.10 * (row + (k > 1)) + 0.05 * hash(n, 3)), 0.5 + 0.5 * 0.5, p[k].x / 60, (row + (k > 1)) * 0.1);
            if (row < kRows - 1) { if (hash(n, row, 5) < 0.5) add_bunch(to, {p[3].x, p[3].y, p[3].z + 0.3}, 0.7, n + one.x + 30 * row, times(tone_at(p[3].x), 0.94), false); continue; }
            to.face(p[3], p[2], {p[2].x, p[2].y - 1, p[2].z - 7}, {p[3].x, p[3].y - 1, p[3].z - 7}, times({0.40f, 0.27f, 0.19f}, 0.78 + 0.1 * hash(n, 4)));
            add_bunch(to, {p[3].x + 1, p[3].y - 1, p[3].z + 0.3}, 0.8, n + one.x, times(tone_at(p[3].x), 0.86), false);
        }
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
    // So light is a face of something small. The sun stands in the north-east there as it does for her, and shadows fall to the other side.
    static double sunlit(const Spot& a, const Spot& b, const Spot& c, const Spot& d) {
        const double ax = c.x - a.x, ay = c.y - a.y, az = c.z - a.z, bx = d.x - b.x, by = d.y - b.y, bz = d.z - b.z;
        double nx = ay * bz - az * by, ny = az * bx - ax * bz, nz = ax * by - ay * bx;
        const double n = std::max(std::sqrt(nx * nx + ny * ny + nz * nz), 1e-9) * (nz < 0 ? -1 : 1);
        nx /= n, ny /= n, nz /= n;
        return 0.56 + 0.74 * std::max(0.0, 0.52 * nx - 0.34 * ny + 0.78 * nz);
    }
    // Three kinds of houses, all low and with walls of stones from the shore: an old boat as a roof, straw under ropes, and turf between two gables.
    enum Kind { kBoat, kStraw, kTurf };
    void house(double x, double y, double z, double size, double own, Kind kind, double turn) const {
        constexpr int kSides = 18, kCourses = 4;
        constexpr Tone kPaints[] = {{0.44f, 0.54f, 0.59f}, {0.74f, 0.60f, 0.40f}, {0.68f, 0.43f, 0.34f}, {0.50f, 0.57f, 0.44f}};
        constexpr Tone kStones{0.72f, 0.67f, 0.60f}, kRope{0.90f, 0.82f, 0.66f};
        const double longs = size * (kind == kBoat ? 25 : kind == kStraw ? 21 : 17) * (0.88 + 0.3 * hash(own, 21)), half = size * (kind == kBoat ? 10 : 11.5), wall = size * (kind == kBoat ? 6 : 8), high = size * (kind == kBoat ? 11 : kind == kStraw ? 10 : 11);
        const double ridge = kind == kTurf ? longs : kind == kStraw ? longs - 0.85 * half : 0.82 * longs, round = kind == kTurf ? 14 : kind == kStraw ? 3.2 : 1.75, bends = kind == kTurf ? 1.25 : kind == kStraw ? 1.8 : 2.1;
        const double c = std::cos(turn), s = std::sin(turn);
        const auto lies = [&](double along, double side, double up) { return Spot{x + c * along - s * side, y + s * along + c * side, z + up}; };
        const auto outline = [&](int i, double more) {
            const double a = kTau * i / kSides, u = std::cos(a), v = std::sin(a);
            const double uneven = 1 + 0.05 * (hash(own, i % kSides, 22) - 0.5);
            return Point{std::copysign(std::pow(std::fabs(u), 2 / round), u) * (longs + more) * uneven, std::copysign(std::pow(std::fabs(v), 2 / round), v) * (half + more) * uneven};
        };
        const auto roof = [&](int i, double part, double more) {
            const Point out = outline(i, kind == kStraw ? -1.5 * size : 1.2 * size);
            const double middle = std::clamp(out.x, -ridge, ridge), along = lerp(middle, out.x, part);
            const double rises = kind == kBoat ? 2.6 * size * std::pow(along / longs, 2) : 0;  // as the keel of a boat does to both ends
            return lies(along, out.y * part, wall + high * (1 - std::pow(part, bends)) + rises - (kind == kStraw ? 0 : 1.5 * size * part) + more);
        };
        // Its shadow, and the ground that many feet have made bare
        for (const double soft : {1.0, 0.55}) for (int i = 0; i < kSides; i++) {
            const auto at = [&](int n) { const Point out = outline(n, 3 * soft * size); const Spot p = lies(out.x, out.y, 0); return Spot{p.x - 5 * size, p.y + 5 * size, z + (soft < 1 ? 0.5 : 0.3)}; };
            const Spot middle{x - 5 * size, y + 5 * size, z + (soft < 1 ? 0.5 : 0.3)};
            face(middle, at(i), at(i + 1), at(i + 1), {0.52f, 0.45f, 0.28f}, soft < 1 ? 0.80 : 1.0);
        }
        for (int i = 0; i < kSides; i++) {
            const Point a = outline(i, 0.8 * size), b = outline(i + 1, 0.8 * size);
            const Spot p[] = {lies(a.x, a.y, wall), lies(b.x, b.y, wall), lies(1.04 * b.x, 1.04 * b.y, 0), lies(1.04 * a.x, 1.04 * a.y, 0)};
            const double nx = c * (a.x + b.x) / longs - s * (a.y + b.y) / half, ny = s * (a.x + b.x) / longs + c * (a.y + b.y) / half;
            face(p[0], p[1], p[2], p[3], kStones, (0.62 + 0.12 * std::clamp(0.5 * nx - 0.35 * ny, -1.0, 1.0)) * (0.9 + 0.2 * hash(own, i, 23)));
            // Grass grows on the top of the thick wall.
            if (kind == kStraw) face(p[0], p[1], roof(i + 1, 1, 0), roof(i, 1, 0), {0.63f, 0.64f, 0.37f}, 0.95);
        }
        const Tone paint = mixed({0.66f, 0.61f, 0.54f}, kPaints[static_cast<int>(3.99 * hash(own, 24))], 0.50 + 0.40 * hash(own, 25));
        const Tone straw = mixed({0.86f, 0.71f, 0.46f}, {0.68f, 0.60f, 0.49f}, hash(own, 26)), turf = mixed({0.60f, 0.64f, 0.35f}, {0.72f, 0.64f, 0.37f}, hash(own, 27));
        const auto cut = [&](int r) { return kind == kBoat ? std::pow(static_cast<double>(r) / kCourses, 0.8) : static_cast<double>(r) / kCourses; };
        for (int i = 0; i < kSides; i++) for (int r = 0; r < kCourses; r++) {
            const Spot p[] = {roof(i, cut(r), 0), roof(i + 1, cut(r), 0), roof(i + 1, cut(r + 1), 0), roof(i, cut(r + 1), 0)};
            // Boards run along a boat, and straw runs down a roof. Old patches differ from newer ones.
            const double strip = kind == kBoat ? 0.90 + 0.18 * hash(own, r + (i < kSides / 2 ? 0 : 9), 28) : 0.95 + 0.10 * hash(own, i, 28);
            Tone tone = kind == kBoat ? mixed(paint, {0.72f, 0.67f, 0.60f}, 0.5 * hash(own, i / 2 + 20 * r, 29)) : kind == kStraw ? mixed(straw, {0.60f, 0.60f, 0.36f}, 0.5 * smooth(0.6, 0.9, hash(own, i / 3, 29))) : mixed(turf, straw, 0.4 * hash(own, i + 20 * r, 29));
            tone = seen(tone, sunlit(p[0], p[1], p[2], p[3]) * strip * (r == kCourses - 1 ? 0.90 : 1));
            for (int k = 0; k < 4; k++) to.add(p[k], tone, 0.5 * 0.34, (i + (k == 1 || k == 2)) * 0.06 + own, (r + (k > 1)) * 0.02 + own * 0.7);
        }
        // A ridge: the keel of the boat, or a roll of straw
        const double thick = (kind == kBoat ? 0.9 : 1.3) * size, over = (kind == kTurf ? 0.0 : 1.0) * size;
        for (int i = 0; i < 4; i++) {
            const auto at = [&](int n, double side, double up) { const double along = lerp(-ridge - over, ridge + over, n / 4.0); return lies(along, side * thick, wall + high + (kind == kBoat ? 2.6 * size * std::pow(along / longs, 2) : 0) + up * size); };
            const Tone tone = kind == kBoat ? times(paint, 0.8) : times(straw, 0.92);
            face(at(i, -1, 1.3), at(i + 1, -1, 1.3), at(i + 1, 1, 1.3), at(i, 1, 1.3), tone, 1.04);
            for (const double side : {-1.0, 1.0}) face(at(i, side, 1.3), at(i + 1, side, 1.3), at(i + 1, 1.3 * side, -0.6), at(i, 1.3 * side, -0.6), tone, (side * c > 0 ? 0.62 : 0.84));
        }
        // Ropes hold it when the wind comes up, and stones hang on them.
        if (kind != kTurf) for (const double along : {-0.52, 0.04, 0.55}) for (const double side : {-1.0, 1.0}) {
            const auto at = [&](double part, double more) {
                const double wide = kind == kBoat ? std::pow(1 - std::pow(std::fabs(along), 1.75), 1 / 1.75) : 1;
                return lies(along * longs + more, side * part * wide * half, wall + high * (1 - std::pow(part, bends)) + 0.7 * size + (kind == kBoat ? 2.6 * size * along * along : 0) - 1.4 * size * part * (kind == kBoat));
            };
            for (int r = 0; r < 3; r++) face(at(r / 3.0, 0), at(r / 3.0, 0.9 * size), at((r + 1) / 3.0, 0.9 * size), at((r + 1) / 3.0, 0), kRope, side * c > 0 ? 0.66 : 0.88);
        }
        // Two gables of stone, higher than the turf between them, and a hearth in one of them
        if (kind == kTurf) for (const double end : {-1.0, 1.0}) {
            constexpr int kSteps = 6;
            const auto at = [&](int n, double out, double low) { const double side = 2.0 * n / kSteps - 1; return lies(end * (longs + out * size), side * (half + 0.8 * size), low > 0 ? 0 : wall + 1.6 * size + high * (1 - std::pow(std::fabs(side), bends))); };
            for (int n = 0; n < kSteps; n++) {
                const double light = 0.92 + 0.16 * hash(own, n, end > 0 ? 31 : 30);
                face(at(n, -1.4, 0), at(n + 1, -1.4, 0), at(n + 1, 2, 0), at(n, 2, 0), kStones, 1.02 * light);
                face(at(n, 2, 0), at(n + 1, 2, 0), at(n + 1, 2.3, 1), at(n, 2.3, 1), kStones, (end * c > 0 ? 0.74 : 0.56) * light);
            }
        }
        // The door is on the long side that looks to the hole.
        const double front = c > 0 ? 1 : -1, far = half + 1.5 * size;
        face(lies(-2.6 * size, front * far, 0.9 * wall), lies(2.6 * size, front * far, 0.9 * wall), lies(2.6 * size, front * (far + 0.3 * size), 0), lies(-2.6 * size, front * (far + 0.3 * size), 0), {0.20f, 0.15f, 0.12f}, 1);
        const Spot hearth = lies(kind == kTurf ? longs + 0.4 * size : 0.45 * ridge, 0, 0);
        box(hearth.x - 1.7 * size, hearth.y - 1.7 * size, hearth.x + 1.7 * size, hearth.y + 1.7 * size, z + wall, z + wall + high + 4 * size, kStones);
    }
    Spot smokes(double x, double y, double z, double size, double own, Kind kind, double turn) const {  // from here
        const double longs = size * (kind == kBoat ? 25 : kind == kStraw ? 21 : 17) * (0.88 + 0.3 * hash(own, 21)), ridge = kind == kStraw ? longs - 0.85 * 11.5 * size : 0.82 * longs, far = kind == kTurf ? longs + 0.4 * size : 0.45 * ridge;
        return {x + std::cos(turn) * far, y + std::sin(turn) * far, z + 22 * size};
    }
    struct Door { Spot at; Point out; };  // the middle of it, and where it looks to
    static Door door(double x, double y, double z, double size, Kind kind, double turn) {
        const double c = std::cos(turn), s = std::sin(turn), front = c > 0 ? 1 : -1, far = front * size * (kind == kBoat ? 11.8 : 13.3);
        return {{x - s * far, y + c * far, z}, {-s * front, c * front}};
    }
    void tree(double x, double y, double z, double size, double own) const {
        const Tone leaves = mixed({0.43f, 0.50f, 0.29f}, {0.70f, 0.58f, 0.31f}, own * own);
        constexpr int kSides = 7;
        // A crown is made of some uneven bunches, and the wind has pushed all of them to one side.
        for (int n = 0; n < 3; n++) {
            const double turn = kTau * n / 3 + 5 * own, large = size * (n ? 0.62 + 0.2 * hash(own, n, 31) : 0.9), cx = x + 3.6 * size * std::cos(turn), cy = y + 3.2 * size * std::sin(turn), low = z + 2 * size + 2.5 * size * hash(own, n, 32);
            const auto at = [&](int i, double wide, double high) { const double a = kTau * (i % kSides) / kSides + own * 3 + n, far = wide * (0.72 + 0.56 * hash(own, i % kSides + 10 * n, 33)); return Spot{cx + far * std::cos(a), cy + far * std::sin(a), low + high}; };
            for (int i = 0; i < kSides; i++) {
                const Spot a = at(i, 3.6 * large, 6 * large), b = at(i + 1, 3.6 * large, 6 * large), c = at(i + 1, 6 * large, 0), d = at(i, 6 * large, 0), top{cx, cy, low + 8 * large};
                const double light = 0.90 + 0.16 * hash(own, i + 10 * n, 34);
                face(a, b, c, d, leaves, 0.92 * light * sunlit(a, b, c, d)), face(top, a, b, b, leaves, 1.06 * light * sunlit(top, a, b, b));
            }
        }
    }
    void stone(double x, double y, double z, double size, double own, int shore = 1) const {
        constexpr int kSides = 5;
        const Tone tone = mixed(kWalls[shore - 1], kWalls[shore], own);
        const auto at = [&](int i, double wide, double high) { const double a = kTau * (i % kSides) / kSides + own * 7, far = wide * (0.75 + 0.5 * hash(own, i % kSides)); return Spot{x + far * std::cos(a), y + 0.8 * far * std::sin(a), z + high}; };
        for (int i = 0; i < kSides; i++) {
            const double light = 0.84 + 0.22 * std::cos(kTau * (i + 0.5) / kSides + own * 7);
            face(at(i, 0.62 * size, 0.8 * size), at(i + 1, 0.62 * size, 0.8 * size), at(i + 1, size, 0), at(i, size, 0), tone, light);
            face({x, y, z + 0.9 * size}, at(i, 0.62 * size, 0.8 * size), at(i + 1, 0.62 * size, 0.8 * size), at(i + 1, 0.62 * size, 0.8 * size), tone, 1.25 + 0.08 * (i % 2));
        }
    }
    void boat(double x, double y, double z, double turn, double size, const Tone& hull) const {
        constexpr int kParts = 8;
        const double c = std::cos(turn), s = std::sin(turn);
        const auto rim = [&](double t, double side, double wide, double up) {
            const double far = (t - 0.5) * 50 * size, half = size * wide * std::pow(std::max(0.0, 1 - std::pow(std::fabs(2 * t - 1), 2.4)), 0.8);
            return Spot{x + c * far + s * side * half, y + s * far - c * side * half, z + up * size};
        };
        const Tone dark{0.30f, 0.24f, 0.20f}, wood{0.62f, 0.51f, 0.37f};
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

void add_slope(const Builder& build, int shore, double left, double right) {
    const double size = kSizes[shore - 1], deep = static_cast<double>(shore - 1) / (kShores - 1), z = -kDeep[shore], step = 8 * size;
    Maker& to = build.to;
    constexpr int kRows = 7;
    struct Line { double x; Column at; Slope slope; Spot spots[kRows + 1]; };
    const auto spot = [&](double x, const Column& at, const Slope& slope, double part) {
        const double bumps = (noise(x / (17 * size), part * 5, shore + 80) - 0.5) * 0.20 * slope.high * (1 - part) * smooth(0, 0.15, part);
        return Spot{x, at.foot(shore) + (slope.wide * part - 15 * size * (part <= 0)) * at.steep[shore - 1], z + slope.at(part) + bumps + (part < 1 ? 0.6 : -0.5)};
    };
    const auto line_at = [&](double x) {
        const Column at(x);
        Line line{x, at, Slope(shore, x, at), {}};
        for (int r = 0; r <= kRows; r++) line.spots[r] = spot(x, at, line.slope, r / static_cast<double>(kRows));
        return line;
    };
    Line a = line_at(left);
    while (a.x < right) {
        const double next = a.x + step / a.at.steep[shore - 1], x = next + 0.4 * step > right ? right : next;
        const Line b = line_at(x);
        for (int r = 0; r < kRows; r++) {
            const Spot p[] = {a.spots[r], b.spots[r], b.spots[r + 1], a.spots[r + 1]};
            const double part = (r + 0.5) / kRows, much = noise(a.x / (26 * size), part * 2.5, shore + 81), own = hash(a.x, r, shore + 82), bare = smooth(0.50, 0.72, much + 0.35 * (1 - part) * (1 - part) + 0.2 * (own - 0.5));
            for (int k = 0; k < 4; k++) {
                const double here = (r + (k > 1)) / static_cast<double>(kRows), x_ = p[k].x;
                Tone tone = mixed(kFloors[shore - 1], kFloors[std::min(shore, kShores - 1)], 0.25 + 0.5 * noise(x_ / (50 * size), here, shore + 83));
                tone = mixed(tone, times(mixed(kWalls[shore - 1], kWalls[shore], 0.6), 1.05), 0.75 * bare);
                tone = mixed(tone, {0.84f, 0.83f, 0.75f}, 0.6 * stained(x_, 30 * size));
                to.add(p[k], times(tone, lerp(lerp(0.66, 0.86, deep), 1.0, smooth(0, 0.8, here)) * (0.93 + 0.14 * own)), 0.5 + 0.5 * lerp(0.6, 0.35, deep), x_ / (kPatternOfFloor * size), here * 0.38);
            }
        }
        a = b;
    }
    // Stones lie on it, the large ones further down, and some have rolled out on the shore.
    const int all = static_cast<int>((right - left) / (3.4 * size));
    for (int i = 0; i < all; i++) {
        const double x = left + (right - left) * hash(left, i, shore + 84), much = noise(x / (40 * size), 0.5, shore + 85), part = 1.15 * std::sqrt(hash(x, 1)), own = hash(x, 2);
        if (own > 0.15 + 1.1 * smooth(0.3, 0.7, much)) continue;
        const Column at(x);
        const Slope slope(shore, x, at);
        if (slope.wide < 4 * size) continue;
        const Spot lies = spot(x, at, slope, part);
        build.stone(x, lies.y, std::max(lies.z, z) - 1, size * (1.6 + 5.5 * hash(x, 3) * hash(x, 4) * (0.4 + part)), hash(x, 5), shore);
    }
}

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
    build.boat(kStage + 27, at.edge[1] - 15, z, 1.9, kSmall, {0.56f, 0.35f, 0.26f}), build.boat(kStage - 26, at.edge[1] - 13, z, 0.35, kSmall, {0.42f, 0.47f, 0.47f});
    // The third one hangs on two ropes, where the water would carry it.
    build.boat(kStage + 22, end - 7, z - 16, 1.35, kSmall, {0.60f, 0.50f, 0.34f});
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
    constexpr int kSides = 17;
    const double bottom = top - 560;
    const auto at = [&](int i, double part) {
        const double a = kTau * (i % kSides) / kSides, far = wide * (0.82 + 0.36 * hash(own * 9, i % kSides)) * (1 + 0.5 * part * part);
        return Spot{x + far * std::cos(a), y + far * std::sin(a), lerp(top, bottom, part)};
    };
    constexpr double kCuts[] = {0, 0.12, 0.3, 0.55, 1};
    const auto put = [&](const Spot& p, const Tone& tone) { to.add(p, tone, 0.5 * 0.55, (p.x + 0.7 * p.y) / 700, (top - p.z) / (top - bottom)); };
    for (int i = 0; i < kSides; i++) {
        const double light = 0.90 - 0.14 * std::cos(kTau * (i + 0.5) / kSides) + 0.08 * hash(i, own * 5);
        for (size_t n = 0; n + 1 < std::size(kCuts); n++) {
            const Tone tone = times(mixed(kWalls[1], kWalls[2], 0.35), 0.74 * light * (0.86 + 0.28 * hash(i, own * 9, 3)) * (0.94 + 0.12 * hash(i, static_cast<double>(n), 8)));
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
    ground_.clear(), body_.clear(), smokes_.clear(), lamps_.clear();
    const auto add_lamp = [&](const Builder::Door& door, double size, double sleeps) { lamps_.push_back({door.at.x, door.at.y, door.at.z, size, sleeps, door.out}); };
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
        for (double at = x; at < x + 400; at += 2) {
            const auto edge = [](double of) { return rim::coast(of) - 1.2; };
            to.face({at, edge(at) - 2600, 0}, {at + 2, edge(at + 2) - 2600, 0}, {at + 2, edge(at + 2), 0}, {at, edge(at), 0}, {});
        }
        ground_.push_back(piece(first));
    }
    for (int shore = 0; shore < kShores; shore++) {
        const double far = reach(kDeep[shore + 1]), wide = 320 + 260 * shore, above = reach(kDeep[shore]);
        double along = 0;
        for (double x = west - far; x < east + far; x += wide) {
            uint32_t first = to.count();
            if (!shore && x + wide > west - above && x < east + above) add_turf(to, x, x + wide);
            along = add_wall(to, shore, x, x + wide, along);
            add_columns(to, shore, x, x + wide);
            body_.push_back(piece(first));
            first = to.count();
            add_floor(to, shore + 1, x, x + wide);
            const double size = kSmall * (1 + 0.10 * shore), z = -kDeep[shore + 1];
            const Builder build{to, static_cast<double>(shore) / (kShores - 1)};
            add_slope(build, shore + 1, x, x + wide);
            if (!shore && x <= kStage && kStage < x + wide) add_harbour(build), add_fallen(build);
            for (int i = 0; i < 6; i++) {  // houses
                const double at = x + wide * (i + 0.2 + 0.6 * hash(x, i, shore)) / 6, own = hash(at, 3);
                const Column here(at);
                const double from = here.foot(shore + 1) + Slope(shore + 1, at, here).wide * here.steep[shore] + 17 * size, room = here.edge[shore + 1] - 20 * size - from;
                const bool is_quiet = std::fabs(at - rim::kMouth.x) < 50 * (1 + shore) || (!shore && at > kStage - 122 && at < kStage + 230);
                if (room < 0 || is_quiet || hash(at, 9) > (shore ? 0.72 : 0.62)) continue;
                const double y = from + room * (0.15 + 0.6 * hash(at, 4));
                const double large = size * (0.84 + 0.36 * hash(at, 10)), turn = 0.9 * (hash(at, 11) - 0.5) + (hash(at, 12) < 0.28 ? 1.4 : 0);
                const Builder::Kind kind = hash(at, 13) < 0.22 ? Builder::kBoat : hash(at, 13) < 0.66 ? Builder::kStraw : Builder::kTurf;
                build.house(at, y, z, large, own, kind, turn);
                if (hash(at, 15) < 0.38) add_lamp(Builder::door(at, y, z, large, kind, turn), large, hash(at, 16));
                if (hash(at, 5) < 0.7) { const Spot from_ = build.smokes(at, y, z, large, own, kind, turn); smokes_.push_back({from_.x, from_.y, from_.z, size}); }
                if (hash(at, 14) < 0.4) build.house(at - 31 * large, y + 7 * large, z, 0.52 * large, own + 3, Builder::kStraw, turn + 0.5);  // for the animals
                for (int n = 0; n < 2; n++) if (hash(at, n, 6) < 0.6) build.tree(at + (n ? 1 : -1) * (30 + 8 * hash(at, n)) * size, y + 9 * (hash(at, n, 7) - 0.5) * size, z, size * (0.8 + 0.4 * hash(at, n, 8)), hash(at, n, 9));
            }
            struct Home { double beside, down, turn, large; Builder::Kind kind; double awake; };  // how early they go to bed, from 0 to 1. Below 0 nobody has a lamp
            constexpr Home kHomes[] = {{-64, -44, 0.16, 1.05, Builder::kBoat, 0.1}, {-25, -52, -0.22, 0.95, Builder::kStraw, -1}, {38, -50, 0.10, 1.12, Builder::kBoat, 0.6}, {-92, -56, -0.5, 0.85, Builder::kTurf, -1}};
            if (!shore) for (const Home& one : kHomes) {
                const double at = kStage + one.beside, y = Column(at).edge[1] + one.down, large = size * one.large;
                if (at < x || at >= x + wide) continue;
                build.house(at, y, z, large, one.turn, one.kind, one.turn);
                if (one.awake >= 0) add_lamp(Builder::door(at, y, z, large, one.kind, one.turn), large, one.awake);
                const Spot from_ = build.smokes(at, y, z, large, one.turn, one.kind, one.turn);
                smokes_.push_back({from_.x, from_.y, from_.z, size});
            }
            for (int i = 0; i < static_cast<int>(wide / (shore ? 20 : 11)); i++) {  // and trees, in groups
                const double at = x + wide * hash(x, i, 20 + shore), much = noise(at / (60 + 50 * shore), shore + 0.5, 23);
                if (much < 0.52) continue;
                const Column here(at);
                const double from = here.foot(shore + 1) + Slope(shore + 1, at, here).wide * here.steep[shore] + 2, room = here.edge[shore + 1] - 14 - from, y = from + room * std::pow(hash(at, i, 21), 1.7);
                const bool is_quiet = std::fabs(at - rim::kMouth.x) < 34 * (1 + shore) || (!shore && at > kStage - 74 && at < kStage + 74 && y > here.edge[1] - 78) || (!shore && std::fabs(at - rim::kNose.x - 120) < 70);
                if (room > 0 && !is_quiet) build.tree(at, y, z, size * (0.7 + 0.7 * hash(at, 22)), hash(at, 24));
            }
            body_.push_back(piece(first));
        }
    }
    lines_from_ = west - reach(kDeep[kShores]);
    for (std::vector<float>& line : lines_) line.clear();
    for (double x = lines_from_; x < east + reach(kDeep[kShores]); x += kLineStep) {
        const Column here(x);
        for (size_t shore = 0; shore < kShores; shore++) lines_[shore].push_back(number(here.edge[shore]));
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
    // The bottom. The lake lies where one looks down from the nose.
    uint32_t first = to.count();
    const double x = rim::kNose.x + 30, y = rim::kNose.y + 257 - 20, z = -kDeep[kShores + 1];
    for (const auto& [across, down] : {std::pair(-1.0, -0.4), {1.0, -0.4}, {1.0, 1.0}, {-1.0, 1.0}}) to.add({x + across * 6000, y + down * 5000, z}, {0.74f, 0.85f, 0.85f}, 1, across * 60, down * 50);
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
    // Where the river fell, the edge is as low as its bed.
    for (Corner& at : to.corners) if (at.z > -90) {
        const double column = static_cast<double>(at.x);
        at.z -= number(rim::low(column, rim::coast(column)) * smooth(-90, -10, static_cast<double>(at.z)));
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
    // In the evening the walls around the hole keep the sun from it. What lies in their shade has only the light of the sky, a greyish blue, and a last warm light
    // goes up the faces that look to the sun. Across the hole it comes over the other side.
    constexpr double kAcross = 3000;
    const float clock = hour.clock, late = clock > 12 ? std::clamp((clock - 16) / 2.5f, 0.0f, 1.0f) * (1 - hour.dark) : 0;
    const float flat = std::max(0.05f, std::sqrt(hour.sun.way[0] * hour.sun.way[0] + hour.sun.way[1] * hour.sun.way[1]));
    const double gets = std::max(1.0, kAcross * static_cast<double>(std::max(0.0f, hour.sun.way[2]) / flat));
    const float of_sun = 1 - 0.9f * late;
    const Colour sky{1 - 0.24f * late - 0.20f * hour.dark, 1 - 0.07f * late - 0.05f * hour.dark, 1 + 0.12f * late + 0.15f * hour.dark};
    const auto in_shade = [&](const Colour& own) { return Colour{own.red * sky.red, own.green * sky.green, own.blue * sky.blue}; };
    const Colour light = in_shade(calm(there.around * (1 - 0.28f * of_sun) + there.key * (0.28f * of_sun), 0.45f + 0.45f * hour.dark, 0.64f));
    const Colour deep = in_shade(calm(there.around * (1 - 0.14f * of_sun) + there.key * (0.14f * of_sun), 0.18f + 0.47f * hour.dark, 0.74f));
    const Colour warm = (hour.sun.colour * 0.45f + Colour{1.0f, 0.86f, 0.64f} * 0.55f) * (0.66f * late * hour.sun.much);  // paler than the sun itself, as on a photo of an evening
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
    give_one(rock_, "Fades", 0), give_one(rock_, "Reach", gets);
    give(rock_, "Warm", warm), give(rock_, "Sun", {hour.sun.way[0], hour.sun.way[1], hour.sun.way[2]});
    const Point eye = eye_of(camera);
    give(rock_, "Eye", {number(eye.x), number(eye.y), number(kEyeHigh)});
    draw(body_);
    use(water_);
    give(water_, "Deep", deep), give_one(water_, "Time", time), give_one(water_, "Shines", 1 - 0.75 * static_cast<double>(std::max(hour.dark, late)));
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
    draw_lamps(camera, hour, time);
}

// Smoke and the light of a lamp have no depths, so this looks whether a wall stands between it and the eye.
bool TheDeep::hides(const Point& eye, const Point& at, double height) const {
    for (size_t shore = 0; shore < kShores; shore++) {
        for (int i = 1; i <= 4; i++) {
            const double z = -lerp(kDeep[shore], kDeep[shore + 1], i / 4.0);
            if (height >= z) break;
            const double part = (z - height) / (kEyeHigh - height), x = lerp(at.x, eye.x, part), y = lerp(at.y, eye.y, part), place = (x - lines_from_) / kLineStep;
            if (place < 0 || place >= static_cast<double>(lines_[shore].size())) continue;
            if (y < static_cast<double>(lines_[shore][static_cast<size_t>(place)]) + kLeans * i / 4) return true;
        }
    }
    return false;
}

// A thin white line from each hearth, soft at both sides, that leans the more the higher it gets
void TheDeep::draw_smoke(const TiltedCamera& camera, const Colour& light, double time) const {
    const Graphics::Plain plain = graphics_->plain();
    constexpr int kParts = 9;
    const Point eye = eye_of(camera);
    for (const Smoke& smoke : smokes_) {
        const TiltedCamera::Point foot = camera.project(smoke.x, smoke.y, smoke.z);
        if (foot.x < -20 || foot.x > camera.width() + 20 || foot.y < -10 || foot.y > camera.height() + 20) continue;
        struct Cut { double x, y, wide, much; } cuts[kParts + 1];
        for (int i = 0; i <= kParts; i++) {
            const double t = static_cast<double>(i) / kParts, sways = std::sin(5.5 * t - 1.1 * time + smoke.x) * 7 * t + 22 * t * t;
            const TiltedCamera::Point at = camera.project(smoke.x + sways * smoke.size, smoke.y, smoke.z + 130 * t * smoke.size);
            cuts[i] = {at.x, at.y, (2.4 + 6.5 * t) * smoke.size * at.size, 0.95 * smooth(0, 0.08, t) * smooth(1, 0.35, t)};
            if (hides(eye, {smoke.x + sways * smoke.size, smoke.y}, smoke.z + 130 * t * smoke.size)) cuts[i].much = 0;
        }
        for (int i = 0; i < kParts; i++) for (const double side : {-1.0, 1.0}) {
            Vertex* const corner = graphics_->quads(1, plain.texture);
            const auto at = [&](const Cut& cut, double out) { return Vertex{number(cut.x + side * out * cut.wide), number(cut.y), packed(light * 1.15f, cut.much * (1 - out)), plain.u, plain.v}; };
            corner[0] = at(cuts[i], 0), corner[1] = at(cuts[i], 1), corner[2] = at(cuts[i + 1], 1), corner[3] = at(cuts[i + 1], 0);
        }
    }
}

// Who is still awake down there: an open door, what falls out of it onto the ground, and a little of it in the haze
void TheDeep::draw_lamps(const TiltedCamera& camera, const Hour& hour, double time) const {
    constexpr Colour kFlame{1.0f, 0.74f, 0.42f}, kGround{1.0f, 0.56f, 0.25f};
    constexpr int kSides = 14;
    const Graphics::Plain plain = graphics_->plain();
    const Point eye = eye_of(camera);
    graphics_->set_blend_factors(5, 2, 1, 2);
    for (const Lamp& lamp : lamps_) {
        const double burns = static_cast<double>(light_behind_window(hour, number(lamp.sleeps)) * hour.dark);
        if (burns <= 0) continue;
        const TiltedCamera::Point foot = camera.project(lamp.x, lamp.y, lamp.z);
        if (foot.x < -40 || foot.x > camera.width() + 40 || foot.y < -40 || foot.y > camera.height() + 40 || hides(eye, {lamp.x, lamp.y}, lamp.z + 3 * lamp.size)) continue;
        const double lost = 1 - std::exp(-std::pow(-lamp.z / 1600, 1.5)), much = burns * (0.62 + 0.38 * hash(lamp.x, 17)) * (1 - 0.6 * lost) * (0.94 + 0.06 * std::sin(1.9 * time + 7 * lamp.sleeps));
        const auto corner = [&](const TiltedCamera::Point& at, const Colour& colour, double strong) { return Vertex{number(at.x), number(at.y), packed(colour, strong), plain.u, plain.v}; };
        const auto on_ground = [&](double side, double out, double up) { return camera.project(lamp.x - lamp.out.y * side * lamp.size + lamp.out.x * out * lamp.size, lamp.y + lamp.out.x * side * lamp.size + lamp.out.y * out * lamp.size, lamp.z + up * lamp.size); };
        const auto round = [&](const TiltedCamera::Point& middle, const auto& rim, const Colour& colour, double strong) {
            for (int i = 0; i < kSides; i++) {
                Vertex* const to = graphics_->quads(1, plain.texture);
                const double a = kTau * i / kSides, b = kTau * (i + 1) / kSides;
                to[0] = to[3] = corner(middle, colour, strong), to[1] = corner(rim(a), colour, 0), to[2] = corner(rim(b), colour, 0);
            }
        };
        // It gets weaker fast, so a small bright spot lies in a large weak one.
        for (const double large : {1.0, 0.45}) round(on_ground(0, 3 * large, 0), [&](double a) { return on_ground(19 * large * std::cos(a), 3 * large + (std::sin(a) > 0 ? 17 : 3) * large * std::sin(a), 0); }, kGround, 0.34 * much);
        const TiltedCamera::Point middle = on_ground(0, 0.5, 3.5);
        const double wide = (7 + 9 * lost) * lamp.size * middle.size;
        round(middle, [&](double a) { TiltedCamera::Point at = middle; at.x += wide * std::cos(a), at.y += wide * std::sin(a); return at; }, kGround, 0.30 * much);
        Vertex* const open = graphics_->quads(1, plain.texture);
        open[0] = corner(on_ground(-2.6, 0.3, 7), kFlame, much), open[1] = corner(on_ground(2.6, 0.3, 7), kFlame, much), open[2] = corner(on_ground(2.6, 0.8, 0), kFlame, much), open[3] = corner(on_ground(-2.6, 0.8, 0), kFlame, much);
    }
}

}  // namespace reclaim
