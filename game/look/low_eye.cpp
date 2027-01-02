// The eye low over the ground (LandView::LowEye): how it comes down, and what it sees behind the land
#include "game/look/land_view.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "game/rules/numbers.h"

namespace reclaim {

using namespace beyond;

// A figure is a picture that stands upright, and its foot is drawn two pixels before its middle. From above that is right. From low down it would float, so it comes
// towards the eye until one sees its foot where the ground is.
void LandView::set_low() {
    constexpr double kFeet = 2, kMost = 8;
    const TiltedCamera::Way eye = scene_.camera.eye(), ahead = scene_.camera.ahead();
    for (Stand& stand : stands_) {
        if (!stand.type->casts) continue;  // what lies flat
        const double far = (stand.middle - static_cast<double>(eye.x)) * static_cast<double>(ahead.x) + (stand.spot.y - static_cast<double>(eye.y)) * static_cast<double>(ahead.y);
        const double down = (static_cast<double>(eye.z) - stand.spot.z) / std::max(far, 1.0), nearer = clamp(kFeet / std::max(down, 0.05) - kFeet, 0, std::min(kMost, std::max(far, 0.0) * 0.3));
        stand.spot.aside -= nearer * static_cast<double>(ahead.x), stand.spot.y -= nearer * static_cast<double>(ahead.y);
    }
}

// Each of the two has a canvas and a lens of its own size, and the low one sees from all sides and by depths.
void LandView::go_low(bool low) {
    drawn_low_ = low;
    shaders_.go_around(low);
    scene_.set_size(low ? low_size_ : usual_size_, low);
    lens_.close();
    const double wide = low ? static_cast<double>(Scene::kHeight) * shown_.width / shown_.height : scene_.camera.width(), high = low ? Scene::kHeight : scene_.camera.height();
    lens_.open(static_cast<int>(std::lround(wide)), static_cast<int>(std::lround(high)));
    if (!low) scene_.atlas.show_beside(most_);
}

void LandView::take_low(const Rules& state) {
    game_view_ = scene_.camera;
    TiltedCamera::Follow eye = low_eye.at;
    eye.aspect = static_cast<double>(shown_.width) / shown_.height;  // A lighter quality may draw on fewer points across.
    eye.z += state.land.height_at(eye.x, eye.y);
    eye.west = 0, eye.north = 0, eye.east = state.land.width, eye.south = state.land.height;
    // The lightest quality has no dust. There the land ends before the first trees, and the plain goes on.
    if (!shaders_.has(ShaderSet::kAroundLens)) {
        constexpr double kAhead = 90;
        const double way = eye.turn * kPi / 180, x = eye.x + kAhead * std::sin(way), y = eye.y - kAhead * std::cos(way);
        if (std::cos(way) > 0.5) eye.north = std::max(eye.north, y);
        if (std::cos(way) < -0.5) eye.south = std::min(eye.south, y);
        if (std::sin(way) > 0.5) eye.east = std::min(eye.east, x);
        if (std::sin(way) < -0.5) eye.west = std::max(eye.west, x);
    }
    if (low_eye.part < 1) {
        TiltedCamera::Follow above = game_view_.as_follow(eye.aspect);
        above.wide = 1;  // That is for the narrow picture of the other game. Ours fills the window already.
        // First it comes nearer and then it sinks, so that it stays this side of the trees.
        const double sinks = above.down + (eye.down - above.down) * low_eye.part * low_eye.part;
        eye = TiltedCamera::between(above, eye, low_eye.part * (2 - low_eye.part));
        eye.down = sinks;
    }
    scene_.camera.take(eye);
    // What stands between the eye and this place would go. Nothing of a scene may, so it is the eye itself.
    const TiltedCamera::Way from = scene_.camera.eye();
    scene_.around_x = static_cast<double>(from.x), scene_.around_y = static_cast<double>(from.y), scene_.around_z = state.land.height_at(eye.x, eye.y);
}

// The sky goes up evenly from the hills, and these lie so far away that nothing of a scene moves them.
void LandView::draw_afar() {
    const TiltedCamera& camera = scene_.camera;
    const Graphics::Plain plain = graphics_.plain();
    graphics_.set_shader(-1);
    graphics_.set_blend_factors(2, 6, 1, 2);
    const auto packed = [](const Colour& of, double much) {
        const auto byte = [&](float part) { return static_cast<uint32_t>(std::lround(255 * clamp(static_cast<double>(part) * much, 0, 1))); };
        return 0xff000000u | byte(of.blue) << 16 | byte(of.green) << 8 | byte(of.red);
    };
    const auto four = [&](double left, double top, double right, double bottom, double right_top, double right_bottom, uint32_t above, uint32_t below) {
        Vertex* const corner = graphics_.quads(1, plain.texture);
        const double across[4] = {left, right, right, left}, down[4] = {top, right_top, right_bottom, bottom};
        for (int i = 0; i < 4; i++) corner[i] = {static_cast<float>(across[i]), static_cast<float>(down[i]), i < 2 ? above : below, plain.u, plain.v};
    };
    constexpr double kFar = 2600;
    constexpr int kColumns = 96, kRows = 12;
    const TiltedCamera::Way eye = camera.eye();
    const double turn = camera.turn() * kPi / 180, ahead_x = std::sin(turn), ahead_y = -std::cos(turn), wide = camera.width(), high = camera.height();
    const auto seen = [&](double aside, double up) {
        return camera.project(static_cast<double>(eye.x) + kFar * (ahead_x - ahead_y * aside), static_cast<double>(eye.y) + kFar * (ahead_y + ahead_x * aside), static_cast<double>(eye.z) + up);
    };
    const double horizon = seen(0, 0).y, top = seen(0, kFar * 0.55).y;
    const Colour low_light = hour_.horizon * 2.2f;
    const auto sky_at = [&](double y) { return mix(low_light, hour_.zenith, static_cast<float>(std::pow(clamp((horizon - y) / std::max(horizon - top, 1.0), 0, 1), 0.55))); };
    for (int i = 0; i < kRows; i++) {
        const double from = high * i / kRows, to = high * (i + 1) / kRows;
        four(0, from, wide, to, from, to, packed(sky_at(from), 1), packed(sky_at(to), 1));
    }
    const auto shines = [&](const Colour& of, double much) { return packed(of, much) & 0xffffffu; };  // It adds light and hides nothing.
    for (int i = 0; i < 1800; i++) {
        // Most of them are faint, and low over the hills the air takes them.
        const double rise = noise(i * 3.17, 9.1, 42), faint = noise(i * 2.7, 4.4, 44), aside = 6.4 * (noise(i * 7.31, 3.7, 41) - 0.5), size = high / 224 * (0.22 + 0.5 * std::pow(faint, 6));
        const TiltedCamera::Point at = seen(aside, kFar * (0.05 + 1.2 * rise));
        const uint32_t light = shines({1, 0.94f, 0.88f}, static_cast<double>(hour_.stars) * smooth(0, 0.3, rise) * (0.12 + 0.88 * std::pow(faint, 3)));
        four(at.x, at.y, at.x + size, at.y + size, at.y, at.y + size, light, light);
    }
    const uint32_t dark = packed(hour_.horizon, static_cast<double>(low_eye.dust_light)), plain_far = dark, plain_near = packed(hour_.horizon, 0.5);
    four(0, horizon, wide, high, horizon, high, plain_far, plain_near);
    const double across = 1.15 * wide / high * 0.5;
    const auto hill = [&](double aside) {
        const double way = camera.turn() / 57.3 + aside;
        return 150 + 90 * noise(way * 5 + 31, 2.2, 45) + 24 * noise(way * 17 + 11, 5.1, 46);
    };
    for (int i = 0; i < kColumns; i++) {
        const double a = across * (2.0 * i / kColumns - 1), b = across * (2.0 * (i + 1) / kColumns - 1);
        const TiltedCamera::Point left = seen(a, hill(a)), right = seen(b, hill(b));
        four(left.x, left.y, right.x, horizon + 0.3, right.y, horizon + 0.3, dark, dark);
    }
    // The fire of the camp, far in the west. The stars go, and this stays.
    const TiltedCamera::Point camp = seen(-0.37, 40);
    const auto glow = [&](double size, double much) {
        constexpr int kParts = 24;
        const auto fades = [](double x) { const double left = 1 - x * x; return left > 0 ? left * left : 0; };
        for (int row = 0; row < kParts; row++) for (int column = 0; column < kParts; column++) {
            const double x = (column + 0.5) * 2 / kParts - 1, one = 2 * size / kParts, left = camp.x + size * (column * 2.0 / kParts - 1);
            const auto at = [&](int of) { const double y = of * 2.0 / kParts - 1; return shines({1, 0.55f, 0.22f}, much * fades(std::sqrt(x * x + y * y))); };
            const double up = camp.y + size * (row * 2.0 / kParts - 1);
            four(left, up, left + one, up + one, up, up + one, at(row), at(row + 1));
        }
    };
    if (low_eye.camp && hour_.stars > 0) glow(high * 0.045, 0.35), glow(high * 0.006, 1);
    graphics_.set_blend_factors(5, 6, 1, 2);
}

}  // namespace reclaim
