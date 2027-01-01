// A trial in grey: what lies beyond the edge of the ground, below the camera's side of a way (docs/THE-DEEP.md). Only the program `edge` draws it. Old shores lie inside
// each other, each lower and further in, and below them is pale haze.
//
// Open, for whoever builds it for real:
// - It takes 3.5 ms of a picture at 1080p on a Radeon RX 7900 XTX. That is too much, so it has to be baked.
// - The pattern on the rock is stretched from top to bottom, and the edges of the ledges look like a saw.
// - The clouds are white spots with a hard rim. They should be softer, and a little darker than the ground in the sun, so that Taper stays the brightest.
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
    static constexpr double kFirst = 600;       // so deep lies the first shore

    static double coast(double x);              // the rim, from that corner. It is where the ground ends in the south
    static double first_shore(double x);        // so far beyond it the first shore ends
    static double beyond(double x, double y);   // how far a place of the land lies beyond the rim, and below 0 on the ground
    static Point outward(double x, double y);   // the way to the hole from there, 1 long

    void draw(beyond::Graphics& graphics, const beyond::TiltedCamera& camera, const beyond::Hour& hour, double time);

private:
    void draw_things(beyond::Graphics& graphics, const beyond::TiltedCamera& camera, double time) const;
    beyond::Colour haze_, sun_, around_;
    int shader_ = -1;
};

}  // namespace reclaim
