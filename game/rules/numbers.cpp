#include "game/rules/numbers.h"

namespace reclaim {

double hash(double x, double y, int salt) {
    const auto times = [](double a, uint32_t b) { return static_cast<uint32_t>(static_cast<int32_t>(a)) * b; };
    uint32_t h = times(x, 374761393u) + times(y, 668265263u) + static_cast<uint32_t>(salt) * 1442695041u;
    h = (h ^ h >> 13) * 1274126177u;
    return static_cast<double>(h ^ h >> 16) / 4294967296.0;
}

double noise(double x, double y, int salt) {
    const double left = std::floor(x), top = std::floor(y), across = smooth(0, 1, x - left), down = smooth(0, 1, y - top);
    return lerp(lerp(hash(left, top, salt), hash(left + 1, top, salt), across), lerp(hash(left, top + 1, salt), hash(left + 1, top + 1, salt), across), down);
}

double Dice::roll() {
    uint32_t s = static_cast<uint32_t>(seed_) + 0x6d2b79f5u;
    seed_ = static_cast<int32_t>(s);
    uint32_t t = (s ^ s >> 15) * (1 | s);
    t = (t + (t ^ t >> 7) * (61 | t)) ^ t;
    return static_cast<double>(t ^ t >> 14) / 4294967296.0;
}

Beside beside(double x, double y, const Point& from, const Point& to) {
    const double across = to.x - from.x, down = to.y - from.y, part = clamp(((x - from.x) * across + (y - from.y) * down) / (across * across + down * down), 0, 1);
    return {length(x - from.x - across * part, y - from.y - down * part), part};
}

Beside beside(double x, double y, const Line& line) {
    Beside best;
    double run = 0;
    for (size_t i = 1; i < line.size(); i++) {
        const double whole = length(line[i].x - line[i - 1].x, line[i].y - line[i - 1].y);
        const Beside one = beside(x, y, line[i - 1], line[i]);
        if (one.far < best.far) best = {one.far, run + one.along * whole};
        run += whole;
    }
    best.along /= run;
    return best;
}

Point along(const Line& line, double part) {
    const double at = clamp(part, 0, 0.9999) * static_cast<double>(line.size() - 1);
    const size_t i = static_cast<size_t>(at);
    const double rest = at - static_cast<double>(i);
    return {lerp(line[i].x, line[i + 1].x, rest), lerp(line[i].y, line[i + 1].y, rest)};
}

}  // namespace reclaim
