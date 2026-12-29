#include "game/look/lookout.h"

#include <algorithm>
#include <array>
#include <cmath>

#include "game/rules/numbers.h"

namespace reclaim {

using namespace beyond;

namespace {

uint32_t packed(const Colour& colour) {
    const auto byte = [](float part) { return static_cast<uint32_t>(std::lrint(255 * std::clamp(part, 0.0f, 1.0f))); };
    return 0xff000000u | byte(colour.blue) << 16 | byte(colour.green) << 8 | byte(colour.red);
}

Colour mixed(const Colour& a, const Colour& b, double part) { return a * static_cast<float>(1 - part) + b * static_cast<float>(part); }

// A chain of hills or mountains: so far north of the land, so high, so wide one of them, and how much air lies before it. The nearest is grown over.
struct Chain {
    double away, high, wide, air;
    int salt;
    bool is_grown;
};
constexpr Chain kChains[] = {{3400, 900, 620, 0.80, 11, false}, {2300, 520, 430, 0.62, 12, false}, {1300, 230, 300, 0.40, 13, false}, {620, 54, 210, 0.20, 14, true}};

double crest(const Chain& chain, double x) {
    const double broad = noise(x / chain.wide, 1, chain.salt), fine = noise(x / chain.wide * 3.1, 2, chain.salt), rough = noise(x / chain.wide * 9, 3, chain.salt);
    if (chain.is_grown) return chain.high * (0.35 + 0.65 * broad + 0.22 * rough);
    // Sharp on top, as rock is.
    return chain.high * (0.30 + 0.72 * (1 - std::fabs(2 * broad - 1)) * (0.75 + 0.5 * fine) + 0.10 * (rough - 0.5));
}

}  // namespace

TiltedCamera lifted(const TiltedCamera& usual, const Gaze& gaze, double x, double y, double ground) {
    TiltedCamera::Shot shot;
    const double aspect = usual.width() / usual.height();
    shot.x = x, shot.y = y - gaze.ahead, shot.z = ground + 20;
    shot.away = gaze.away, shot.tilt = 90 - gaze.down;
    shot.height = gaze.high, shot.width = gaze.high * aspect;
    shot.north = -40, shot.south = y + 260, shot.crowns = y + 340;
    TiltedCamera far;
    far.take(shot);
    return TiltedCamera::between(usual, far, smooth(0, 1, gaze.part));
}

void draw_far_land(Graphics& graphics, const TiltedCamera& camera, const Hour& hour, double width, double height, bool is_awake) {
    const Graphics::Plain plain = graphics.plain();
    const double wide = camera.width(), high = camera.height();
    const auto quad = [&](const std::array<TiltedCamera::Point, 4>& at, const std::array<uint32_t, 4>& colours) {
        Vertex* const corner = graphics.quads(1, plain.texture);
        for (size_t i = 0; i < 4; i++) corner[i] = {static_cast<float>(at[i].x), static_cast<float>(at[i].y), colours[i], plain.u, plain.v};
    };
    // Low over the hills the sky is light, and above it deep.
    const double middle = camera.x + wide / 2, level = std::clamp(camera.project(middle, -60000, 0).y, -high, high);
    const Colour low = hour.horizon, up = hour.zenith;
    constexpr int kBands = 8;
    for (int i = 0; i < kBands; i++) {
        const double top = level - high * (1 - i / static_cast<double>(kBands)), bottom = level - high * (1 - (i + 1) / static_cast<double>(kBands));
        const auto tone = [&](double row) { return packed(mixed(low, up, std::pow(std::clamp((level - row) / high, 0.0, 1.0), 0.6))); };
        quad({{{0, top, 1}, {wide, top, 1}, {wide, bottom, 1}, {0, bottom, 1}}}, {tone(top), tone(top), tone(bottom), tone(bottom)});
    }
    const LightThere light = light_beside_noon(hour);
    const float bright = 0.62f * std::clamp((light.key.red + light.key.green + light.key.blue) / 3, 0.10f, 1.0f) + 0.06f;
    const Colour rock = Colour{0.40f, 0.36f, 0.34f} * bright, lit = Colour{0.66f, 0.54f, 0.42f} * bright;
    const Colour plain_dry{0.52f, 0.43f, 0.27f}, plain_green{0.27f, 0.36f, 0.18f}, land = (is_awake ? plain_green : plain_dry) * bright;
    // The air lies low: the farther something is the more of it, and always more at its foot than on its top.
    const auto air_on_ground = [](double y) { return 0.86 * smooth(100, -2300, y); };
    // The land goes on around the heath, up to the foot of the mountains, with dry places and grown ones.
    constexpr double kSides = 6000, kNorth = -3600;
    constexpr int kRows = 22, kColumns = 60;
    const auto row_at = [&](int row) { return lerp(height, kNorth, 1 - std::pow(1 - row / static_cast<double>(kRows), 1.7)); };
    const auto on_ground = [&](double x, double y) {
        const double patch = noise(x / 340, y / 150, 21) - 0.5 + 0.6 * (noise(x / 120, y / 60, 22) - 0.5);
        return packed(mixed(land * static_cast<float>(1 + 0.75 * patch), low, air_on_ground(y)));
    };
    for (int i = 0; i < kRows; i++) {
        const double near = row_at(i), far = row_at(i + 1);
        for (int k = 0; k < kColumns; k++) {
            const double west = lerp(-kSides, width + kSides, k / static_cast<double>(kColumns)), east = lerp(-kSides, width + kSides, (k + 1) / static_cast<double>(kColumns));
            const std::array<TiltedCamera::Point, 4> at{camera.project(west, far, -2), camera.project(east, far, -2), camera.project(east, near, -2), camera.project(west, near, -2)};
            if (std::max(at[1].x, at[2].x) < 0 || std::min(at[0].x, at[3].x) > wide) continue;
            quad(at, {on_ground(west, far), on_ground(east, far), on_ground(east, near), on_ground(west, near)});
        }
    }
    const double sun = static_cast<double>(hour.sun.way[0]);
    for (const Chain& chain : kChains) {
        const double half = (chain.away + 900) * 1.3, step = chain.wide / 14, north = -chain.away;
        const double first = std::floor((middle - half) / step) * step;
        const Colour dark = chain.is_grown ? land * 0.55f : rock, light_side = chain.is_grown ? land * 1.15f : lit;
        constexpr int kDown = 5;
        // The colour of a place on a slope. A side that looks to the sun is light, and ridges run down from the top to both sides.
        const auto on_slope = [&](double x, double top, double down) {
            const double lean = (crest(chain, x - step) - crest(chain, x + step)) / (2 * step);
            const double ridge = noise(x / chain.wide * 5 + 1.4 * down, 2.2 * down, chain.salt + 40) - noise(x / chain.wide * 5 - 1.4 * down, 2.2 * down, chain.salt + 41);
            const double turned = std::clamp(0.5 + 0.8 * sun * lean + 0.75 * ridge * smooth(0, 0.3, down), 0.0, 1.0);
            const double rise = top * (1 - down) / chain.high;
            return packed(mixed(mixed(dark, light_side, turned), low, std::max(chain.air, lerp(air_on_ground(north), chain.air, smooth(0, 0.55, rise)))));
        };
        for (double x = first; x < middle + half; x += step) {
            const double here = crest(chain, x), next = crest(chain, x + step);
            if (camera.project(x + step, north, 0).x < 0 || camera.project(x, north, 0).x > wide) continue;
            for (int i = 0; i < kDown; i++) {
                const double above = i / static_cast<double>(kDown), below = (i + 1) / static_cast<double>(kDown);
                quad({{camera.project(x, north, here * (1 - above)), camera.project(x + step, north, next * (1 - above)), camera.project(x + step, north, next * (1 - below)), camera.project(x, north, here * (1 - below))}}, {on_slope(x, here, above), on_slope(x + step, next, above), on_slope(x + step, next, below), on_slope(x, here, below)});
            }
        }
    }
}

void draw_frame(Graphics& graphics, const TiltedCamera& camera, const Hour& hour, double part) {
    constexpr double kBelow = 0.62, kBeside = 0.40;  // how dark it is right at the edge
    const Graphics::Plain plain = graphics.plain();
    const double wide = camera.width(), high = camera.height();
    const Colour shade = hour.zenith * 0.10f;
    const auto tone = [&](double much) { return (packed(shade) & 0x00ffffffu) | static_cast<uint32_t>(std::lrint(255 * std::clamp(much * part, 0.0, 1.0))) << 24; };
    const auto dark = [&](double x, double y) {
        const double below = kBelow * std::pow(smooth(0.56, 1, y / high), 1.4), beside = kBeside * std::pow(smooth(0.62, 1, std::fabs(2 * x / wide - 1)), 1.5) * smooth(0.12, 0.6, y / high);
        return 1 - (1 - below) * (1 - beside);
    };
    constexpr int kColumns = 32, kRows = 18;
    for (int row = 0; row < kRows; row++) {
        for (int column = 0; column < kColumns; column++) {
            const double left = wide * column / kColumns, right = wide * (column + 1) / kColumns, top = high * row / kRows, bottom = high * (row + 1) / kRows;
            const std::array<Point, 4> at{{{left, top}, {right, top}, {right, bottom}, {left, bottom}}};
            Vertex* const corner = graphics.quads(1, plain.texture);
            for (size_t i = 0; i < 4; i++) corner[i] = {static_cast<float>(at[i].x), static_cast<float>(at[i].y), tone(dark(at[i].x, at[i].y)), plain.u, plain.v};
        }
    }
}

}  // namespace reclaim
