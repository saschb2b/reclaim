// Screen pixels. The height of the H measures the letters. Colours here are RGB.
#pragma once

#include <array>
#include <map>
#include <string>
#include <string_view>
#include <vector>

#include "draw/graphics.h"
#include "game/play/buttons.h"
#include "game/rules/numbers.h"

namespace reclaim {

constexpr unsigned kCream = 0xfff2d6, kGold = 0xffbf68, kWhite = 0xf4f0e6;
enum class Face { kHead, kText };  // what one chooses and what somewhere is called, and what one reads. tools/letters.py says which letters these are.
enum class Sign { kHome, kFlame, kSpiral, kSeed, kHer, kStick, kKey };  // in the order of tools/pages/signs.py

class Ink {
public:
    Ink(beyond::Graphics& graphics, const beyond::Input& devices) : g_(graphics), devices_(devices) {}
    bool open();
    double width(std::string_view words, double high, Face face = Face::kText) const { return wide(face, words, high); }
    void text(std::string_view words, double middle, double y, double high, unsigned colour = kCream, double alpha = 1, double revealed = 1, Face face = Face::kText);
    void block(double x, double y, double wide, double high, unsigned colour, double alpha);
    void fade(double x, double y, double wide, double high, unsigned colour, double alpha, bool across);
    void heart(double x, double y, double size, double full, double flash, double gleam, double alpha);
    double hint(Key key, std::string_view word, double high) const;
    void hint(Key key, std::string_view word, double x, double y, double high, double alpha, double hold = 0, unsigned colour = kCream);
    // For the pages. Words begin at `left`, with the middle of an H at y. Below words and signs lies a soft shade, so that they stand on the land without a rim.
    bool on_land = true;  // a page with a dark ground needs none
    double wide(Face face, std::string_view words, double high) const { return line(letters(face), words, high, 0, 0, 0, 0); }
    // On whole pixels, unless they go with somebody.
    void write(Face face, std::string_view words, double left, double y, double high, unsigned colour = kWhite, double alpha = 1, double revealed = 1, bool stands = true);
    // A thin white line with a little dark round it
    void stroke(double x, double y, double to_x, double to_y, double thick, double alpha);
    // The lower left corner gets darker, and nobody sees where that ends.
    void corner(double wide, double high, double height, double alpha);
    void sign(Sign sign, double x, double y, double side, double turn = 0, unsigned colour = kWhite, double alpha = 1);
    // A line through these points of the screen, as sharp as the screen is. If the last one is the first one, it closes.
    void pen(const std::vector<Point>& path, double thick, unsigned colour, double alpha);
    // What one presses, as a controller or a keyboard has it, from its left edge on. Gives how wide it is. With no alpha it is only measured.
    double button(Key key, double left, double y, double high, double alpha = 1, unsigned colour = kWhite);
    // One key with this name in it. A wide key is a long one.
    void key(std::string_view name, double left, double y, double wide, double high, double alpha = 1, unsigned colour = kWhite);
    void loading(int width, int height, double seconds, double done);

private:
    struct Letter { int index; double advance; };
    struct Letters {
        int sheet = 0;
        std::map<uint32_t, Letter> all;
        std::map<uint64_t, double> pairs;
    };
    bool open(Letters& letters, const std::string& name);
    const Letters& letters(Face face) const { return faces_[static_cast<size_t>(face)]; }
    double line(const Letters& letters, std::string_view words, double high, double x, double y, uint32_t colour, double reveal) const;
    void shade(double x, double y, double wide, double high, double alpha);
    void part(Sign sign, double x, double y, double side, double turn, uint32_t colour, double from = 0, double to = 1, double stretch = 1) const;
    void quad(int texture, double x, double y, double w, double h, uint32_t colour, float u = 0, float v = 0, float du = 1, float dv = 1) const;
    int texture(const std::string& path);
    double key_width(Key key, double high) const;
    beyond::Graphics& g_;
    const beyond::Input& devices_;
    std::array<Letters, 2> faces_;
    std::map<std::string, int> textures_;
    double last_ = 0, part_ = 0, there_ = 0;
    int type_ = 0, heart_ = 0, glyph_ = 0, signs_ = 0, glass_ = 0, shadow_ = 0;
};

}  // namespace reclaim
