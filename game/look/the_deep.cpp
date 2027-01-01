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
float coast(float x) {
    return 640.0 - 205.0 * smoothstep(860.0, 1130.0, x) + 108.0 * bump((x - 1490.0) / 175.0) - 46.0 * bump((x - 2130.0) / 75.0)
         + 7.0 * sin(x * 0.021 + 0.6) + 4.0 * sin(x * 0.057);
}
float west(float y) { return 250.0 + 16.0 * sin(y * 0.017 + 0.4) + 5.0 * sin(y * 0.051); }
float beyond(vec2 p) {
    float a = p.y - coast(p.x), b = west(p.y) - p.x, h = clamp(0.5 + 0.5 * (a - b) / 90.0, 0.0, 1.0);
    return mix(b, a, h) + 90.0 * h * (1.0 - h);
}
// So far beyond the rim each shore ends. Where that is below 0 the first one has broken off.
vec4 ends(vec2 p) {
    float one = 50.0 + 32.0 * sin(p.x * 0.0123 + p.y * 0.006 - 20.5) + 10.0 * sin(p.x * 0.037 + 2.0);
    float two = max(one, 0.0) + 46.0 + 30.0 * sin(p.x * 0.017 - p.y * 0.009 + 1.0);
    float three = two + 44.0 + 26.0 * sin(p.x * 0.011 + 4.0);
    return vec4(one, two, three, three + 40.0 + 22.0 * sin(p.x * 0.014 + 2.2));
}
const vec4 kDeep = vec4(225.0, 480.0, 850.0, 1350.0);
float ground(vec2 p) {
    float d = beyond(p);
    vec4 end = ends(p);
    return d <= 0.0 ? 0.0 : d <= end.x ? -kDeep.x : d <= end.y ? -kDeep.y : d <= end.z ? -kDeep.z : d <= end.w ? -kDeep.w : -3000.0;
}
// Layers of stone: some stand out.
float layers(vec2 p, float z) { return 5.0 * noise(vec2((p.x + p.y) / 60.0, z / 15.0)) + 3.0 * noise(vec2((p.x - p.y) / 9.0, z / 30.0)) - 3.5; }
float thick(float z) { return 1.0 - exp(-pow(max(-z, 0.0) / 560.0, 1.5)); }

