// The water of the land as the engine wants it: how deep it is at every pixel (RoomModel::Pools), as what lies free on the floors of its castles and on the
// ground of its forest. It has no bank. The ground goes on below it, its edge follows every lump of that, and one sees through it as far as it is shallow.
//
// It comes when it comes (Land::when), and then it rises: it stands in the lowest places first, and those grow together.
#pragma once

#include <cstdint>
#include <vector>

#include "draw/graphics.h"
#include "game/rules/land.h"

namespace reclaim {

class Pool {
public:
    explicit Pool(beyond::Graphics& graphics) : graphics_(graphics) {}
    Pool(const Pool&) = delete;
    Pool& operator=(const Pool&) = delete;

    // For a part of the land, `inside` and `when` at the corners of its cells. Without any water there it has no picture. Whoever gets that takes it away again
    // (RoomModel::remove).
    // `rises`: how long the water takes until it stands where it will, in the measure of `when`. If it comes `slowly`, every pixel has its own time, or one would
    // see the cells at its edge.
    void open(double left, double top, int columns, int rows, const std::vector<float>& inside, const std::vector<float>& when, double rises = 0.075, bool slowly = false);
    // The water has come so far. Only what has changed is sent. False: it looks as before
    bool follow(double wake);
    int texture() const { return texture_; }
    // How deep it is by now, in pixels. Below 0 the ground is so much higher.
    double deep_at(double x, double y) const;

private:
    int wide() const { return columns_ * kCell; }

    beyond::Graphics& graphics_;
    double left_ = 0, top_ = 0, wake_ = -1, rises_ = 1;
    int columns_ = 0, rows_ = 0, texture_ = 0;
    std::vector<uint8_t> deep_;      // of every pixel in the end, as the texture has it
    std::vector<float> when_;        // of every cell
    std::vector<uint32_t> shown_;
    std::vector<float> fine_;        // when it comes to every pixel, only if it comes slowly
    std::vector<float> last_;        // and to the last one of every cell
    double first_ = -1e6, still_ = 1e6;  // Before the one and after the other nothing of it changes.
};

}  // namespace reclaim
