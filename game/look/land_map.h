// The map is the land itself, seen from straight above: the same scene (LandView::draw_above), kept on one sheet and shown darker and paler, so that signs and
// words stand on it without a frame. Paths are pale, water keeps its colour, and where nobody has been it is black.
//
// begin() when the page opens, step() until it says false, and then draw() as often as one likes: that is a single quad.
#pragma once

#include <vector>

#include "game/look/land_view.h"

namespace reclaim {

// Where she has been, one number from 0 to 1 for every cell of the land
struct Seen {
    std::vector<float> cells;
    void open(const Land& land) { cells.assign(land.cells(), 0); }
    void look(const Land& land, Point from);  // what the picture of the game shows around her
};

class LandMap {
public:
    LandMap(beyond::Drawing& drawing, LandView& view) : graphics_(drawing.graphics), drawing_(drawing), view_(view) {}

    void begin(const Rules& state, const Seen& seen);
    bool step();  // one tile. False if nothing was left to do
    // This place of the land lies in the middle, and so many pixels show one of the land.
    void draw(Point middle, double near, const beyond::Size& size);
    void close();

private:
    void make_mask(const Seen& seen);
    void make_way();
    beyond::Graphics& graphics_;
    beyond::Drawing& drawing_;
    LandView& view_;
    Rules state_;  // as it was when the page opened, in the light of an early afternoon
    int sheet_ = 0, mask_ = 0, way_ = 0, rough_ = 0, shader_ = -1;
    beyond::Size tile_{};
    int columns_ = 0, rows_ = 0, next_ = 0;
    double wide_ = 0, high_ = 0;  // of the land that a tile shows
};

}  // namespace reclaim
