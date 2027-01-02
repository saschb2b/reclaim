// Where the words of somebody stand, asked without a picture.
#include "game/play/speech.h"
#include "game/play/rows.h"
#include "system_checks.h"

namespace {

using namespace reclaim;
using beyond::check;

Box body(double x, double foot, const PageSize& page) { return {x - 6 * page.s, foot - 30 * page.s, x + 6 * page.s, foot}; }

bool inside(const Box& words, const PageSize& page) {
    return words.left >= kEdge * page.s - 0.01 && words.right <= page.w - kEdge * page.s + 0.01 && words.top >= 0 && words.bottom <= page.h;
}

void on(int width, int height) {
    const PageSize page(width, height);
    const double wide = 130 * page.s, high = 13 * page.s, x = page.w / 2, y = page.h / 2;

    Speech speech;
    const Box one = body(x, y, page);
    Box words = speech.place(one, {}, wide, high, page);
    auto line = speech.line(words, one, page);
    check(words.bottom < one.top, "words stand above the head");
    check(std::abs(line.from.x - x) < 0.01 && std::abs(line.to.x - x) < 0.01 && line.to.y < one.top && line.from.y == words.bottom, "the line goes straight down to the head");

    // Outside of the picture on each side
    for (const Point& at : {Point{-page.w / 2, y}, Point{page.w * 1.5, y}, Point{x, -page.h}, Point{x, page.h * 2}, Point{-page.w, -page.h}}) {
        speech.begin();
        const Box away = body(at.x, at.y, page);
        words = speech.place(away, {}, wide, high, page);
        line = speech.line(words, away, page);
        check(inside(words, page), "words stay on the page");
        check(line.to.x < 0 || line.to.x > page.w || line.to.y < 0 || line.to.y > page.h, "the line leads out of the picture");
    }

    // Somebody right behind whoever speaks, or right in front as well
    speech.begin();
    const Box behind = body(x, y - 18 * page.s, page), before = body(x + 9 * page.s, y + 22 * page.s, page);
    words = speech.place(one, {behind}, wide, high, page);
    check(!words.meets(behind) && !words.meets(one) && words.top > one.bottom, "words go below the feet when somebody stands behind");
    speech.begin();
    words = speech.place(one, {behind, before}, wide, high, page);
    check(!words.meets(behind) && !words.meets(before) && !words.meets(one), "words cover none of three");

    // Somebody walks behind the words while they stand: they give way without a jump and do not come back.
    speech.begin();
    Box last = speech.place(one, {}, wide, high, page);
    for (int i = 0; i < 90; i++) {
        words = speech.place(one, {behind}, wide, high, page);
        check(std::abs(words.top - last.top) < 5 * page.s, "words do not jump");
        last = words;
    }
    check(!words.meets(behind), "words have given way");
    check(std::abs(speech.place(one, {}, wide, high, page).top - last.top) < 0.5 * page.s, "words stay where they are");

    // Four rows, and who sits behind leaves no room for them above.
    speech.begin();
    const double rows = 57 * page.s;
    const Box far_up = body(x, 80 * page.s, page), last_up = body(x - 16 * page.s, 48 * page.s, page), next_to = body(x + 9 * page.s, 100 * page.s, page);
    words = speech.place(far_up, {last_up, next_to}, wide, rows, page);
    check(inside(words, page) && !words.meets(far_up) && !words.meets(last_up) && !words.meets(next_to), "four rows find the side that has room");

    // Close to the upper edge there is no room above the head.
    speech.begin();
    const Box high_up = body(x, 32 * page.s, page);
    words = speech.place(high_up, {}, wide, high, page);
    check(inside(words, page) && !words.meets(high_up), "words go below the feet at the upper edge");

    // Whoever speaks walks out at each edge: the words never cover them, and stay on the page.
    for (const Point& way : {Point{0, -1}, Point{0, 1}, Point{-1, 0}, Point{1, 0}}) {
        speech.begin();
        for (int i = 0; i < 400; i++) {
            const Box goes = body(x + way.x * i * 2 * page.s, y + way.y * i * 2 * page.s, page);
            words = speech.place(goes, {}, wide, high, page);
            if (inside(words, page) && !words.meets(goes)) continue;
            check(false, "words keep clear of whoever leaves the picture");
            break;
        }
        check(way.y == 0 || speech.there() == 1, "words are all there again after they have changed sides");
    }
}

void rows() {
    const auto measure = [](std::string_view line) { return static_cast<double>(line.size()); };
    using Lines = std::vector<std::string>;
    check(balanced_rows("one two three four", 14, measure) == Lines{"one two", "three four"}, "no last word on its own");
    check(balanced_rows("a b c d e f g h", 6, measure) == Lines{"a b c", "d e f", "g h"}, "keep the row count");
    check(balanced_rows("a b c d\n\none two three four", 14, measure) == Lines{"a b c d", "", "one two", "three four"}, "keep deliberate breaks");
    check(balanced_rows("abc abcdef abc", 3, measure) == Lines{"abc", "abcdef", "abc"}, "never break a word");
}

}  // namespace

int main() {
    rows();
    on(1920, 1080);
    on(640, 480);
    return beyond::result();
}
