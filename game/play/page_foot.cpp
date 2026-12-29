#include "game/play/page_foot.h"

namespace reclaim {

namespace {

constexpr double kGap = 3.6, kNext = 15;  // from a button to its word, and from there to the next button

}  // namespace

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
    put(back, kEdge * s, 1);
    double right = page.w - kEdge * s;
    for (const Deed* deed = others.end(); deed != others.begin();) {
        deed--;
        right -= put(*deed, 0, 0);
        put(*deed, right, 1);
        right -= kNext * s;
    }
}

}  // namespace reclaim
