// The twelve controllers of the Controls page, on a wide page and on a narrow one, with sticks and without: every line leads to its button and crosses no other,
// and the names keep apart and stay on the page.
#include <algorithm>
#include <string>

#include "game/play/controllers_drawn.h"
#include "system_checks.h"

namespace {

using reclaim::Key;
using reclaim::Point;

constexpr double kEdge = 27, kHigh = 7.9;  // page_parts.h

struct Box { double left, right, top, foot; };

// The widest of these words, Sweep, is four times as wide as an H is high, and the widest letters are those of Map.
Box box_of(const reclaim::PadName& name) {
    const double wide = kHigh * std::min(4.0, 0.87 * static_cast<double>(name.word.size())), left = name.to_left ? name.at.x - wide : name.at.x;
    return {left - (name.has_sign ? reclaim::kPadSign : 0), left + wide, name.at.y - kHigh / 2, name.at.y + kHigh / 2};
}

double side_of(const Point& a, const Point& b, const Point& c) { return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x); }

bool cross(const Point& a, const Point& b, const Point& c, const Point& d) {
    return side_of(a, b, c) * side_of(a, b, d) <= 0 && side_of(c, d, a) * side_of(c, d, b) <= 0 &&
           std::max(a.x, b.x) >= std::min(c.x, d.x) && std::max(c.x, d.x) >= std::min(a.x, b.x) &&
           std::max(a.y, b.y) >= std::min(c.y, d.y) && std::max(c.y, d.y) >= std::min(a.y, b.y);
}

template <class See> void each_part(const reclaim::Path& path, See see) {
    for (size_t i = 0; i + 1 < path.size(); i++) see(path[i], path[i + 1]);
}

double far_from(const Point& p, const Point& a, const Point& b) {
    const double dx = b.x - a.x, dy = b.y - a.y, all = dx * dx + dy * dy;
    const double part = all > 0 ? reclaim::clamp(((p.x - a.x) * dx + (p.y - a.y) * dy) / all, 0.0, 1.0) : 0;
    return reclaim::length(p.x - a.x - dx * part, p.y - a.y - dy * part);
}

void look_at(beyond::ControllerKind kind, bool is_small, double wide) {
    using beyond::check;
    const auto pad = reclaim::draw_pad(kind, is_small, wide);
    const std::string which = std::string(beyond::name_of(kind)) + (is_small ? ", small" : "") + (wide < 500 ? ", narrow: " : ": ");
    check(pad.names.size() == (is_small ? 8u : 9u), (which + "six deeds, walk, map and pause").c_str());
    for (const auto& line : pad.lines) for (const Point& one : line.path) {
        if (std::abs(one.x) < wide / 2 - kEdge && one.y > -112 && one.y < 122) continue;
        check(false, (which + "it stays on the page").c_str());
        break;
    }
    for (size_t i = 0; i < pad.names.size(); i++) {
        const auto& name = pad.names[i];
        const std::string who = which + std::string(name.word);
        const Box box = box_of(name);
        check(box.left >= -wide / 2 + kEdge && box.right <= wide / 2 - kEdge && box.top > -112, (who + " stands on the page").c_str());
        const Point begin = name.path.front();
        if (name.key != Key::kMove && !name.has_sign && reclaim::binding(name.key).pad < 4) {
            const Point own = pad.faces[static_cast<size_t>(reclaim::binding(name.key).pad)];
            check(reclaim::length(begin.x - own.x, begin.y - own.y) < 0.36 * pad.face, (who + " leads to its button").c_str());
            for (const Point& other : pad.faces) {
                if (&other == &pad.faces[static_cast<size_t>(reclaim::binding(name.key).pad)]) continue;
                double nearest = 1e9;
                each_part(name.path, [&](const Point& a, const Point& b) { nearest = std::min(nearest, far_from(other, a, b)); });
                check(nearest > 0.35 * pad.face, (who + " keeps off the other buttons").c_str());
            }
        }
        for (size_t k = i + 1; k < pad.names.size(); k++) {
            const auto& other = pad.names[k];
            const Box two = box_of(other);
            const std::string both = who + " and " + std::string(other.word);
            check(box.right < two.left || two.right < box.left || box.foot < two.top || two.foot < box.top, (both + " keep apart").c_str());
            bool meet = false;
            each_part(name.path, [&](const Point& a, const Point& b) { each_part(other.path, [&](const Point& c, const Point& d) { meet = meet || cross(a, b, c, d); }); });
            check(!meet, (both + " do not cross").c_str());
        }
    }
}

}  // namespace

int main() {
    for (int kind = 0; kind < beyond::kControllerKinds; kind++) for (const bool is_small : {false, true}) for (const double wide : {1600 / 3., 400.}) look_at(static_cast<beyond::ControllerKind>(kind), is_small, wide);
    double widest = 0;
    for (const auto& key : reclaim::keyboard_places()) widest = std::max(widest, key.left + key.wide);
    beyond::check(std::abs(widest - reclaim::kKeysWide) < 1e-9, "all rows of the keyboard end within it");
    for (const auto& button : reclaim::kButtons) {
        if (button.action == Key::kBack) continue;  // Esc lies outside of this block.
        beyond::check(std::any_of(reclaim::keyboard_places().begin(), reclaim::keyboard_places().end(), [&](const auto& key) { return key.code == button.key; }), "every key of the game lies on it");
    }
    return beyond::result();
}
