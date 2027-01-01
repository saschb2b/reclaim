#include "game/look/the_deep.h"

#include <algorithm>
#include <cmath>

namespace reclaim {

using namespace beyond;

namespace {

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
varying vec2 v_Place;    // in the picture, in pixels of the game

uniform vec4 u_East;     // from the eye through that pixel: where it is, and what each pixel adds
uniform vec4 u_South;
uniform vec4 u_Up;
uniform vec3 u_Way;      // to the sun or the moon
uniform vec3 u_Sun;
uniform vec3 u_Around;   // the light from everywhere
uniform vec3 u_Haze;
uniform float u_Time;

// Whole numbers only, so that two cells beside each other never disagree.
float grain(vec2 p) {
    p = mod(p, 289.0);
    float a = mod((34.0 * p.x + 1.0) * p.x, 289.0) + p.y;
    return mod(mod((34.0 * a + 1.0) * a, 289.0) * 41.0, 289.0) / 289.0;
}
float noise(vec2 p) {
    vec2 i = floor(p), f = p - i;
    f *= f * (3.0 - 2.0 * f);
    return mix(mix(grain(i), grain(i + vec2(1.0, 0.0)), f.x), mix(grain(i + vec2(0.0, 1.0)), grain(i + vec2(1.0, 1.0)), f.x), f.y);
}
float clouds(vec2 p) { return 0.5 * noise(p) + 0.3 * noise(p * 2.1 + 7.0) + 0.2 * noise(p * 4.3 + 19.0); }

float bump(float t) { return exp(-t * t); }
// The rim is where the ground ends in the south. It comes down from the north-west past her yard, and a corner of it has broken off.
float coast(float x) {
    float far = 640.0 - 205.0 * smoothstep(860.0, 1130.0, x) + 108.0 * bump((x - 1490.0) / 175.0) - 46.0 * bump((x - 2130.0) / 75.0);
    float yard = 426.0 + 0.75 * (x - 338.0), h = clamp(0.5 + 0.5 * (far - yard) / 80.0, 0.0, 1.0);
    return mix(far, yard, h) - 80.0 * h * (1.0 - h) + 7.0 * sin(x * 0.021 + 0.6) + 4.0 * sin(x * 0.057);
}
float broken(float x) { return 24.0 * smoothstep(1556.0, 1562.0, x + 3.0 * sin(x)) * smoothstep(1618.0, 1606.0, x); }
float beyond(vec2 p) { return 0.88 * (p.y - coast(p.x) + broken(p.x)); }
// So far beyond the rim each shore ends
vec4 ends(vec2 p) {
    float one = 56.0 + 32.0 * sin(p.x * 0.0123 - 16.9) + 14.0 * bump((p.x - 1505.0) / 60.0) + 10.0 * sin(p.x * 0.037 + 2.0) + 5.0 * sin(p.x * 0.11);
    float two = one + 66.0 + 34.0 * sin(p.x * 0.017 + 1.0) + 7.0 * sin(p.x * 0.071);
    float three = two + 64.0 + 30.0 * sin(p.x * 0.011 + 4.0) + 8.0 * sin(p.x * 0.05);
    return vec4(one, two, three, three + 70.0 + 30.0 * sin(p.x * 0.014 + 2.2));
}
const vec4 kDeep = vec4(600.0, 1300.0, 2300.0, 3700.0);
float ground(vec2 p) {
    float d = beyond(p);
    vec4 end = ends(p);
    return d <= 0.0 ? 0.0 : d <= end.x ? -kDeep.x : d <= end.y ? -kDeep.y : d <= end.z ? -kDeep.z : d <= end.w ? -kDeep.w : -9000.0;
}
float thick(float z) { return 1.0 - exp(-pow(max(-z, 0.0) / 1200.0, 1.2)); }

// The bands of the wall lie at the same height all the way round, because each was a shore once. Between them stands stone that breaks along upright cracks.
// Gives which band, how far below its upper edge, and how high it is.
vec3 band_of(float z) {
    float at = -z / 86.0, i = floor(at), edge = i + 0.6 * grain(vec2(i, 3.0));
    if (at < edge) { i -= 1.0; edge = i + 0.6 * grain(vec2(i, 3.0)); }
    float next = i + 1.0 + 0.6 * grain(vec2(i + 1.0, 3.0));
    return vec3(i, (at - edge) * 86.0, (next - edge) * 86.0);
}
// Which piece between two cracks, and how far from the nearer one
vec2 piece_of(float along, float wide, float row) {
    float at = along / wide, i = floor(at), edge = i + 0.7 * grain(vec2(i, row));
    if (at < edge) { i -= 1.0; edge = i + 0.7 * grain(vec2(i, row)); }
    float next = i + 1.0 + 0.7 * grain(vec2(i + 1.0, row));
    return vec2(i, min(at - edge, next - at) * wide);
}
float along(vec2 p, float z) {
    float u = p.x - 0.5 * p.y;
    return u + 2.0 * noise(vec2(u / 21.0, z / 34.0)) + 1.4 * noise(vec2(u / 5.0, z / 9.0));
}
// Some of the wall breaks into wide pieces, and some into narrow ones.
float wide_of(float large) { float n = grain(vec2(large, 17.0)); return 8.0 + 26.0 * n * n; }
// How far the stone stands out there
float stands_out(vec2 p, float z) {
    vec3 band = band_of(z);
    float u = along(p, z);
    vec2 large = piece_of(u, 58.0, 11.0), small = piece_of(u, wide_of(large.x), band.x + 20.0);
    float out_ = 15.0 * grain(vec2(band.x, 5.0)) + 15.0 * grain(vec2(large.x, 7.0)) + 7.0 * grain(vec2(small.x, band.x + 40.0));
    out_ -= 7.0 * (1.0 - smoothstep(0.0, 1.6, large.y)) + 2.5 * (1.0 - smoothstep(0.0, 0.9, small.y));
    if (grain(vec2(small.x, band.x + 90.0)) > 0.86) out_ -= 11.0;  // This piece has fallen.
    return out_ * (0.30 * smoothstep(0.0, 12.0, -z) + 0.70 * smoothstep(60.0, 190.0, -z));
}

// Clouds have an edge, and a side that the sun does not reach.
float cloud_at(vec2 p, float size, float own) {
    p = vec2(p.x - u_Time * 7.0, p.y * 1.5 + own * 211.0) / size;
    float n = 0.46 * noise(p) + 0.27 * noise(p * 2.3 + 5.0) + 0.16 * noise(p * 4.9 + 11.0) + 0.11 * noise(p * 10.0 + 3.0);
    return smoothstep(0.545, 0.64, n);
}
float shade_of_clouds(vec3 at) {
    vec2 to = u_Way.xy / max(u_Way.z, 0.35);
    return at.z < -230.0 ? cloud_at(at.xy + to * (-230.0 - at.z), 150.0, 0.0) : 0.0;
}

// Small round things on a floor: trees, or stones at the foot of the wall. Gives their light, the shade beside them, and whether there is one.
vec3 strewn(vec2 q, float wide, float least, float row) {
    vec3 found = vec3(1.0, 1.0, 0.0);
    vec2 i = floor(q / wide);
    for (int a = -1; a <= 1; a++) for (int b = -1; b <= 1; b++) {
        vec2 cell = i + vec2(float(a), float(b));
        vec2 middle = (cell + 0.2 + 0.6 * vec2(grain(cell + row), grain(cell + row + 31.0))) * wide;
        float much = noise(middle / (wide * 7.0) + row) + 0.35 * grain(cell + row + 63.0);
        if (much < least) continue;
        float size = wide * (0.22 + 0.26 * grain(cell + row + 80.0));
        vec2 v = (q - middle) / size;
        float ragged = 1.0 - 0.35 * noise(q / size * 2.4);
        if (length(v - vec2(-0.55, 0.75)) < ragged) found.y = 0.55;
        if (length(v) < ragged) found.x = 0.78 + 0.42 * dot(v, normalize(vec2(0.6, -0.8))), found.z = 1.0;
    }
    return found;
}

void main() {
    vec3 eye = vec3(u_East.x, u_South.x, u_Up.x);
    vec3 ray = vec3(u_East.y + u_East.z * v_Place.x + u_East.w * v_Place.y, u_South.y + u_South.z * v_Place.x + u_South.w * v_Place.y,
                    u_Up.y + u_Up.z * v_Place.x + u_Up.w * v_Place.y);
    vec2 step_ = ray.xy / ray.z;
    vec2 here = eye.xy - step_ * eye.z;
    float rim = beyond(here) + 2.4 * noise(here / 6.0) - 1.2;
    if (rim <= -1.0) discard;
    float top = 0.0, last = 0.0, z = -9000.0, edge = 0.0;
    bool is_wall = false, is_floor = false;
    for (int k = 0; k < 4; k++) {
        float bottom = k == 0 ? -kDeep.x : k == 1 ? -kDeep.y : k == 2 ? -kDeep.z : -kDeep.w;
        // First large steps to where the stone could begin, and from there small ones, or its corners get teeth.
        float above = top, large = (top - bottom) / 24.0, small = large / 7.0;
        vec2 p;
        vec4 end;
        for (int s = 0; s < 24; s++) {
            p = here + step_ * (above - large);
            end = ends(p);
            edge = k == 0 ? 0.0 : k == 1 ? end.x : k == 2 ? end.y : end.z;
            if (beyond(p) - edge <= 37.0) break;
            above -= large;
        }
        for (int s = 0; s < 110; s++) {
            float at = max(above - small, bottom);
            p = here + step_ * at;
            end = ends(p);
            edge = k == 0 ? 0.0 : k == 1 ? end.x : k == 2 ? end.y : end.z;
            if (beyond(p) - edge - stands_out(p, at) <= 0.0) {
                float below = at;
                for (int i = 0; i < 5; i++) {
                    float half_ = 0.5 * (above + below);
                    p = here + step_ * half_;
                    end = ends(p);
                    edge = k == 0 ? 0.0 : k == 1 ? end.x : k == 2 ? end.y : end.z;
                    if (beyond(p) - edge - stands_out(p, half_) <= 0.0) below = half_; else above = half_;
                }
                z = below;
                last = z - bottom;
                is_wall = true;
                break;
            }
            above = at;
            if (at <= bottom) break;
        }
        if (is_wall) break;
        vec2 q = here + step_ * bottom;
        end = ends(q);
        if (beyond(q) <= (k == 0 ? end.x : k == 1 ? end.y : k == 2 ? end.z : end.w)) {
            z = bottom;
            is_floor = true;
            last = beyond(q) - (k == 0 ? 0.0 : k == 1 ? end.x : k == 2 ? end.y : end.z);
            break;
        }
        top = bottom;
    }
    vec2 p = here + step_ * z;
    vec3 colour = u_Haze;
    if (is_wall || is_floor) {
        vec3 up = vec3(0.0, 0.0, 1.0);
        vec3 stone;
        float open = 1.0;
        if (is_wall) {
            vec3 band = band_of(z);
            float u = along(p, z);
            vec2 large = piece_of(u, 58.0, 11.0), small = piece_of(u, wide_of(large.x), band.x + 20.0);
            vec2 to = normalize(vec2(beyond(p + vec2(3.0, 0.0)) - beyond(p - vec2(3.0, 0.0)), beyond(p + vec2(0.0, 3.0)) - beyond(p - vec2(0.0, 3.0))));
            // Each piece has a face of its own.
            float turn = 1.1 * (grain(vec2(large.x, 51.0)) - 0.5) + 0.8 * (grain(vec2(small.x, band.x + 60.0)) - 0.5);
            to = vec2(to.x * cos(turn) - to.y * sin(turn), to.x * sin(turn) + to.y * cos(turn));
            up = vec3(to, 0.0);
            bool is_ledge = band.y < 5.0 && beyond(p) - edge - stands_out(p, z + 2.5) > 1.2;
            float own = grain(vec2(band.x, 71.0));
            stone = mix(vec3(0.40, 0.33, 0.28), vec3(0.66, 0.55, 0.43), own);
            stone *= 0.86 + 0.22 * grain(vec2(small.x, band.x + 130.0)) + 0.16 * (noise(vec2(u / 2.2, z / 26.0)) - 0.5);
            // The old shore at its upper edge is pale with salt, and below it hangs shade.
            float line_ = smoothstep(9.0, 2.0, band.y + 3.0 * noise(vec2(u / 6.0, band.x)));
            stone = mix(stone, vec3(0.86, 0.80, 0.68), 0.55 * line_ * step(0.35, grain(vec2(band.x, 15.0))));
            open = 0.72 + 0.50 * dot(to, normalize(vec2(-0.85, 0.5)));
            open *= 1.0 - 0.42 * smoothstep(0.55, 1.0, band.y / band.z);
            open *= 1.0 - 0.55 * smoothstep(2.2, 0.3, large.y) - 0.28 * smoothstep(1.3, 0.2, small.y);
            open *= 0.62 + 0.38 * smoothstep(0.0, 90.0, last);
            if (is_ledge) open = 1.05, stone = mix(vec3(0.60, 0.52, 0.42), vec3(0.70, 0.62, 0.50), noise(p / 4.0)), up = vec3(0.0, 0.0, 1.0);
        } else {
            stone = mix(vec3(0.54, 0.49, 0.41), vec3(0.64, 0.59, 0.49), noise(p / 9.0)) * (0.9 + 0.2 * noise(p / 2.5));
            // A shore has lines of its own, where the water stood for a while.
            float lines = sin(last * 0.33 + 2.0 * noise(p / 30.0));
            stone *= 1.0 + 0.07 * lines;
            open = 0.55 + 0.45 * smoothstep(0.0, 40.0, last);
            float heap = smoothstep(46.0, 4.0, last) + 0.5 * bump((p.x - 1586.0) / 34.0) * smoothstep(80.0, 10.0, last);
            vec3 blocks = strewn(p, 9.0, 1.28 - 0.95 * heap, 200.0);
            vec3 trees = strewn(p + 400.0, 12.5, 0.66 + 0.5 * smoothstep(30.0, 8.0, last) + 0.6 * bump((p.x - 1500.0) / 26.0), 90.0);
            stone = blocks.z > 0.0 ? vec3(0.62, 0.53, 0.43) * blocks.x : stone * blocks.y;
            stone = trees.z > 0.0 ? vec3(0.34, 0.38, 0.30) * trees.x : stone * trees.y;
        }
        float shine = max(dot(up, u_Way), 0.0);
        if (shine > 0.0 && u_Way.z > 0.05) {
            for (int i = 1; i <= 22; i++) {
                float high = z * (1.0 - (float(i) - 0.5) / 22.0);
                if (high < ground(p + up.xy * 30.0 + u_Way.xy / u_Way.z * (high - z))) { shine = 0.0; break; }
            }
        }
        float clouded = shade_of_clouds(vec3(p, z));
        shine *= 1.0 - 0.8 * thick(z);
        colour = stone * (u_Around * open * (1.0 - 0.38 * clouded) + u_Sun * (is_floor ? shine : 0.62 * shine) * (1.0 - 0.85 * clouded));
        colour = mix(colour, u_Haze, thick(z));
    }
    // A thin layer far below her, and a thicker one further down. Each slides past at its own pace.
    for (int i = 1; i >= 0; i--) {
        float at = i == 0 ? -230.0 : -1750.0;
        if (z > at) continue;
        vec2 q = here + step_ * at;
        float size = i == 0 ? 150.0 : 420.0;
        float cloud = cloud_at(q, size, float(i)) * smoothstep(6.0, 34.0, beyond(q));
        if (i == 0) cloud *= smoothstep(0.75, 1.6, length((q - vec2(1500.0, 690.0)) / vec2(62.0, 52.0)));  // The stage is always seen.
        float lit = 1.0 - cloud_at(q + vec2(size * 0.10, -size * 0.10), size, float(i));
        vec3 white = u_Haze * mix(1.16, i == 0 ? 1.48 : 1.25, lit);
        colour = mix(colour, mix(white, u_Haze, 0.5 * thick(at)), cloud * (i == 0 ? 0.80 : 0.6));
    }
    gl_FragColor = vec4(colour, smoothstep(-1.0, 0.4, rim));
})";

Colour both(const Colour& a, const Colour& b) { return {a.red * b.red, a.green * b.green, a.blue * b.blue}; }
double bump(double t) { return std::exp(-t * t); }
double thick(double deep) { return 1 - std::exp(-std::pow(std::max(deep, 0.0) / 1200, 1.2)); }
uint32_t packed(const Colour& colour) {
    const auto byte = [](float part) { return static_cast<uint32_t>(std::lrint(255 * std::clamp(part, 0.0f, 1.0f))); };
    return 0xff000000u | byte(colour.blue) << 16 | byte(colour.green) << 8 | byte(colour.red);
}

}  // namespace

