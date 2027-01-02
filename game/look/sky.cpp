#include "game/look/sky.h"
#include "game/look/her_room.h"

#include <string>
#include <vector>
#include <cstdlib>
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
    float clouds, from, till, edge;  // so much of the main light they take, how dense they have to be for it, and how much they are single ones (Mood::clouds_from). A half of the ground is over 0.50
    float large;               // 1: few and large ones, 0: more of them and smaller
    float in_shade;            // how light level ground looks in the shade of something
    float upright;             // what comes from everywhere and from the ground onto what stands is multiplied with this
    float haze, beams, low;    // and so is what lies in the air, what falls through it, and what gathers where the ground is low (low_air.h)
    float dust;                // that the wind of the day has lifted, before what stands behind the land
    Colour key, ambient, air;  // So are the main light, that from everywhere, and the colour of the air
};
constexpr Order kOrders[] = {
    // Night: the moon, and few large clouds
    {0, 0.80f, 0.38f, 0.74f, 1, 1, 0.42f, 1, 1, 1, 0.7f, 0.25f, {1.80f, 1.80f, 1.80f}, {1.02f, 1.02f, 1.02f}, {1, 1, 1}},
    {4.5, 0.60f, 0.38f, 0.82f, 0.5f, 1, 0.50f, 0.8f, 1.4f, 1, 1.6f, 0.05f, {1, 1, 1}, {0.80f, 0.80f, 0.80f}, {1, 1, 1}},
    // Morning: the land is still cool and grey, the first sun on it is pale as straw, and the last mist lies where it is low
    {6.3, 0.86f, 0.32f, 0.78f, 1, 0.5f, 0.42f, 0.9f, 1.7f, 1.3f, 2.2f, 0.2f, {0.82f, 1.32f, 1.50f}, {0.90f, 1.10f, 1.28f}, {0.72f, 1.12f, 1.70f}},
    {8.5, 0.86f, 0.32f, 0.78f, 1, 0, 0.44f, 0.9f, 1.3f, 1.2f, 1.2f, 0.4f, {0.96f, 1.22f, 1.34f}, {0.92f, 1.10f, 1.26f}, {0.84f, 1.04f, 1.30f}},
    // Noon: shadows are short and hard, and clouds go over the open land
    {12, 0.88f, 0.32f, 0.78f, 1, 0, 0.46f, 1, 0.9f, 1, 0.5f, 0.8f, {1.12f, 1.10f, 1.06f}, {0.97f, 1.10f, 1.34f}, {1, 1, 1}},
    {15, 0.86f, 0.46f, 0.92f, 1, 0, 0.38f, 1, 1, 1.2f, 0.5f, 0.9f, {1.10f, 1.08f, 1.05f}, {0.82f, 0.88f, 1.06f}, {1, 1, 1}},
    // Late: hardly a cloud, and everything that stands draws a long line over warm ground. The sun is gold and not orange, so that every thing keeps its own colour,
    // and one sees each stone in the shade, which has the grey blue of the sky.
    {16.8, 0.80f, 0.80f, 1.24f, 1, 0, 0.82f, 0.8f, 1.1f, 1.6f, 0.7f, 1, {1.18f, 1.55f, 1.08f}, {1.23f, 1.61f, 2.49f}, {1.00f, 1.08f, 1.25f}},
    {18.8, 0.70f, 0.80f, 1.24f, 0.8f, 0, 0.82f, 0.7f, 1.3f, 1.3f, 0.9f, 1, {0.81f, 1.44f, 1.42f}, {1.28f, 1.66f, 2.37f}, {0.90f, 1.10f, 1.45f}},
    {19.2, 0.70f, 0.55f, 0.95f, 0.5f, 0.5f, 0.78f, 0.62f, 1.35f, 1.15f, 1.05f, 0.85f, {0.58f, 1.13f, 1.56f}, {1.19f, 1.40f, 1.68f}, {0.88f, 1.10f, 1.30f}},
    // Dusk: no sun and no edges. What is left of the light goes from one side to the other. From here each step is darker and cooler, and green is never the least of
    // the three colours, or all of it turns violet. Grey wood stays grey, and the fire is the only warm thing.
    {19.6, 0.70f, 0.30f, 0.66f, 0.15f, 1, 0.68f, 0.55f, 1.4f, 1, 1.2f, 0.7f, {0.94f, 1.76f, 1.79f}, {1.12f, 1.28f, 1.26f}, {0.85f, 1.10f, 1.20f}},
    {20.4, 0.70f, 0.32f, 0.66f, 0.15f, 1, 0.55f, 0.60f, 1.3f, 1, 1.2f, 0.5f, {2.02f, 1.79f, 1.14f}, {1.11f, 1.13f, 0.94f}, {1, 1, 1}},
    {21.3, 0.80f, 0.38f, 0.74f, 1, 1, 0.46f, 1, 1, 1, 0.7f, 0.25f, {2.09f, 1.67f, 1.04f}, {1.12f, 1.09f, 0.82f}, {1, 1, 1}},
};

