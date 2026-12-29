#include "game/look/sky.h"

#include <algorithm>
#include <cmath>

namespace reclaim {

using namespace beyond;

namespace {

// Noon, in the order of the members of Mood (view/mood.cpp). On the open heath nothing keeps the light away, so the sun is not as strong as in the village.
constexpr Mood kDryNoon = {{0.35f, 0.44f, 0.60f}, {1.60f, 1.44f, 1.12f},
    {0.10f, 0.08f, 0.07f}, {0.11f, 0.11f, 0.16f},
    {0.80f, 0.78f, 0.70f}, 0.09f, {1.00f, 0.90f, 0.66f}, 0.08f,
    {0.96f, 0.98f, 1.06f}, {1.06f, 1.00f, 0.93f},
    1.02f, 0.60f, 0, 0, 0.24f, 0, 1, 0, 0.88f, 0.32f, 1.04f, 0.6f, 0, 0.5f, 0.5f, 1, 0, {1, 1, 1}, {1.06f, 0.92f, 1.18f}, 1, {0.42f, 0.43f, 0.37f}};
// With water the air is clear, and the green throws some of its light back.
constexpr Mood kAwakeNoon = {{0.32f, 0.44f, 0.58f}, {1.70f, 1.52f, 1.10f},
    {0.10f, 0.09f, 0.08f}, {0.10f, 0.12f, 0.15f},
    {0.76f, 0.82f, 0.72f}, 0.07f, {1.00f, 0.92f, 0.62f}, 0.14f,
    {0.95f, 0.98f, 1.05f}, {1.06f, 1.01f, 0.91f},
    1.03f, 0.75f, 0, 0, 0.26f, 0, 1, 0, 0.92f, 0.32f, 1.10f, 0.6f, 0, 0.5f, 0.5f, 1, 0, {1, 1, 1}, {1.02f, 0.96f, 1.16f}, 1, {0.36f, 0.46f, 0.33f}};
constexpr Mood kHomeNoon = {{0.36f, 0.42f, 0.56f}, {1.52f, 1.30f, 0.96f},
    {0.10f, 0.08f, 0.07f}, {0.12f, 0.10f, 0.14f},
    {0.82f, 0.74f, 0.64f}, 0.11f, {1.00f, 0.86f, 0.60f}, 0.10f,
    {0.96f, 0.98f, 1.06f}, {1.06f, 1.00f, 0.93f},
    1.02f, 0.55f, 0, 0, 0.18f, 0, 1, 0, 0.88f, 0.34f, 1.00f, 0.6f, 0, 0.5f, 0.5f, 1, 0, {1, 1, 1}, {1.04f, 0.94f, 1.14f}, 1, {0.40f, 0.38f, 0.33f}};

Colour tint(const Colour& a, const Colour& b, float part) { return a * (1 - part) + b * part; }

// The clock of the rules, and what time that is. Its night is from 0.49 to 1, and nobody waits half an hour for the evening.
constexpr struct {
    double clock, hours;
} kHours[] = {{0, 6.25}, {0.05, 7.6}, {0.25, 12}, {0.40, 16.6}, {0.49, 19.0}, {0.55, 20.3}, {0.60, 21.3}, {0.90, 27.9}, {0.95, 29.2}, {1, 30.25}};

// Every hour has an order of light of its own, so that one knows it without its colour (docs/research/light.md). Few trees stand on the heath: what keeps the sun
// from it are the clouds, what stands alone, and the walls of what was dug. All colours of an hour are in hours.cpp, this is what our land adds to them.
struct Order {
    double hours;
    float clouds, from, till, edge;  // so much of the main light they take, and how dense they have to be for it (Mood::clouds_from). A half of the ground is over 0.50
    float in_shade;            // how light level ground looks in the shade of something
    float key, ambient, haze, beams;  // what the hour has of them is multiplied with this,
    float upright;             // and so is what comes from everywhere and from the ground onto what stands
};
constexpr Order kOrders[] = {
    {0, 0.90f, 0.42f, 0.54f, 1, 0.30f, 1.80f, 0.76f, 1, 1, 1},              // Night: the moon comes through holes in the clouds
    {4.5, 0.60f, 0.44f, 0.60f, 0.5f, 0.50f, 1, 0.80f, 1.4f, 1, 0.8f},
    {6.3, 0.88f, 0.44f, 0.56f, 1, 0.34f, 1.10f, 0.72f, 1.6f, 1.6f, 0.8f},   // Morning: the land is still cool and dark, and the first sun lies on some of it
    {8.5, 0.86f, 0.50f, 0.62f, 1, 0.32f, 1.12f, 0.70f, 1.3f, 1.4f, 0.9f},
    {12, 0.90f, 0.56f, 0.70f, 1, 0.30f, 1.18f, 0.64f, 0.9f, 1, 1},          // Noon: shadows are short and hard, and clouds go over the open land
    {15, 0.86f, 0.62f, 0.76f, 1, 0.26f, 1.12f, 0.62f, 1, 1.2f, 1},
    {16.8, 0.80f, 0.80f, 0.92f, 1, 0.20f, 1.12f, 0.56f, 1.1f, 1.6f, 0.8f},  // Late: everything that stands draws a long line over warm ground
    {18.8, 0.70f, 0.76f, 0.94f, 0.8f, 0.24f, 1.05f, 0.62f, 1.3f, 1.3f, 0.6f},
    {19.6, 0.95f, 0.30f, 0.66f, 0.15f, 0.60f, 1.70f, 0.50f, 1.4f, 1, 0.30f}, // Dusk: no sun and no edges. What is left of the light goes from one side to the other
    {20.4, 0.90f, 0.30f, 0.66f, 0.15f, 0.60f, 1.60f, 0.62f, 1.3f, 1, 0.35f},
    {21.3, 0.90f, 0.42f, 0.54f, 1, 0.30f, 1.80f, 0.76f, 1, 1, 1},
};

Order order_at(double hours) {
    hours = std::fmod(hours, 24);
    size_t next = 1;
    while (next < std::size(kOrders) && kOrders[next].hours <= hours) next++;
    const Order &a = kOrders[next - 1], &b = kOrders[next % std::size(kOrders)];
    const double end = next < std::size(kOrders) ? b.hours : 24;
    const float part = static_cast<float>(smooth(0, 1, (hours - a.hours) / (end - a.hours)));
    const auto between = [&](float Order::*which) { return a.*which + (b.*which - a.*which) * part; };
    return {hours, between(&Order::clouds), between(&Order::from), between(&Order::till), between(&Order::edge), between(&Order::in_shade), between(&Order::key), between(&Order::ambient), between(&Order::haze), between(&Order::beams), between(&Order::upright)};
}

}  // namespace

double hours_of(double clock) {
    clock = clamp(clock, 0, 1);
    for (size_t i = 1; i < std::size(kHours); i++) {
        if (clock <= kHours[i].clock) return lerp(kHours[i - 1].hours, kHours[i].hours, (clock - kHours[i - 1].clock) / (kHours[i].clock - kHours[i - 1].clock));
    }
    return kHours[0].hours;
}

namespace {

Sky sky_at(const Rules& state, double clock, double dark, const Shower& shower) {
    Sky sky;
    double hours;
    if (state.is_home()) {
        // At home there is no clock, only an afternoon, the evening of the same day, and a morning in the autumn.
        sky.noon = kHomeNoon;
        hours = state.autumn ? 7.4 : lerp(15.8, 21.0, clamp(dark / 0.8, 0, 1));
        if (state.autumn) {
            // Clear, cold and early, the most beautiful morning of the year. The sun has just come over the hills, the shade is blue, and a little mist lies in the grass.
            sky.noon.key = {1.20f, 1.42f, 1.36f}, sky.noon.ambient = {0.32f, 0.48f, 0.82f};
            sky.noon.haze_strength = 0.06f, sky.noon.haze = {0.55f, 0.80f, 1.15f}, sky.noon.mist = 0.34f;
            sky.noon.brighter = {1.00f, 1.00f, 1.00f};
        } else {
            // In the evening the sun is warm and the shade is cool, or a fire could not stand out from it.
            const float late = static_cast<float>(smooth(0.15, 0.5, dark));
            sky.noon.ambient = tint(sky.noon.ambient, Colour{0.38f, 0.56f, 1.00f}, late);
            sky.noon.key = tint(sky.noon.key, Colour{0.80f, 0.84f, 0.90f}, late);
            sky.noon.haze = tint(sky.noon.haze, Colour{0.55f, 0.74f, 1.10f}, late);
            sky.noon.haze_strength *= 1 - 0.4f * late;
            sky.noon.brighter = tint(sky.noon.brighter, Colour{1.00f, 1.00f, 1.02f}, late);
        }
    } else {
        const double much = state.awake ? smooth(0.1, 1.3, state.wake) : 0;
        sky.noon = mix(kDryNoon, kAwakeNoon, static_cast<float>(much));
        hours = hours_of(clock);
        const double from_noon = std::fabs(std::fmod(hours, 24) - 13);
        // In the first and in the last light it lies between the plants (view/ground_fog.h). While the land is dry there is none to rise.
        sky.noon.mist = static_cast<float>(much * smooth(5.2, 7.2, from_noon) * (1 - static_cast<double>(shower.rain)));
        // In front of a shower the clouds close, and their edges go.
        const Order order = order_at(hours);
        const float open = static_cast<float>(1 - smooth(0.35, 0.9, static_cast<double>(shower.clouds)));
        const auto now = [&](float usual, float mine) { return usual + (mine - usual) * open; };
        sky.noon.clouds = now(sky.noon.clouds, order.clouds), sky.noon.clouds_from = order.from, sky.noon.clouds_till = order.till, sky.noon.clouds_steps = order.edge, sky.noon.clouds_wide = kCloudsWide;
        sky.noon.in_shade = now(sky.noon.in_shade, order.in_shade);
        sky.noon.key = sky.noon.key * now(1, order.key), sky.noon.ambient = sky.noon.ambient * now(1, order.ambient);
        sky.noon.ground = sky.noon.ground * now(1, order.upright), sky.noon.walls *= now(1, order.upright);
        sky.noon.haze_strength *= order.haze, sky.noon.beam_strength *= order.beams;
    }
    sky.noon.wind = static_cast<float>(0.15 + 0.95 * state.wind.strong);
    sky.hour = hour_at(hours, shower);
    return sky;
}

}  // namespace

Sky sky_of(const Rules& state) { return sky_at(state, state.clock, state.dark, {static_cast<float>(state.clouds), static_cast<float>(state.rain), static_cast<float>(state.wet)}); }

Sky sky_of_map(const Rules& state) {
    constexpr double kAfternoon = 0.33;  // on the clock of the rules
    Sky sky = sky_at(state, kAfternoon, 0, {0, 0, 0});
    sky.noon.clouds = 0;
    return sky;
}

}  // namespace reclaim
