#include "game/sound/noise.h"

#include <algorithm>
#include <cmath>

namespace reclaim {

double Rolls::part() {
    state_ ^= state_ << 13, state_ ^= state_ >> 17, state_ ^= state_ << 5;
    return state_ * (1.0 / 4294967296.0);
}

void hiss(Wave& to, Rolls& rolls) {
    for (float& one : to) one = rolls.white();
}

void grains(Wave& to, Rolls& rolls, double often, double lasts, double uneven) {
    const size_t n = to.size();
    const int count = static_cast<int>(often * static_cast<double>(n) / to.rate), length = std::max(8, static_cast<int>(lasts * to.rate)), swells = std::max(1, to.rate / 4000);
    for (int i = 0; i < count; i++) {
        size_t at = static_cast<size_t>(rolls.part() * static_cast<double>(n));
        const double much = std::pow(std::max(rolls.part(), 0.002), -uneven);
        float strong = static_cast<float>(much);
        const float dies = static_cast<float>(std::exp(-5.0 / length));
        for (int k = 0; k < length; k++) {
            to[at] += rolls.white() * strong * std::min(1.0f, static_cast<float>(k + 1) / static_cast<float>(swells));
            strong *= dies;
            if (++at == n) at = 0;
        }
    }
}

void set_loudness(Wave& wave, double loudness) {
    double sum = 0;
    for (const float one : wave) sum += static_cast<double>(one) * static_cast<double>(one);
    if (sum <= 0) return;
    const float by = static_cast<float>(loudness / std::sqrt(sum / static_cast<double>(wave.size())));
    for (float& one : wave) one *= by;
}

// Swaps the places first and then puts halves together, each twice as long as the ones before.
void turn_ring(std::vector<float>& real, std::vector<float>& imaginary, bool back) {
    const size_t n = real.size();
    for (size_t i = 1, j = 0; i < n; i++) {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j |= bit;
        if (i < j) std::swap(real[i], real[j]), std::swap(imaginary[i], imaginary[j]);
    }
    std::vector<float> c(n / 2), s(n / 2);
    const double all = (back ? 2 : -2) * 3.14159265358979323846 / static_cast<double>(n);
    for (size_t i = 0; i < n / 2; i++) c[i] = static_cast<float>(std::cos(all * static_cast<double>(i))), s[i] = static_cast<float>(std::sin(all * static_cast<double>(i)));
    for (size_t half = 1; half < n; half *= 2) {
        const size_t apart = n / (2 * half);
        for (size_t from = 0; from < n; from += 2 * half) {
            for (size_t k = 0; k < half; k++) {
                const size_t a = from + k, b = a + half;
                const float wr = c[k * apart], wi = s[k * apart];
                const float r = real[b] * wr - imaginary[b] * wi, i = real[b] * wi + imaginary[b] * wr;
                real[b] = real[a] - r, imaginary[b] = imaginary[a] - i;
                real[a] += r, imaginary[a] += i;
            }
        }
    }
    if (!back) return;
    const float part = 1.0f / static_cast<float>(n);
    for (size_t i = 0; i < n; i++) real[i] *= part, imaginary[i] *= part;
}

std::vector<uint8_t> wav(const Wave& wave) {
    std::vector<uint8_t> file;
    file.reserve(44 + wave.size() * 2);
    const auto number = [&](uint32_t value, int bytes) { for (int i = 0; i < bytes; i++) file.push_back(static_cast<uint8_t>(value >> (8 * i))); };
    const auto word = [&](const char* text) { file.insert(file.end(), text, text + 4); };
    const uint32_t size = static_cast<uint32_t>(wave.size() * 2);
    word("RIFF"), number(36 + size, 4), word("WAVE");
    word("fmt "), number(16, 4), number(1, 2), number(1, 2), number(static_cast<uint32_t>(wave.rate), 4), number(static_cast<uint32_t>(wave.rate * 2), 4), number(2, 2), number(16, 2);
    word("data"), number(size, 4);
    for (const float one : wave) number(static_cast<uint16_t>(static_cast<int16_t>(std::lround(std::clamp(one, -1.0f, 1.0f) * 32767))), 2);
    return file;
}

}  // namespace reclaim
