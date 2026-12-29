// A fire that stands along a line: the front of one that runs through grass, or what burns on a hearth. It is one sheet and not many flames side by side, so between
// two of its points it is as high as they are. Several behind each other are one deep fire.
#pragma once

#include <vector>

#include "view/particle_drawing.h"
#include "view/particles.h"

namespace beyond {

struct FireLine {
    struct Point {
        Particle foot;
        float high = 0;  // pixels. Single tongues get a little higher
        float hot = 1;   // 0 is red and nearly out
        float whole = 1;  // 0 is where it ends, in rags
    };
    std::vector<Point> points;     // from the left to the right, not more than some pixels apart
    float across = 0, down = 0;    // so far the wind takes it aside on each pixel of its way up
    float seed = 0;                // 0 to 1, and another one for each of those close together
};

void add_fire(const FireLine& line, std::vector<ParticleDrawing::Piece>& pieces);

}  // namespace beyond