// The same numbers stand in the shader.
double TheDeep::coast(double x) {
    const double far = 640 - 205 * smooth(860, 1130, x) + 108 * bump((x - 1490) / 175) - 46 * bump((x - 2130) / 75);
    const double yard = 426 + 0.75 * (x - 338), h = clamp(0.5 + 0.5 * (far - yard) / 80, 0, 1);
    return lerp(far, yard, h) - 80 * h * (1 - h) + 7 * std::sin(x * 0.021 + 0.6) + 4 * std::sin(x * 0.057);
}

double TheDeep::beyond(double x, double y) {
    x -= kCorner.x, y -= kCorner.y;
    const double broken = 24 * smooth(1556, 1562, x + 3 * std::sin(x)) * smooth(1618, 1606, x);
    return 0.88 * (y - coast(x) + broken);
}

double TheDeep::first_shore(double x) { return 56 + 32 * std::sin(x * 0.0123 - 16.9) + 14 * bump((x - 1505) / 60) + 10 * std::sin(x * 0.037 + 2) + 5 * std::sin(x * 0.11); }

Point TheDeep::outward(double x, double y) {
    const Point to{beyond(x + 4, y) - beyond(x - 4, y), beyond(x, y + 4) - beyond(x, y - 4)};
    const double far = std::max(length(to.x, to.y), 1e-6);
    return {to.x / far, to.y / far};
}

