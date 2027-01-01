#include "game/look/sky.h"
#include "game/look/her_room.h"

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
        hours = state.hour > 0 ? state.hour : state.autumn ? 7.4 : lerp(15.8, 21.0, clamp(dark / 0.8, 0, 1));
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
        if (state.land.comes_slowly) {
            // The first morning with water: clear and cold. The sun is low and nearly white, all shade is blue, and mist stands over what is new there.
            const double hour = std::fmod(hours, 24), days = state.wake;
            const float first = static_cast<float>(smooth(3.5, 5.0, hour) * (1 - smooth(8.0, 10.5, hour)) * smooth(0.3, 0.5, days) * (1 - smooth(1.2, 1.5, days)));
            sky.noon.key = tint(sky.noon.key, Colour{1.16f, 1.44f, 1.50f}, first), sky.noon.ambient = tint(sky.noon.ambient, Colour{0.30f, 0.50f, 0.86f}, first);
            sky.noon.haze = tint(sky.noon.haze, Colour{0.55f, 0.80f, 1.15f}, first), sky.noon.haze_strength += 0.02f * first;
            sky.noon.brighter = tint(sky.noon.brighter, Colour{0.99f, 1.00f, 1.03f}, first);
            sky.noon.mist = std::max(sky.noon.mist, 0.62f * first);
        }
    }
    if (state.is_home()) sky.noon = Hours::mood(state, sky.noon);
    sky.noon.wind = static_cast<float>(0.15 + 0.95 * state.wind.strong);
    sky.hour = hour_at(hours, shower);
    return sky;
}

}  // namespace

Sky sky_of(const Rules& state) { return sky_at(state, state.clock, state.dark, {static_cast<float>(state.clouds), static_cast<float>(state.rain), static_cast<float>(state.wet)}); }

Sky sky_of_map(const Rules& state) {
    constexpr double kAfternoon = 0.33;  // on the clock of the rules
    return sky_at(state, kAfternoon, 0, {0, 0, 0});
}

}  // namespace reclaim
