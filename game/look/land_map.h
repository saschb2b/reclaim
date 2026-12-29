// The map is the land itself, seen from straight above: the same scene (LandView::draw_above), kept on one sheet and shown darker and paler, so that signs and
// words stand on it without a frame. Paths are pale, water keeps its colour, and where nobody has been it is black.
//
// begin() when the page opens, step() until it says false, and draw() as often as one likes: that is a single quad. The sheet stays when the page closes. So a page
// that opens again shows it at once, and gets the land of now while one looks at it. Its light is always that of the same afternoon.
#pragma once

#include <vector>

#include "game/look/land_view.h"

namespace reclaim {

class LandMap {
public:
    LandMap(beyond::Drawing& drawing, LandView& view) : graphics_(drawing.graphics), drawing_(drawing), view_(view) {}

    void begin(const Rules& state, Point middle);  // The tiles around this place come first.
    bool step();  // one tile. False if nothing was left to do
    void go_on();  // when all of them are there: with shadows that were still missing, for some milliseconds. After that there may be tiles left again.
    void stop();  // before anybody else draws the land, if there may be tiles left
    bool is_busy() const { return !left_.empty(); }
    bool is_whole() const { return is_whole_; }  // The sheet shows all of this land, with its water as it is.
    // This place of the land lies in the middle, and so many pixels show one of the land.
    void draw(Point middle, double near, const beyond::Size& size);
    void close();

private:
    void make_mask();
    void make_way();
    void list_tiles();
    beyond::Graphics& graphics_;
    beyond::Drawing& drawing_;
    LandView& view_;
    Rules state_;  // as it was when the page opened, on a dry day
    int sheet_ = 0, mask_ = 0, way_ = 0, rough_ = 0, shader_ = -1;
    beyond::Size tile_{};
    int columns_ = 0, rows_ = 0;
    std::vector<int> left_;  // the tiles that are still to come, the next one last
    bool is_whole_ = false, is_drawing_ = false, lacks_shadows_ = false;
    Point middle_;
    double wide_ = 0, high_ = 0;  // of the land that a tile shows
};

}  // namespace reclaim
