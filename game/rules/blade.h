// The same arc for the edge of the blade and everything it touches.
#pragma once

#include "game/rules/numbers.h"

namespace reclaim {

struct Blade {
    static constexpr double kReach = 32, kHalf = 1.3, kLasts = 0.2, kWaits = 0.03;
    static double side(double dir) { return std::fabs(std::cos(dir)) > std::fabs(std::sin(dir)) && std::cos(dir) > 0 ? 1 : -1; }
    static double angle(double dir, double after) { return side(dir) * kHalf * (2 * smooth(0, 1, (after - kWaits) / kLasts) - 1); }
    static double arrives(double dir, double aside) {
        // Undo the gentle start and end of angle(). The edge reaches the middle halfway through.
        const double part = 0.5 + std::sin(std::asin(clamp(aside * side(dir) / kHalf, -1, 1)) / 3);
        return kWaits + kLasts * part;
    }
    // Where the edge first touches something round that does not let it in: how far before its middle, in radians, and how far out on the blade
    struct Touch {
        double before = 0, out = 0;
    };
    static Touch touches(double far, double radius) {
        if (far <= radius) return {kHalf, 0};
        const double along = std::sqrt(far * far - radius * radius);
        if (along <= kReach) return {std::asin(radius / far), along};
        return {std::acos(clamp((kReach * kReach + far * far - radius * radius) / (2 * kReach * far), -1, 1)), kReach};
    }
};

}  // namespace reclaim
