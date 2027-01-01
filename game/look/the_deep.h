// A trial in grey: what lies beyond the edge of the ground, below the camera's side of a way (docs/THE-DEEP.md). Only the program `edge` draws it. Old shores lie inside
// each other, each lower and further in, and below them is pale haze.
//
// One ray for each pixel finds them, so what lies deeper slides past slower, as it does for an eye.
#pragma once

#include "draw/graphics.h"
#include "game/rules/numbers.h"
#include "view/camera.h"
#include "view/hours.h"

namespace reclaim {

class TheDeep {
public:
    static constexpr Point kCorner{320, 1400};  // Of the little land of the trial. The heath's own water and sands lie further north, and the ground there knows them.
    static constexpr double kFirst = 225;       // so deep lies the first shore
    static constexpr Point kStage{1503, 580};   // where the landing stage leaves it, from that corner

    static double coast(double x);              // the rim in the south, from that corner,
    static double west(double y);               // and the one behind her wall
    static double beyond(double x, double y);   // how far a place of the land lies beyond the rim, and below 0 on the ground
    static Point outward(double x, double y);   // the way to the hole from there, 1 long

    void draw(beyond::Graphics& graphics, const beyond::TiltedCamera& camera, const beyond::Hour& hour, double time);

private:
    void draw_stage(beyond::Graphics& graphics, const beyond::TiltedCamera& camera) const;
    beyond::Colour haze_, sun_, around_;
    int shader_ = -1;
};

}  // namespace reclaim
