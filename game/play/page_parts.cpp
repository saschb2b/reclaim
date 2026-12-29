#include "game/play/page_parts.h"

#include <cmath>

namespace reclaim {

namespace {

constexpr double kGap = 3.6, kNext = 15;  // from a button to its word, and from there to the next button

}  // namespace

void darken_aside(Ink& ink, const PageSize& page) {
    ink.fade(0, 0, page.w * (page.w > 1.5 * page.h ? 0.52 : 0.66), page.h, 0x090808, 0.86, true);
}

void draw_line(Ink& ink, const PageSize& page, double left, double y, double wide) {
    constexpr double kFull = 0.45;  // so much of it before it gets weaker
    const double thick = std::max(1.0, std::round(0.42 * page.s)), at = std::round(y);
    ink.block(left, at, wide * kFull, thick, kGold, 1);
    ink.fade(left + wide * kFull, at, wide * (1 - kFull), thick, kGold, 1, true);
}

double draw_words(Ink& ink, const PageSize& page, const std::vector<std::string_view>& words, int chosen) {
    const double s = page.s, left = kEdge * s, first = page.h - (kLast + kLine * static_cast<double>(words.size() - 1)) * s;
    double y = first;
    for (const std::string_view word : words) {
        const bool is_it = chosen-- == 0;
        if (is_it) draw_line(ink, page, left, y + 7.6 * s, 118 * s);
        ink.write(Face::kHead, word, left, y, kWord * s, is_it ? kGold : kWhite);
        y += kLine * s;
    }
    return first;
}

double draw_sentence(Ink& ink, const PageSize& page, std::string_view words, double left, double y, double wide) {
    const double high = kSmall * page.s;
    while (!words.empty()) {
        size_t end = words.size();
        while (ink.wide(Face::kText, words.substr(0, end), high) > wide) {
            const size_t gap = words.rfind(' ', end - 1);
            if (gap == std::string_view::npos || gap == 0) break;
            end = gap;
        }
        ink.write(Face::kText, words.substr(0, end), left, y, high);
        words.remove_prefix(std::min(end + 1, words.size()));
        y += 14.5 * page.s;
    }
    return y;
}

void draw_foot(Ink& ink, const PageSize& page, const Deed& back, std::initializer_list<Deed> others) {
    const double s = page.s, y = page.h - kFoot * s;
    ink.fade(0, page.h, page.w, -0.16 * page.h, 0x090808, 0.88, false);
    // Gives how wide it is. Without light it is only measured.
    const auto put = [&](const Deed& deed, double left, double light) {
        double x = left;
        for (const Key key : deed.keys) x += ink.button(key, x, y, kButton * s, light) + kGap * s;
        ink.write(Face::kText, deed.word, x, y, kSmall * s, kWhite, light);
        return x + ink.wide(Face::kText, deed.word, kSmall * s) - left;
    };
    if (back.keys.size()) put(back, kEdge * s, 1);
    double right = page.w - kEdge * s;
    for (const Deed* deed = others.end(); deed != others.begin();) {
        deed--;
        right -= put(*deed, 0, 0);
        put(*deed, right, 1);
        right -= kNext * s;
    }
}

}  // namespace reclaim
