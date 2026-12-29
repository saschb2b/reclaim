// What all sounds here are made of: grains of noise, a filter that gives them the frequencies of a thing, and a WAV file in memory for the engine's mixer.
//
// A loop is made as a ring from the beginning: a grain that reaches past the end goes on at the start, and the filter works on the ring as a whole. So it has no
// seam that somebody would have to hide.
#pragma once

#include <cstdint>
#include <vector>

namespace reclaim {

constexpr int kRate = 44100;      // frames a second, as in the engine's mixer
constexpr int kRing = 1 << 18;    // frames of a loop, or twice as many

struct Wave : std::vector<float> {
    using std::vector<float>::vector;
    int rate = kRate;             // A loop has a rate of its own, and by it its length. The mixer plays each at its speed.
};

// Fast, and the same on every computer
class Rolls {
public:
    explicit Rolls(uint32_t seed) : state_(seed * 2654435761u + 1) {}
    double part();                              // from 0 to 1
    float white() { return static_cast<float>(part() * 2 - 1); }
    double between(double a, double b) { return a + (b - a) * part(); }

private:
    uint32_t state_;
};

// Fills a ring with little bursts of noise, so many in a second. Each swells for a moment, because nothing in the air begins at once, and dies away within `lasts` seconds. Most are weak and a few are strong: `uneven` 0 makes
// them all alike.
void grains(Wave& to, Rolls& rolls, double often, double lasts, double uneven);
void hiss(Wave& to, Rolls& rolls);              // noise without a grain

// Gives a ring these frequencies: `power(hertz)` is how much of each there shall be. The length has to be a power of two.
template <typename Power>
void shape(Wave& ring, Power&& power);
void set_loudness(Wave& wave, double loudness);  // of the whole, as a root of the mean square

std::vector<uint8_t> wav(const Wave& wave);      // one channel, 16 bits

// --- How shape() works -----------------------------------------------------------------------------------------------
void turn_ring(std::vector<float>& real, std::vector<float>& imaginary, bool back);  // Fourier's sum, the fast way

template <typename Power>
void shape(Wave& ring, Power&& power) {
    const size_t n = ring.size();
    std::vector<float> none(n, 0.0f);
    turn_ring(ring, none, false);
    for (size_t i = 0; i <= n / 2; i++) {
        const double hertz = static_cast<double>(i) * ring.rate / static_cast<double>(n), much = i ? power(hertz) : 0;
        const float by = much > 0 ? static_cast<float>(__builtin_sqrt(much)) : 0;
        ring[i] *= by, none[i] *= by;
        if (i && i < n / 2) ring[n - i] *= by, none[n - i] *= by;
    }
    turn_ring(ring, none, true);
}

}  // namespace reclaim
