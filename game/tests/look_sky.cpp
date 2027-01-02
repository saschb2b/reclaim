// One has to know the hour by its light: by its colours, by its clouds, and by how dark its shade is. And none of that may jump while the day goes on.
#include "game/look/sky.h"

#include <cmath>

#include "system_checks.h"

namespace {

using namespace reclaim;
using beyond::check;
using beyond::Colour;
using beyond::Mood;

constexpr double kMorning = 0.03, kNoon = 0.25, kLate = 0.42, kDusk = 0.52, kNight = 0.75;

Mood mood_at(double clock, bool awake) {
    Rules state;
    state.start_heath(awake);
    state.clock = clock;
    if (awake) state.wake = 5;
    const Sky sky = sky_of(state);
    return beyond::at_hour(sky.noon, sky.hour);
}

float grey(const Colour& colour) { return 0.30f * colour.red + 0.59f * colour.green + 0.11f * colour.blue; }
// How far from grey it is to red, and below 1 to blue
float warm(const Colour& colour) { return colour.red / colour.blue; }

void hours_differ(bool awake) {
    const Mood morning = mood_at(kMorning, awake), noon = mood_at(kNoon, awake), late = mood_at(kLate, awake), dusk = mood_at(kDusk, awake), night = mood_at(kNight, awake);
    check(warm(morning.key) < 0.6f * warm(late.key), "the first sun is pale beside the last one");
    check(warm(late.ambient) < 0.5f * warm(late.key), "late in the day the sun is warm and the shade is cool");
    check(late.clouds_from > noon.clouds_from + 0.2f, "late in the day hardly a cloud is in the way of the long shadows");
    check(night.clouds_large == 1 && noon.clouds_large == 0 && late.clouds_large == 0, "only at night the clouds are few and large");
    check(night.clouds_from + night.clouds_till > 1.0f, "and less than half of the ground lies below them");
    check(grey(dusk.ambient) * dusk.walls > 0.35f * grey(noon.ambient) * noon.walls, "at dusk one sees what stands");
}

// From gold to grey and not through violet, a little darker with each step, so that the fire is the only warm thing in the end
void evening_goes_one_way(bool awake) {
    Mood before = mood_at(0.43, awake);
    for (const double clock : {0.47, 0.50, 0.53, 0.56, 0.60}) {
        const Mood now = mood_at(clock, awake);
        const std::string at = " at " + std::to_string(clock);
        check(grey(now.key) < grey(before.key) && grey(now.ambient) < grey(before.ambient), "the evening gets darker" + at);
        check(warm(now.key) < warm(before.key), "and cooler" + at);
        check(now.key.green > 0.95f * 0.5f * (now.key.red + now.key.blue), "and never violet" + at);
        before = now;
    }
}

// The clock begins again at 1, and all of a day takes about as long as three songs.
void nothing_jumps(bool awake) {
    constexpr int kSteps = 4000;
    Mood before = mood_at(0, awake);
    for (int i = 1; i <= kSteps; i++) {
        const Mood now = mood_at(std::fmod(static_cast<double>(i) / kSteps, 1.0), awake);
        const auto close = [](float a, float b, float most) { return std::fabs(a - b) < most; };
        const bool is_smooth = close(now.clouds_from, before.clouds_from, 0.02f) && close(now.clouds_large, before.clouds_large, 0.05f) && close(now.in_shade, before.in_shade, 0.02f) &&
                               close(grey(now.key), grey(before.key), 0.06f) && close(warm(now.key), warm(before.key), 0.08f) && close(grey(now.ambient), grey(before.ambient), 0.02f);
        check(is_smooth, "the light goes on without a jump at " + std::to_string(static_cast<double>(i) / kSteps));
        before = now;
    }
}

}  // namespace

int main() {
    for (const bool awake : {false, true}) hours_differ(awake), evening_goes_one_way(awake), nothing_jumps(awake);
    Rules state;
    state.start_heath(false);
    check(sky_of_map(state).noon.clouds == 0, "no cloud lies on the picture of all of the land");
    return beyond::result();
}
