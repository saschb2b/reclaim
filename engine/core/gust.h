// The wave that bends the grass, shared by the rules and the view. Keep kGusts in shaders.h in step with it.
#pragma once

#include <algorithm>
#include <cmath>

namespace beyond {

struct GustWave {
    static constexpr float kPace = 2.8f;
    struct Kind {
        float strong, every, since;
    };
    static constexpr Kind kKinds[] = {{0.58f, 400, 0}, {0.34f, 278.55f, 0.37f}, {0.22f, 1612.9f, 0.74f}};

    // Time counts steps at 60 per second. No gust comes as a straight line.
    static float at(float x, float y, float time, float across, float down) {
        const float passed = time - (x * across + y * down) / kPace + 9 * std::sin(x * 0.006f + y * 0.021f + time * 0.00402124f);
        float strong = 0;
        for (const Kind& kind : kKinds) {
            const float turn = passed / kind.every + kind.since;
            const float part = turn - std::floor(turn);
            strong += kind.strong * (smooth(0, 0.15f, part) * (1 - smooth(0.22f, 0.55f, part)));
        }
        return std::min(strong, 1.0f);
    }

private:
    static float smooth(float from, float to, float x) {
        const float part = std::clamp((x - from) / (to - from), 0.0f, 1.0f);
        return part * part * (3 - 2 * part);
    }
};

}  // namespace beyond
