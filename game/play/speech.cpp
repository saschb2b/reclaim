#include "game/play/speech.h"

namespace reclaim {

namespace {

constexpr double kOver = 10, kAir = 2;  // from the words to the head, and from the line to the head
constexpr double kTop = 9;              // from the upper and the lower edge of the screen

}  // namespace

Box Speech::place(const Box& body, const std::vector<Box>& others, double wide, double high, const PageSize& page) {
    const double s = page.s, side = kEdge * s, end = kTop * s;
    const double middle = clamp((body.left + body.right) / 2, side + wide / 2, page.w - side - wide / 2);
    const auto at = [&](bool below, double aside) {
        const double top = below ? body.bottom + kOver * s + aside : body.top - kOver * s - high - aside;
        const double kept = clamp(top, end, page.h - end - high);
        return Box{middle - wide / 2, kept, middle + wide / 2, kept + high};
    };
    // How much further the words have to go until nobody stands behind them
    const auto needs = [&](bool below) {
        double aside = 0;
        for (size_t i = 0; i <= others.size(); i++) {
            const Box words = at(below, aside);
            for (const Box& one : others) if (words.meets(one)) aside += below ? one.bottom + kAir * s - words.top : words.bottom - one.top + kAir * s;
        }
        return aside;
    };
    const auto covers = [&](const Box& words) {
        for (const Box& one : others) if (words.meets(one)) return true;
        return words.meets(body);
    };
    if (is_new_) {
        is_new_ = false, aside_ = 0, there_ = 1;
        const bool is_seen = body.bottom > 0 && body.top < page.h;
        // Long words above two who sit behind each other can run out of picture. Below there may still be room.
        const auto is_free = [&](bool below) { return !covers(at(below, needs(below))); };
        below_ = is_seen && covers(at(false, 0)) && (!covers(at(true, 0)) || (!is_free(false) && is_free(true)));
        aside_ = needs(below_);
    } else if (at(below_, 0).meets(body) && !at(!below_, 0).meets(body)) {
        // Whoever speaks has come to the edge of the picture, and the words cannot go any further. They fade in anew on the other side.
        below_ = !below_, there_ = 0;
        aside_ = needs(below_);
    } else {
        there_ = std::min(1.0, there_ + 0.12);
        aside_ += std::max(0.0, needs(below_) - aside_) * 0.12;  // It never comes back while the words stand.
    }
    return at(below_, aside_);
}

Speech::Line Speech::line(const Box& words, const Box& body, const PageSize& page) const {
    const double s = page.s, across = 3 * s;
    const Point to{(body.left + body.right) / 2, below_ ? body.bottom : body.top};
    const Point from{clamp(to.x, words.left - across, words.right + across), clamp(to.y, words.top, words.bottom)};
    const double far = length(to.x - from.x, to.y - from.y), goes = far - kAir * s;
    if (goes < 2 * s) return {from, from};
    return {from, {from.x + (to.x - from.x) * goes / far, from.y + (to.y - from.y) * goes / far}};
}

}  // namespace reclaim