void TheDeep::draw(Graphics& graphics, const TiltedCamera& camera, const Hour& hour, double time) {
    if (shader_ < 0) shader_ = graphics.add_shader("Deep", kVertex, kFragment);
    const LightThere there = light_beside_noon(hour);
    const float night = hour.dark;
    const Hour::Orb& orb = hour.sun.much >= hour.moon.much ? hour.sun : hour.moon;
    sun_ = both({0.95f, 0.86f, 0.70f}, there.key), around_ = both({0.72f, 0.76f, 0.84f}, there.around);
    haze_ = Colour{0.64f, 0.71f, 0.75f} * (1 - night) + Colour{0.40f, 0.52f, 0.64f} * night;
    const double wide = camera.width(), high = camera.height();
    const TiltedCamera::Places places = camera.places(wide, high);
    const float first[3] = {static_cast<float>(places.at[0][0] - kCorner.x), static_cast<float>(places.at[1][0] - kCorner.y), static_cast<float>(places.at[2][0])};
    // They are for an eye in the middle of its picture, and ours shows more on one side than on the other.
    const double aside = camera.lens().x - wide / 2, below = camera.lens().y - high / 2;
    const char* const names[] = {"u_East", "u_South", "u_Up"};
    graphics.set_shader(shader_);
    for (int i = 0; i < 3; i++) {
        const float line[] = {first[i], static_cast<float>(places.at[i][1] - places.at[i][2] * aside - places.at[i][3] * below), static_cast<float>(places.at[i][2]), static_cast<float>(places.at[i][3])};
        graphics.set_uniform(graphics.find_uniform(shader_, names[i]), line, 4);
    }
    const auto give = [&](const char* name, const Colour& colour) {
        const float all[] = {colour.red, colour.green, colour.blue};
        graphics.set_uniform(graphics.find_uniform(shader_, name), all, 3);
    };
    graphics.set_uniform(graphics.find_uniform(shader_, "u_Way"), orb.way, 3);
    give("u_Sun", sun_), give("u_Around", around_), give("u_Haze", haze_);
    const float seconds = static_cast<float>(time);
    graphics.set_uniform(graphics.find_uniform(shader_, "u_Time"), &seconds, 1);
    Vertex* const corner = graphics.quads(1, graphics.plain().texture);
    const float w = static_cast<float>(wide), h = static_cast<float>(high);
    corner[0] = {0, 0, 0xffffffff, 0, 0}, corner[1] = {w, 0, 0xffffffff, w, 0}, corner[2] = {w, h, 0xffffffff, w, h}, corner[3] = {0, h, 0xffffffff, 0, h};
    graphics.set_shader(-1);
    draw_things(graphics, camera, time);
}

