// Colours of the ground, as they are mixed for its pictures: from 0 to 255 each.
#pragma once

#include <cstdint>

#include "game/rules/numbers.h"

namespace reclaim {

struct Tone {
    double red, green, blue;
};
constexpr Tone tone(uint32_t colour) { return {static_cast<double>(colour >> 16), static_cast<double>(colour >> 8 & 255), static_cast<double>(colour & 255)}; }
inline Tone mix(const Tone& a, const Tone& b, double part) { return {lerp(a.red, b.red, part), lerp(a.green, b.green, part), lerp(a.blue, b.blue, part)}; }
inline Tone operator*(const Tone& a, double much) { return {a.red * much, a.green * much, a.blue * much}; }
inline uint8_t as_byte(double value) { return static_cast<uint8_t>(clamp(value, 0, 255)); }

}  // namespace reclaim