Order order_at(double hours) {
    hours = std::fmod(hours, 24);
    // Trial: TRY_ROWS has hours,in_shade,key,ambient,air (11 numbers) for each row that it changes or puts in
    static std::string was = "-";
    static std::vector<Order> rows;
    const char* const given = std::getenv("TRY_ROWS");
    if (const std::string text = given ? given : ""; text != was) {
        was = text, rows.assign(std::begin(kOrders), std::end(kOrders));
        const char* at = was.c_str();
        while (*at) {
            float f[11];
            for (float& one : f) { char* end = nullptr; one = std::strtof(at, &end); at = *end ? end + 1 : end; }
            size_t place = 0;
            while (place < rows.size() && rows[place].hours < static_cast<double>(f[0]) - 0.01) place++;
            if (place == rows.size() || rows[place].hours > static_cast<double>(f[0]) + 0.01) { const Order copy = rows[place ? place - 1 : 0]; rows.insert(rows.begin() + static_cast<std::ptrdiff_t>(place), copy); }
            Order& row = rows[place];
            row.hours = static_cast<double>(f[0]), row.in_shade = f[1], row.key = {f[2], f[3], f[4]}, row.ambient = {f[5], f[6], f[7]}, row.air = {f[8], f[9], f[10]};
        }
    }
    size_t next = 1;
    while (next < rows.size() && rows[next].hours <= hours) next++;
    const Order &a = rows[next - 1], &b = rows[next % rows.size()];
    const double end = next < rows.size() ? b.hours : 24;
    const float part = static_cast<float>(smooth(0, 1, (hours - a.hours) / (end - a.hours)));
    const auto between = [&](float Order::*which) { return a.*which + (b.*which - a.*which) * part; };
    const auto mixed = [&](Colour Order::*which) { return tint(a.*which, b.*which, part); };
    return {hours, between(&Order::clouds), between(&Order::from), between(&Order::till), between(&Order::edge), between(&Order::large), between(&Order::in_shade), between(&Order::upright), between(&Order::haze), between(&Order::beams), between(&Order::low), between(&Order::dust),
            mixed(&Order::key), mixed(&Order::ambient), mixed(&Order::air)};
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

// The opening is told at four times, and each of them is known by its light alone. Autumn has its own place below.
enum YardHour { kAnyDay, kSummerMorning, kLateSummer, kWetEvening };
constexpr double kYardHours[] = {0, 9.2, 16.4, 18.0};

YardHour part_of(const Rules& state) {
    if (state.autumn) return kAnyDay;
    switch (state.opening) {
    case State::kSix: case State::kAgain: case State::kTable: return kSummerMorning;
    case State::kTwelve: return kLateSummer;
    case State::kGrown: case State::kSwapped: return kWetEvening;
    default: return kAnyDay;
    }
}

Sky sky_at(const Rules& state, double clock, double dark, const Shower& shower) {
    Sky sky;
    Colour air = {1, 1, 1};
    float high = 1;
    double hours;
    if (state.is_home()) {
        // At home there is no clock, only an afternoon, the evening of the same day, and a morning in the autumn. The parts of the opening have hours of their own.
        sky.noon = kHomeNoon;
        const YardHour part = part_of(state);
        hours = state.hour > 0 ? state.hour : state.autumn ? 9.0 : part != kAnyDay ? kYardHours[part] : lerp(15.8, 21.0, clamp(dark / 0.8, 0, 1));
        if (part == kSummerMorning) {
            // Clear and early, and already high: short cool shade, and a sun without any yellow in it yet.
            sky.noon.key = {1.72f, 2.02f, 2.20f}, sky.noon.ambient = {0.42f, 0.57f, 0.80f};
            sky.noon.haze_strength = 0.04f, sky.noon.haze = {0.78f, 0.94f, 1.10f}, sky.noon.beam_strength = 0.05f;
            sky.noon.brighter = {1.00f, 1.02f, 1.02f}, sky.noon.exposure = 1.10f, sky.noon.corners = 0.20f;
        } else if (part == kLateSummer) {
            // Years of sun on dry ground: gold, and long shadows the other way.
            sky.noon.key = {1.30f, 1.34f, 1.18f}, sky.noon.ambient = {0.34f, 0.42f, 0.60f};
            sky.noon.haze_strength = 0.13f;
            const float rains = static_cast<float>(smooth(0, 0.4, state.rain));  // Then all of that gold is gone, and the green is dark and full.
            sky.noon.key = tint(sky.noon.key, Colour{0.62f, 0.90f, 1.16f}, rains), sky.noon.ambient = tint(sky.noon.ambient, Colour{0.36f, 0.56f, 0.70f}, rains), sky.noon.haze = tint(sky.noon.haze, Colour{0.62f, 0.76f, 0.88f}, rains);
            sky.noon.brighter = tint(sky.noon.brighter, Colour{0.98f, 1.00f, 1.01f}, rains), sky.noon.beam_strength *= 1 - rains;
        } else if (part == kWetEvening) {
            // The rain is over, and below the clouds the sun comes in from the side once more, over wet ground. It is golden and not orange, so that every
            // thing keeps its own colour, and the shade has the blue of the sky.
            sky.noon.key = {1.20f, 1.29f, 1.02f}, sky.noon.ambient = {0.27f, 0.44f, 0.82f};
            sky.noon.haze_strength = 0.10f, sky.noon.haze = {0.90f, 0.74f, 0.60f}, sky.noon.mist = 0.10f;
            sky.noon.brighter = {0.98f, 1.00f, 1.00f}, sky.noon.saturation *= 0.94f;
        } else if (state.autumn) {
            // Grey from one side to the other. Nothing throws a shadow, and every colour but that of the leaves has gone.
            sky.noon.key = {0.56f, 0.84f, 1.18f}, sky.noon.ambient = {0.38f, 0.50f, 0.68f}, sky.noon.ground = sky.noon.ground * 0.5f;
            sky.noon.haze_strength = 0.12f, sky.noon.haze = {0.58f, 0.74f, 0.96f}, sky.noon.mist = 0.20f, sky.noon.beam_strength = 0;
            sky.noon.brighter = {0.94f, 1.00f, 1.07f}, sky.noon.saturation *= 0.72f;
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
        Order order = order_at(hours);
        // Trial: TRY_16 and TRY_18 are nine factors each, for the main light, the light from everywhere and the air at 16.8 and 18.8
        const auto attempt = [&](const char* name, double middle) {
            const char* text = std::getenv(name);
            if (!text) return;
            float f[9]; for (float& one : f) { char* end = nullptr; one = std::strtof(text, &end); text = *end ? end + 1 : end; }
            const float weight = static_cast<float>(middle < 17 ? smooth(15, 16.8, hours) * (1 - smooth(16.8, 18.8, hours)) : smooth(16.8, 18.8, hours) * (1 - smooth(19.6, 20.6, hours)));
            const auto by = [&](Colour& c, const float* g) { c = {c.red * (1 + (g[0] - 1) * weight), c.green * (1 + (g[1] - 1) * weight), c.blue * (1 + (g[2] - 1) * weight)}; };
            by(order.key, f), by(order.ambient, f + 3), by(order.air, f + 6);
        };
        attempt("TRY_16", 16.8), attempt("TRY_18", 18.8);
        const float open = static_cast<float>(1 - smooth(0.35, 0.9, static_cast<double>(shower.clouds)));
        const auto now = [&](float usual, float mine) { return usual + (mine - usual) * open; };
        const auto seen_in = [&](const Colour& colour, const Colour& by) { return Colour{colour.red * now(1, by.red), colour.green * now(1, by.green), colour.blue * now(1, by.blue)}; };
        air = seen_in(air, order.air);
        sky.noon.clouds = now(sky.noon.clouds, order.clouds), sky.noon.clouds_from = order.from, sky.noon.clouds_till = order.till, sky.noon.clouds_single = order.edge;
        sky.noon.clouds_wide = kCloudsWide, sky.noon.clouds_large = order.large;
        sky.noon.in_shade = now(sky.noon.in_shade, order.in_shade);
        sky.noon.key = seen_in(sky.noon.key, order.key), sky.noon.ambient = seen_in(sky.noon.ambient, order.ambient), sky.noon.haze = seen_in(sky.noon.haze, order.air);
        sky.noon.ground = sky.noon.ground * now(1, order.upright), sky.noon.walls *= now(1, order.upright);
        sky.noon.haze_strength *= order.haze, sky.noon.beam_strength *= order.beams;
        // The first time Taper sees the heath it is a strange land: bleached and dusty, with hardly a shadow. That goes as the sun goes down at the fire.
        if (const float pale = state.is_first_afternoon() ? static_cast<float>(1 - smooth(Rules::kFirstHour, 0.42, clock)) : 0; pale > 0) {
            Mood bleached = sky.noon;
            const auto times = [](Colour& colour, const Colour& by) { colour = {colour.red * by.red, colour.green * by.green, colour.blue * by.blue}; };
            times(bleached.key, {1.15f, 1.15f, 1.36f}), times(bleached.ambient, {1.20f, 1.30f, 1.36f});
            bleached.saturation *= 0.74f, bleached.exposure *= 1.26f, bleached.corners *= 0.4f;
            bleached.haze = {1.00f, 1.02f, 1.04f}, bleached.haze_strength = 0.24f, bleached.brighter = {1.00f, 1.00f, 1.02f};
            bleached.clouds *= 0.35f;
            sky.noon = mix(sky.noon, bleached, pale), high = 1 + 0.6f * pale;
        }
        sky.low = order.low * open, sky.dust = order.dust * open * static_cast<float>(1 - 0.5 * much);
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
    sky.hour.high = state.is_home() && state.hour <= 0 && part_of(state) == kSummerMorning ? 1.5f : high;
    sky.hour.air = {sky.hour.air.red * air.red, sky.hour.air.green * air.green, sky.hour.air.blue * air.blue};
    return sky;
}

}  // namespace

Sky sky_of(const Rules& state) {
    // It is overcast on the morning without her.
    const double clouds = state.is_home() && state.autumn && state.hour <= 0 ? std::max(state.clouds, 0.95) : state.clouds;
    return sky_at(state, state.clock, state.dark, {static_cast<float>(clouds), static_cast<float>(state.rain), static_cast<float>(state.wet)});
}

Sky sky_of_map(const Rules& state) {
    constexpr double kAfternoon = 0.33;  // on the clock of the rules
    Sky sky = sky_at(state, kAfternoon, 0, {0, 0, 0});
    sky.noon.clouds = 0;
    return sky;
}

}  // namespace reclaim
