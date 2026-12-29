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

// A chain of mountains: so far north of the land, so high, and how much air lies before it. The nearest is the most broken.
struct Chain {
    double away, high, wide, air;
    int salt;
};
constexpr Chain kChains[] = {{3400, 900, 620, 0.80, 11}, {2300, 520, 430, 0.62, 12}, {1300, 230, 300, 0.40, 13}};

double crest(const Chain& chain, double x) {
    const double broad = noise(x / chain.wide, 1, chain.salt), fine = noise(x / chain.wide * 3.1, 2, chain.salt), rough = noise(x / chain.wide * 9, 3, chain.salt);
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
    // The land goes on around the heath, up to the foot of the mountains.
    constexpr double kSides = 9000, kNorth = -3600;
    constexpr int kRows = 10;
    for (int i = 0; i < kRows; i++) {
        const auto at = [&](int row) { return lerp(height, kNorth, 1 - std::pow(1 - row / static_cast<double>(kRows), 2.0)); };
        const double far = at(i), near = at(i + 1);  // from the south to the north
        const auto tone = [&](double y) { return packed(mixed(land, low, 0.72 * smooth(200, -3000, y))); };
        quad({{camera.project(-kSides, near, -2), camera.project(width + kSides, near, -2), camera.project(width + kSides, far, -2), camera.project(-kSides, far, -2)}}, {tone(near), tone(near), tone(far), tone(far)});
    }
    const double sun = static_cast<double>(hour.sun.way[0]);
    for (const Chain& chain : kChains) {
        const double half = (chain.away + 900) * 1.3, step = chain.wide / 14;
        const double first = std::floor((middle - half) / step) * step;
        for (double x = first; x < middle + half; x += step) {
            const double here = crest(chain, x), next = crest(chain, x + step), north = -chain.away;
            // A slope that looks to the sun is light.
            const double turned = std::clamp(0.5 + 0.9 * sun * (here - next) / step, 0.0, 1.0);
            const Colour face = mixed(mixed(rock, lit, turned), low, chain.air), foot = mixed(face, low, 0.55);
            quad({{camera.project(x, north, here), camera.project(x + step, north, next), camera.project(x + step, north, 0), camera.project(x, north, 0)}}, {packed(face), packed(face), packed(foot), packed(foot)});
        }
    }
}

}  // namespace reclaim
