// Screen pixels. The height of the H measures the letters. Colours here are RGB.
#pragma once

#include <map>
#include <string>
#include <string_view>

#include "draw/graphics.h"
#include "system/input.h"

namespace reclaim {

constexpr unsigned kCream = 0xfff2d6, kGold = 0xffbf68;
enum class Key { kUse, kBack, kSweep, kStone, kEmber, kRoll, kPrevious, kNext };

class Ink {
public:
    Ink(beyond::Graphics& graphics, const beyond::Input& devices) : g_(graphics), devices_(devices) {}
    bool open();
    double width(std::string_view words, double high) const;
    void text(std::string_view words, double middle, double y, double high, unsigned colour = kCream, double alpha = 1, double revealed = 1);
    void block(double x, double y, double wide, double high, unsigned colour, double alpha);
    void fade(double x, double y, double wide, double high, unsigned colour, double alpha, bool across);
    void heart(double x, double y, double size, double full, double flash, double gleam, double alpha);
    double hint(Key key, std::string_view word, double high) const;
    void hint(Key key, std::string_view word, double x, double y, double high, double alpha, double hold = 0, unsigned colour = kCream);
    void loading(int width, int height, double seconds, double done);

private:
    struct Letter { int index; double advance; };
    double line(std::string_view words, double high, double x, double y, uint32_t colour, double reveal) const;
    void quad(int texture, double x, double y, double w, double h, uint32_t colour, float u = 0, float v = 0, float du = 1, float dv = 1) const;
    int texture(const std::string& path);
    double key_width(Key key, double high) const;
    beyond::Graphics& g_;
    const beyond::Input& devices_;
    std::map<uint32_t, Letter> letters_;
    std::map<uint64_t, double> pairs_;
    std::map<std::string, int> textures_;
    double last_ = 0, part_ = 0, there_ = 0;
    int type_ = 0, heart_ = 0, glyph_ = 0, sheet_ = 0, glass_ = 0, shadow_ = 0;
};

}  // namespace reclaim
