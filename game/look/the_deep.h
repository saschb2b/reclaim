// What lies beyond the edge of the ground (docs/THE-EDGE.md): four old shores inside each other, each further down, paler and greener, and blue water at the very bottom.
//
// All of it is one fixed body. Where it is light and where it is shade is worked out once, when it is made, so a picture of it costs little. It is drawn larger than it is
// shown and with depths of its own, and then laid over the picture of the land.
#pragma once

#include <cstdint>
#include <vector>

#include "draw/graphics.h"
#include "game/rules/rim.h"
#include "view/camera.h"
#include "view/fitting.h"
#include "view/hours.h"

namespace reclaim {

class TheDeep {
public:
    static constexpr double kFirst = 600;  // so deep lies the first shore

    ~TheDeep() { close(); }
    void open(beyond::Graphics& graphics, const beyond::Size& canvas, double fine);  // `fine`: so many pixels it draws for each one of the canvas, across and down
    void close();
    // Into the target that is set now, which is the canvas
    void draw(const beyond::TiltedCamera& camera, const beyond::Hour& hour, double time);
    size_t quads() const { return quads_; }

private:
    struct Piece {  // of the mesh, and where it lies
        uint32_t first = 0, count = 0;
        beyond::Rectangle part;
        double low = 0, high = 0;
    };
    struct Smoke { double x, y, z, size; };
    struct Lamp { double x, y, z, size, sleeps; Point out; };  // behind an open door that looks to `out`. Who `sleeps` longest, from 0 to 1, goes to bed first

    void make_page();
    void make_body();
    void draw_body(const beyond::TiltedCamera& camera, const beyond::Hour& hour, double time);
    bool hides(const Point& eye, const Point& at, double height) const;
    void draw_smoke(const beyond::TiltedCamera& camera, const beyond::Colour& light, double time) const;
    void draw_lamps(const beyond::TiltedCamera& camera, const beyond::Hour& hour, double time) const;

    beyond::Graphics* graphics_ = nullptr;
    int painter_ = -1, rock_ = -1, water_ = -1, mist_ = -1;
    int page_ = 0, canvas_ = 0, mesh_ = 0;
    size_t quads_ = 0;
    beyond::Size size_;
    std::vector<Piece> ground_, body_;
    Piece bottom_, pillars_, veils_[2];
    std::vector<Smoke> smokes_;
    std::vector<Lamp> lamps_;
    std::vector<float> lines_[4];  // the edge of each shore, every ten steps
    double lines_from_ = 0;
};

}  // namespace reclaim
