// Small helpers. Lengths are pixels of the land, times are seconds, angles go from the east to the south.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace reclaim {

constexpr double kPi = 3.14159265358979323846, kTau = 2 * kPi;

struct Point {
    double x = 0, y = 0;
};
using Line = std::vector<Point>;

inline double clamp(double value, double least, double most) { return value < least ? least : value > most ? most : value; }
inline double lerp(double a, double b, double part) { return a + (b - a) * part; }
inline double smooth(double a, double b, double x) {
    const double part = clamp((x - a) / (b - a), 0, 1);
    return part * part * (3 - 2 * part);
}
inline double length(double x, double y) { return std::sqrt(x * x + y * y); }
inline double sign(double x) { return x > 0 ? 1 : x < 0 ? -1 : 0; }
inline double turn(double from, double to) {  // the shorter way round
    double way = std::fmod(to - from, kTau);
    if (way > kPi) way -= kTau;
    if (way < -kPi) way += kTau;
    return way;
}

// Always the same for the same place, so that the land never changes from one start to the next.
double hash(double x, double y, int salt = 0);
double noise(double x, double y, int salt = 0);

class Dice {
public:
    explicit Dice(int32_t seed = 7) : seed_(seed) {}
    double roll();  // from 0 to 1
    int32_t seed() const { return seed_; }

private:
    int32_t seed_;
};

// How far a place is from a line, and how far along that it lies, from 0 to 1
struct Beside {
    double far = 1e9, along = 0;
};
Beside beside(double x, double y, const Point& from, const Point& to);
Beside beside(double x, double y, const Line& line);
Point along(const Line& line, double part);

}  // namespace reclaim
