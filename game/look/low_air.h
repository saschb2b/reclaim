// Air shows height: it lies where the ground is low beside what is around it, and what is high stands clear of it. A thin veil over the finished scene that follows
// the ground, in the colour of the hour.
#pragma once

#include <vector>

#include "draw/graphics.h"
#include "game/rules/land.h"
#include "view/camera.h"
#include "view/hours.h"

namespace reclaim {

class LowAir {
public:
    void begin(const Land& land);  // finds where it is low
    // Over the canvas of the scene, whose alpha has to stay as it is. `much` is from 0 to 1, and it drifts with `time`.
    void draw(beyond::Graphics& graphics, const beyond::TiltedCamera& camera, const Land& land, const beyond::Hour& hour, double much, double time, const Point& hero) const;

private:
    static constexpr int kStep = 16;  // pixels of the land from one of its corners to the next
    double low_at(int column, int row) const { return column < 0 || row < 0 || column >= columns_ || row >= rows_ ? 0 : static_cast<double>(low_[static_cast<size_t>(row * columns_ + column)]); }
    int columns_ = 0, rows_ = 0;
    std::vector<float> low_;  // from 0 to 1
    bool is_any_ = false;
};

}  // namespace reclaim