void main() {
    vec3 eye = vec3(u_East.x, u_South.x, u_Up.x);
    vec3 ray = vec3(u_East.y + u_East.z * v_Place.x + u_East.w * v_Place.y, u_South.y + u_South.z * v_Place.x + u_South.w * v_Place.y,
                    u_Up.y + u_Up.z * v_Place.x + u_Up.w * v_Place.y);
    vec2 step_ = ray.xy / ray.z;
    vec2 here = eye.xy - step_ * eye.z;
    float out_ = beyond(here) + 3.0 * noise(here / 7.0) - 1.5;
    if (out_ <= -1.0) discard;
    float top = 0.0, last = 0.0, z = -3000.0;
    bool is_wall = false, is_floor = false;
    for (int k = 0; k < 4; k++) {
        float bottom = k == 0 ? -kDeep.x : k == 1 ? -kDeep.y : k == 2 ? -kDeep.z : -kDeep.w;
        float above = top;
        for (int s = 1; s <= 7; s++) {
            float at = mix(top, bottom, float(s) / 7.0);
            vec2 p = here + step_ * at;
            vec4 end = ends(p);
            float edge = k == 0 ? 0.0 : k == 1 ? end.x : k == 2 ? end.y : end.z;
            if (beyond(p) - max(edge, 0.0) + layers(p, at) <= 0.0) {
                float below = at;
                for (int i = 0; i < 6; i++) {
                    float half_ = 0.5 * (above + below);
                    p = here + step_ * half_;
                    end = ends(p);
                    edge = k == 0 ? 0.0 : k == 1 ? end.x : k == 2 ? end.y : end.z;
                    if (beyond(p) - max(edge, 0.0) + layers(p, half_) <= 0.0) below = half_; else above = half_;
                }
                z = below;
                last = (z - bottom) / (top - bottom);
                is_wall = true;
                break;
            }
            above = at;
        }
        if (is_wall) break;
        vec2 q = here + step_ * bottom;
        vec4 end = ends(q);
        if (beyond(q) <= (k == 0 ? end.x : k == 1 ? end.y : k == 2 ? end.z : end.w)) {
            z = bottom;
            is_floor = true;
            last = beyond(q) - max(k == 0 ? 0.0 : k == 1 ? end.x : k == 2 ? end.y : end.z, 0.0);
            break;
        }
        top = bottom;
    }
    vec2 p = here + step_ * z;
    vec3 colour = u_Haze;
    if (is_wall || is_floor) {
        vec3 up = vec3(0.0, 0.0, 1.0);
        vec3 stone = mix(vec3(0.50, 0.44, 0.36), vec3(0.58, 0.53, 0.44), noise(p / 5.0));
        float open = 1.0;
        if (is_wall) {
            vec2 to = vec2(beyond(p + vec2(3.0, 0.0)) - beyond(p - vec2(3.0, 0.0)), beyond(p + vec2(0.0, 3.0)) - beyond(p - vec2(0.0, 3.0)));
            up = vec3(normalize(to), 0.0);
            float band = noise(vec2((p.x + p.y) / 90.0, z / 15.0));
            stone = mix(vec3(0.34, 0.27, 0.22), vec3(0.74, 0.61, 0.46), band) * (0.82 + 0.36 * noise(vec2((p.x - p.y) / 5.0, z / 9.0)));
            open = 0.45 + 0.55 * smoothstep(0.0, 0.5, last);
        } else {
            open = 0.55 + 0.45 * smoothstep(0.0, 34.0, last);
        }
        float shine = max(dot(up, u_Way), 0.0);
        if (shine > 0.0 && u_Way.z > 0.05) {
            for (int i = 1; i <= 18; i++) {
                float high = z + (-z) * (float(i) - 0.5) / 18.0;
                if (high < ground(p + up.xy * 4.0 + u_Way.xy / u_Way.z * (high - z))) { shine = 0.0; break; }
            }
        }
        colour = stone * (u_Around * open + u_Sun * shine);
        colour = mix(colour, u_Haze, thick(z));
    }
    // Long clouds at three depths. They drift, and one after the other slides past.
    for (int i = 2; i >= 0; i--) {
        float at = i == 0 ? -170.0 : i == 1 ? -400.0 : -720.0;
        if (z > at) continue;
        vec2 q = here + step_ * at;
        float cloud = smoothstep(0.46, 0.78, clouds(vec2(q.x / 210.0 - u_Time * 0.020, q.y / 95.0 + u_Time * 0.008 + float(i) * 9.0)));
        cloud *= smoothstep(4.0, 60.0, beyond(q));
        colour = mix(colour, u_Haze * 1.18, cloud * (i == 0 ? 0.16 : i == 1 ? 0.34 : 0.5));
    }
    gl_FragColor = vec4(colour, smoothstep(-1.0, 0.4, out_));
})";

Colour both(const Colour& a, const Colour& b) { return {a.red * b.red, a.green * b.green, a.blue * b.blue}; }
double bump(double t) { return std::exp(-t * t); }
double thick(double deep) { return 1 - std::exp(-std::pow(std::max(deep, 0.0) / 560, 1.5)); }
uint32_t packed(const Colour& colour) {
    const auto byte = [](float part) { return static_cast<uint32_t>(std::lrint(255 * std::clamp(part, 0.0f, 1.0f))); };
    return 0xff000000u | byte(colour.blue) << 16 | byte(colour.green) << 8 | byte(colour.red);
}

}  // namespace

// The same numbers stand in the shader.
double TheDeep::coast(double x) {
    return 640 - 205 * smooth(860, 1130, x) + 108 * bump((x - 1490) / 175) - 46 * bump((x - 2130) / 75) + 7 * std::sin(x * 0.021 + 0.6) + 4 * std::sin(x * 0.057);
}

double TheDeep::west(double y) { return 250 + 16 * std::sin(y * 0.017 + 0.4) + 5 * std::sin(y * 0.051); }

double TheDeep::beyond(double x, double y) {
    x -= kCorner.x, y -= kCorner.y;
    const double a = y - coast(x), b = west(y) - x, h = clamp(0.5 + 0.5 * (a - b) / 90, 0, 1);
    return lerp(b, a, h) + 90 * h * (1 - h);
}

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
    draw_stage(graphics, camera);
}

