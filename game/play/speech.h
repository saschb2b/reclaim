// Where the words of somebody stand: above their head, or below their feet if somebody else would disappear behind them. A thin line leads to whoever speaks.
#pragma once

#include <vector>

#include "game/play/page_parts.h"
#include "game/rules/numbers.h"

namespace reclaim {

struct Box {
    double left = 0, top = 0, right = 0, bottom = 0;
    bool meets(const Box& other) const { return left < other.right && right > other.left && top < other.bottom && bottom > other.top; }
};

// Where words that are so wide and high stand for somebody. Pixels of the screen. Nothing here needs a picture, so a test can ask it.
class Speech {
public:
    void begin() { is_new_ = true; }
    // `body`: from the top of the head to the feet of whoever speaks. `others`: who must not disappear behind the words.
    Box place(const Box& body, const std::vector<Box>& others, double wide, double high, const PageSize& page);
    double there() const { return there_; }  // from 0 to 1, how much of the words one sees after they have changed sides
    // From the words to whoever speaks. Both ends are the same if they stand too close for a line.
    struct Line { Point from, to; };
    Line line(const Box& words, const Box& body, const PageSize& page) const;

private:
    bool is_new_ = true, below_ = false;
    double there_ = 1;
    double aside_ = 0;  // so much further away from the body, so that nobody is covered
};

}  // namespace reclaim
