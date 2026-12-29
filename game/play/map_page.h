// The map as a page of the game: the land that she has seen, a few signs, and Taper. It never says where to go or what is missing.
#pragma once

#include <vector>

#include "game/look/land_map.h"
#include "game/play/ink.h"

namespace reclaim {

class MapPage {
public:
    MapPage(beyond::Drawing& drawing, LandView& view, Ink& ink, const beyond::Input& devices) : ink_(ink), devices_(devices), map_(drawing, view) {}

    // A tile of the map before anybody opens it, so that it is there at once. False if nothing was left to do.
    bool prepare(const Rules& state);
    void open(const Rules& state);
    void step(double seconds);
    void draw(const Rules& state, int width, int height);
    void close() { map_.stop(); }  // also before anybody else draws the land or its size changes

    double near() const { return near_; }
    Point middle() const { return middle_; }
    const char* named() const { return name_ > 0.5 && at_ >= 0 ? places_[static_cast<size_t>(at_)].name : ""; }

private:
    struct Place {
        Sign sign;
        Point at;
        const char* name;
    };
    void find_places(const Rules& state);

    Ink& ink_;
    const beyond::Input& devices_;
    LandMap map_;
    std::vector<Place> places_;                       // that she has seen
    Point middle_, least_, most_;                     // what lies in the middle of the page, and how far that can go
    double near_ = 0, farthest_ = 0, nearest_ = 0;    // how much of the page one pixel of the land is
    double moves_x_ = 0, moves_y_ = 0, zooms_ = 0;    // of the page in a second, and how many times as near
    bool has_moved_ = false;
    int at_ = -1;                                     // the place in the middle,
    double name_ = 0;                                 // and how much of its name is there
};

}  // namespace reclaim
