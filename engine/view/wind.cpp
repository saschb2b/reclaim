#include "view/wind.h"

#include <algorithm>
#include <cmath>

namespace beyond {

namespace {

// How long ago what is at this place now has left the east.
float passed_at(float x, float y, float time) { return time - (x * Wind::across + y * Wind::down) / Wind::kPace; }

// And all of it since the first one
double waves(double turn) {
    constexpr double kComes = 0.15, kStays = 0.07, kGoes = 0.33, kEvery = 0.5 * kComes + kStays + 0.5 * kGoes;
    const double count = std::floor(turn), part = turn - count;
    const double comes = std::min(part / kComes, 1.0), stays = std::clamp(part - kComes, 0.0, kStays), goes = std::clamp((part - kComes - kStays) / kGoes, 0.0, 1.0);
    return count * kEvery + kComes * comes * comes * comes * (1 - 0.5 * comes) + stays + kGoes * goes * (1 - goes * goes * (1 - 0.5 * goes));
}

}  // namespace

float Wind::gust(float x, float y, float time) {
    return GustWave::at(x, y, time, across, down);
}

double Wind::gusts(float x, float y, double time) {
    double all = 0;
    for (const auto& kind : GustWave::kKinds) all += static_cast<double>(kind.strong * kind.every) * waves((time + passed_at(x, y, 0)) / kind.every + kind.since);
    return all;
}

float Wind::downpour(float x, float y, float time) {
    const float curtain = 0.80f + 0.20f * std::sin(passed_at(x, y, time) * 0.13f + 1.6f * std::sin(x * 0.011f + y * 0.027f));
    return (0.30f + 0.70f * gust(x, y, time)) * curtain;
}

}  // namespace beyond
