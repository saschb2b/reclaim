// What she sees when she stands still at a lookout: the camera draws back and lifts its gaze, until the far mountains and the sky are in the picture. With her
// first step it is where it always is.
//
// A first try. The land around the heath is only painted: a plain, three chains of mountains and the sky, in the light of the hour.
#pragma once

#include "draw/graphics.h"
#include "view/camera.h"
#include "view/hours.h"

namespace reclaim {

struct Gaze {
    double part = 0;       // so much of it there is, from 0 to 1
    double down = 15;      // how far the eye looks down in the end, in degrees. From above it is 56
    double away = 620;     // how far from her it is then
    double high = 420;     // and so many pixels of the land the picture shows there from its top to its bottom
    double ahead = 90;     // The middle of it lies so far behind her.
};

// The camera on its way from the usual one. She stands on ground of that height.
beyond::TiltedCamera lifted(const beyond::TiltedCamera& usual, const Gaze& gaze, double x, double y, double ground);

// What lies around a land of that size, for whoever draws behind it. The view is the whole picture.
void draw_far_land(beyond::Graphics& graphics, const beyond::TiltedCamera& camera, const beyond::Hour& hour, double width, double height, bool is_awake);

// What is nearest lies in the shade, below and at both sides, so the eye goes to what is far. The view is the whole picture, and colours lie over each other.
void draw_frame(beyond::Graphics& graphics, const beyond::TiltedCamera& camera, const beyond::Hour& hour, double part);

}  // namespace reclaim
