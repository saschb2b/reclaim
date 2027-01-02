#include "game/play/page_parts.h"

#include <cmath>

namespace reclaim {

namespace {

constexpr double kGap = 3.6, kNext = 15;  // from a button to its word, and from there to the next button

}  // namespace

void darken_aside(Ink& ink, const PageSize& page) {
    ink.fade(0, 0, page.w * (page.w > 1.5 * page.h ? 0.52 : 0.66), page.h, 0x090808, 0.86, true);
}

void draw_line(Ink& ink, const PageSize& page, double left, double y, double wide, double alpha) {
    constexpr double kFull = 0.45;  // so much of it before it gets weaker
    const double thick = std::max(1.0, std::round(0.42 * page.s)), at = std::round(y);
    ink.block(left, at, wide * kFull, thick, kGold, alpha);
    ink.fade(left + wide * kFull, at, wide * (1 - kFull), thick, kGold, alpha, true);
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

std::vector<std::string> split(const Ink& ink, Face face, std::string_view words, double high, double wide) {
    std::vector<std::string> rows;
    while (!words.empty()) {
        size_t end = std::min(words.find('\n'), words.size());
        while (ink.wide(face, words.substr(0, end), high) > wide) {
            const size_t gap = words.rfind(' ', end - 1);
            if (gap == std::string_view::npos || gap == 0) break;
            end = gap;
        }
        rows.emplace_back(words.substr(0, end));
        words.remove_prefix(std::min(end + 1, words.size()));
    }
    return rows;
}

double draw_sentence(Ink& ink, const PageSize& page, std::string_view words, double left, double y, double wide) {
    const double high = kSmall * page.s;
    for (const auto& row : split(ink, Face::kText, words, high, wide)) {
        ink.write(Face::kText, row, left, y, high);
        y += 14.5 * page.s;
    }
    return y;
}

double draw_sign(Ink& ink, const PageSize& page, Key key, std::string_view word, double middle, double y, double alpha, double hold) {
    const double s = page.s, button = kButton * s, high = kSmall * s, sign = ink.button(key, 0, 0, button, 0);
    const double wide = sign + kGap * s + ink.wide(Face::kText, word, high), left = middle - wide / 2;
    if (alpha <= 0) return wide;
    ink.button(key, left, y, button, alpha);
    ink.write(Face::kText, word, left + sign + kGap * s, y, high, kWhite, alpha, 1, false);
    if (hold > 0) {
        const double under = y + 9 * s, thick = std::max(1.0, 0.8 * s);
        ink.block(left, under, wide, thick, kWhite, 0.35 * alpha);
        ink.block(left, under, wide * std::min(1.0, hold), thick, kGold, alpha);
    }
    return wide;
}

void draw_place(Ink& ink, const PageSize& page, std::string_view name, double alpha) {
    const double s = page.s, y = page.h - kLast * s, high = 1.35 * kWord * s;
    if (alpha <= 0) return;
    ink.corner(300 * s, 150 * s, page.h, 0.6 * alpha);
    const bool was = ink.on_land;
    ink.on_land = false;
    ink.write(Face::kHead, name, kEdge * s, y, high, kWhite, alpha);
    ink.on_land = was;
    draw_line(ink, page, kEdge * s, y + 10.5 * s, 118 * s, alpha);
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