// A landing stage for a lake that is gone, with one boat below it, as plain boxes: nothing else down there says so quickly how large a person is, and that somebody was there.
void TheDeep::draw_stage(Graphics& graphics, const TiltedCamera& camera) const {
    const Graphics::Plain plain = graphics.plain();
    struct Place { double x, y, z; };
    const auto face = [&](const Place (&at)[4], const Colour& colour, float light) {
        const double deep = -(at[0].z + at[2].z) / 2;
        const float lost = static_cast<float>(thick(deep));
        const uint32_t shown = packed(both(colour, around_ + sun_ * 0.25f) * (light * (1 - lost)) + haze_ * lost);
        Vertex* const corner = graphics.quads(1, plain.texture);
        for (int i = 0; i < 4; i++) {
            const TiltedCamera::Point to = camera.project(kCorner.x + at[i].x, kCorner.y + at[i].y, at[i].z);
            corner[i] = {static_cast<float>(to.x), static_cast<float>(to.y), shown, plain.u, plain.v};
        }
    };
    // The eye is in the south and above, so only the top, the south side and one of the others are seen.
    const double eye = camera.places(camera.width(), camera.height()).at[0][0] - kCorner.x;
    const auto box = [&](double left, double up, double right, double down, double low, double top, const Colour& colour) {
        if (eye > right) face({{right, up, top}, {right, down, top}, {right, down, low}, {right, up, low}}, colour, 0.62f);
        if (eye < left) face({{left, up, top}, {left, down, top}, {left, down, low}, {left, up, low}}, colour, 0.62f);
        face({{left, down, top}, {right, down, top}, {right, down, low}, {left, down, low}}, colour, 0.75f);
        face({{left, up, top}, {right, up, top}, {right, down, top}, {left, down, top}}, colour, 1.35f);
    };
    const Colour wood{0.72f, 0.62f, 0.48f}, dark{0.50f, 0.42f, 0.33f}, hull{0.62f, 0.40f, 0.30f};
    constexpr double kTop = -kFirst + 15, kWide = 9;
    const double x = kStage.x, y = kStage.y;
    for (int i = 0; i < 4; i++) for (const double side : {-1.0, 1.0}) {
        // The first posts stand on the shore. The others stood in the water, and end in the air.
        const double down = y + 4 + i * 27, low = i < 2 ? -kFirst : kTop - 26 - 9 * hash(i, side);
        box(x + side * (kWide - 1.5) - 1.5, down - 1.5, x + side * (kWide - 1.5) + 1.5, down + 1.5, low, kTop, dark);
    }
    for (int i = 0; i < 15; i++) {
        if (i == 9 || i == 12) continue;  // Two boards are gone.
        const double down = y + i * 6;
        box(x - kWide, down, x + kWide, down + 4.8, kTop - 1.5, kTop, wood * static_cast<float>(0.88 + 0.24 * hash(i, 3)));
    }
    // The boat lies on the shore beside it, on its keel and leaning a little. Its rope still goes up to a post.
    const double at_x = x - 38, at_y = y - 2;
    constexpr int kParts = 10;
    const auto rim = [&](double t, double side, double wide, double z) {
        const double along = (t - 0.5) * 46, half = wide * std::pow(std::max(0.0, 1 - std::pow(std::fabs(2 * t - 1), 2.4)), 0.8);
        return Place{at_x + 0.45 * along + 0.9 * side * half, at_y + 0.9 * along - 0.45 * side * half, -kFirst + z + 1.5 * side};
    };
    for (const double side : {1.0, -1.0}) for (int i = 0; i < kParts; i++) {
        const double a = static_cast<double>(i) / kParts, b = static_cast<double>(i + 1) / kParts;
        face({rim(a, side, 9, 9), rim(b, side, 9, 9), rim(b, side, 5, 0), rim(a, side, 5, 0)}, hull, side < 0 ? 0.95f : 0.7f);
    }
    for (int i = 0; i < kParts; i++) {
        const double a = static_cast<double>(i) / kParts, b = static_cast<double>(i + 1) / kParts;
        face({rim(a, -1, 9, 9), rim(b, -1, 9, 9), rim(b, 1, 9, 9), rim(a, 1, 9, 9)}, hull, 1.3f);
        face({rim(a, -1, 7, 8.5), rim(b, -1, 7, 8.5), rim(b, 1, 7, 8.5), rim(a, 1, 7, 8.5)}, dark, 0.7f);
    }
    for (const double t : {0.35, 0.65}) face({rim(t, -1, 8, 9), rim(t + 0.07, -1, 8, 9), rim(t + 0.07, 1, 8, 9), rim(t, 1, 8, 9)}, wood, 1.3f);
    const Place from = rim(0.98, 0, 0, 9), to{x - kWide, y + 31, kTop + 1};
    for (int i = 0; i < 8; i++) {
        const auto rope = [&](int n, double more) {
            const double t = n / 8.0;
            return Place{lerp(from.x, to.x, t), lerp(from.y, to.y, t) + more, lerp(from.z, to.z, t) - 7 * 4 * t * (1 - t)};
        };
        face({rope(i, 0), rope(i + 1, 0), rope(i + 1, 1.1), rope(i, 1.1)}, {0.85f, 0.78f, 0.62f}, 1.2f);
    }
}

}  // namespace reclaim