// A landing stage for a lake that is gone, and three boats, as plain boxes. Everything down there is smaller than it is for its depth, so the shore seems to lie still deeper.
// And birds that circle between her and the ground.
void TheDeep::draw_things(Graphics& graphics, const TiltedCamera& camera, double time) const {
    const Graphics::Plain plain = graphics.plain();
    struct Place { double x, y, z; };
    const auto face = [&](const Place (&at)[4], const Colour& colour, float light) {
        const float lost = static_cast<float>(thick(-(at[0].z + at[2].z) / 2));
        const uint32_t shown = packed(both(colour, around_ + sun_ * 0.25f) * (light * (1 - lost)) + haze_ * lost);
        Vertex* const corner = graphics.quads(1, plain.texture);
        for (int i = 0; i < 4; i++) {
            const TiltedCamera::Point to = camera.project(kCorner.x + at[i].x, kCorner.y + at[i].y, at[i].z);
            corner[i] = {static_cast<float>(to.x), static_cast<float>(to.y), shown, plain.u, plain.v};
        }
    };
    // The eye is in the south and above, so only the top, the south side and one of the others are seen.
    const double eye = camera.eye().x - kCorner.x;
    const auto box = [&](double left, double up, double right, double down, double low, double top, const Colour& colour) {
        if (eye > right) face({{right, up, top}, {right, down, top}, {right, down, low}, {right, up, low}}, colour, 0.62f);
        if (eye < left) face({{left, up, top}, {left, down, top}, {left, down, low}, {left, up, low}}, colour, 0.62f);
        face({{left, down, top}, {right, down, top}, {right, down, low}, {left, down, low}}, colour, 0.75f);
        face({{left, up, top}, {right, up, top}, {right, down, top}, {left, down, top}}, colour, 1.35f);
    };
    const Colour wood{1.05f, 0.92f, 0.70f}, dark{0.40f, 0.33f, 0.27f}, hull{0.95f, 0.50f, 0.30f};
    constexpr double kSmall = 0.42, kTop = -kFirst + 15 * kSmall, kWide = 9 * kSmall;
    const double x = 1503, y = coast(x) + first_shore(x) / 0.88 - 62 * kSmall;  // It reaches past the end of the shore.
    for (int i = 0; i < 5; i++) for (const double side : {-1.0, 1.0}) {
        // The first posts stand on the shore. The others stood in the water, and end in the air.
        const double down = y + (4 + i * 24) * kSmall, low = i < 3 ? -kFirst : kTop - (34 + 9 * hash(i, side)) * kSmall;
        box(x + side * (kWide - 0.6) - 0.6, down - 0.6, x + side * (kWide - 0.6) + 0.6, down + 0.6, low, kTop + 1.5, dark);
    }
    for (int i = 0; i < 18; i++) {
        if (i == 11 || i == 15) continue;  // Two boards are gone.
        const double down = y + i * 6 * kSmall;
        box(x - kWide, down, x + kWide, down + 4.8 * kSmall, kTop - 0.7, kTop, wood * static_cast<float>(0.88 + 0.24 * hash(i, 3)));
    }
    // What has broken off above lies below.
    for (int i = 0; i < 11; i++) {
        const double at_x = 1556 + 62 * hash(i, 21), at_y = coast(at_x) + 6 + 34 * hash(i, 22), wide = 4 + 11 * hash(i, 23) * hash(i, 24), deep = wide * (0.5 + 0.5 * hash(i, 25));
        box(at_x - wide, at_y - deep, at_x + wide, at_y + deep, -kFirst, -kFirst + 5 + 12 * hash(i, 26), Colour{0.40f, 0.35f, 0.29f} * static_cast<float>(0.8 + 0.3 * hash(i, 27)));
    }
    const auto boat = [&](double at_x, double at_y, double turn) {
        constexpr int kParts = 8;
        const double c = std::cos(turn), s = std::sin(turn);
        const auto rim = [&](double t, double side, double wide, double z) {
            const double far = (t - 0.5) * 46 * kSmall, half = kSmall * wide * std::pow(std::max(0.0, 1 - std::pow(std::fabs(2 * t - 1), 2.4)), 0.8);
            return Place{at_x + c * far + s * side * half, at_y + s * far - c * side * half, -kFirst + z * kSmall};
        };
        for (const double side : {1.0, -1.0}) for (int i = 0; i < kParts; i++) {
            const double a = static_cast<double>(i) / kParts, b = static_cast<double>(i + 1) / kParts;
            face({rim(a, side, 11, 9), rim(b, side, 11, 9), rim(b, side, 9, 0), rim(a, side, 9, 0)}, dark, 0.7f);
        }
        for (int i = 0; i < kParts; i++) {
            const double a = static_cast<double>(i) / kParts, b = static_cast<double>(i + 1) / kParts;
            face({rim(a, -1, 9, 9), rim(b, -1, 9, 9), rim(b, 1, 9, 9), rim(a, 1, 9, 9)}, hull, 1.5f);
            face({rim(a, -1, 6, 9), rim(b, -1, 6, 9), rim(b, 1, 6, 9), rim(a, 1, 6, 9)}, dark, 0.8f);
        }
        for (const double t : {0.35, 0.62}) face({rim(t, -1, 8, 9), rim(t + 0.1, -1, 8, 9), rim(t + 0.1, 1, 8, 9), rim(t, 1, 8, 9)}, wood, 1.2f);
    };
    boat(x - 17, y + 12, 1.15), boat(x + 19, y + 4, 1.9), boat(x + 41, y - 9, 0.3);
    const auto rope = [&](const Place& from, const Place& to) {
        for (int i = 0; i < 6; i++) {
            const auto at = [&](int n, double more) {
                const double t = n / 6.0;
                return Place{lerp(from.x, to.x, t), lerp(from.y, to.y, t) + more, lerp(from.z, to.z, t) - 10 * t * (1 - t)};
            };
            face({at(i, 0), at(i + 1, 0), at(i + 1, 0.6), at(i, 0.6)}, {0.90f, 0.82f, 0.64f}, 1.3f);
        }
    };
    rope({x - 13, y + 21, -kFirst + 4}, {x - kWide, y + 24, kTop + 1}), rope({x + 16, y + 13, -kFirst + 4}, {x + kWide, y + 18, kTop + 1});
    for (int i = 0; i < 9; i++) {
        const double own = hash(i, 4), speed = 0.34 + 0.10 * hash(i, 5), at = time * speed + 0.55 * i + 2.2 * own, wide = 62 + 34 * own;
        const double at_x = 1462 + 1.5 * wide * std::cos(at), at_y = 668 + wide * 0.62 * std::sin(at), z = -150 - 26 * i * 0.6 - 12 * std::sin(0.7 * at);
        const double fx = -1.5 * std::sin(at), fy = 0.62 * std::cos(at), far = length(fx, fy), ax = fx / far, ay = fy / far;
        const double beat = std::sin(time * (7 + 2 * own) + 5 * i) * smooth(-0.3, 0.4, std::sin(time * 0.8 + i)), lift = 1.6 + 3.2 * beat;  // It glides for a while, and then it beats.
        for (const double side : {-1.0, 1.0}) {
            const auto wing = [&](double ahead, double beside, double up) { return Place{at_x + ax * ahead - ay * side * beside, at_y + ay * ahead + ax * side * beside, z + up}; };
            const Place body = wing(1.3, 0, 0), tail = wing(-1.1, 0, 0), bend = wing(1.9, 2.6, 0.7 * lift), behind = wing(0.5, 2.6, 0.7 * lift), tip = wing(-0.9, 6.2, lift);
            face({bend, tip, tip, behind}, {1, 0.97f, 0.90f}, side > 0 ? 1.7f : 1.35f);
            face({body, bend, behind, tail}, {1, 0.97f, 0.90f}, side > 0 ? 1.7f : 1.35f);
        }
    }
}

}  // namespace reclaim
