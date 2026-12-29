#include "view/fire_line.h"

#include <algorithm>
#include <cmath>

namespace beyond {

void add_fire(const FireLine& line, std::vector<ParticleDrawing::Piece>& pieces) {
    constexpr float kRound = 512;                 // see fire_line_shaders.h
    constexpr float kAbove = 1.45f, kLeast = 0.6f;  // so much higher than a fire its sheet is, and what is lower is none
    if (line.points.size() < 2) return;
    const float first = kRound * std::floor(line.points.front().foot.x / kRound);
    for (size_t i = 0; i + 1 < line.points.size(); i++) {
        const FireLine::Point *const ends[2] = {&line.points[i], &line.points[i + 1]};
        if (std::max(ends[0]->high, ends[1]->high) < kLeast) continue;
        ParticleDrawing::Piece& piece = pieces.emplace_back();
        piece.burns = true;
        piece.depth = ends[0]->foot.depth;
        const auto put = [&](int corner, const FireLine::Point& point, bool is_top) {
            const float up = is_top ? point.high * kAbove + 1 : 0;
            ParticleDrawing::Piece::Point& to = piece.points[corner];
            to.x = point.foot.x + line.across * up, to.y = point.foot.y + line.down * up, to.z = point.foot.z + up;
            to.u = point.foot.x - first, to.v = up;
            to.colour = {point.high / 64, point.hot, line.seed}, to.strength = point.whole;
        };
        // The first one says before whom all of it stands, so that is at its foot.
        put(0, *ends[0], false), put(1, *ends[1], false), put(2, *ends[1], true), put(3, *ends[0], true);
    }
}

}  // namespace beyond
