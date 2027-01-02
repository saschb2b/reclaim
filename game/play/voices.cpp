#include "game/play/voices.h"

#include <cmath>

namespace reclaim {

namespace {

constexpr double kSaid = 8.8, kRow = 14.5;  // how high an H is, and from line to line. The whole letters are 46 pixels high at 1080p.
constexpr double kWidest = 176;             // 32 letters fit
constexpr double kTall = 25, kSits = 19, kHalf = 6;  // of a body, in pixels of the land
constexpr double kStone = 30, kJar = 9;     // and of what Taper looks at after days without her

// No word stands alone in the last row, if the others can take less.
std::vector<std::string> rows_of(const Ink& ink, std::string_view words, double high, double wide) {
    auto rows = split(ink, Face::kText, words, high, wide);
    for (double less = wide - high / 2; rows.size() > 1 && rows.back().find(' ') == std::string::npos && less > wide / 2; less -= high / 2) {
        auto others = split(ink, Face::kText, words, high, less);
        if (others.size() != rows.size()) break;
        rows = std::move(others);
    }
    return rows;
}

}  // namespace

void Voices::resume(const State& state) {
    now_ = state.caption.there() ? state.caption : state.saying;
    waiting_ = {};
    if (state.caption.there() && state.saying.there()) waiting_ = state.saying, waiting_.t = 0;
    speech_.begin();
}

void Voices::step(const State& state) {
    // In a talk the rules say how long everything stands, and a press ends a line at once.
    const bool talked = talks_;
    talks_ = state.talk.on();
    if (talks_ || (talked && !state.saying.there())) {
        now_ = state.saying, waiting_ = {}, pause_ = 0;
        if (now_.t == 0) speech_.begin();
        return;
    }
    // Let the first voice finish. The next still gets its full time after a short silence.
    if (pause_) pause_--;
    if (now_.there() && (now_.t += 1. / 60) >= now_.lasts) now_ = {}, pause_ = 18;
    if (state.cut.kind == Cut::kFade) {
        now_ = waiting_ = {};
        pause_ = 0;
        return;
    }
    for (const Text* one : {&state.caption, &state.saying}) if (one->there() && one->t == 0) waiting_ = *one;
    if (quiet() && waiting_.there()) {
        now_ = waiting_;
        waiting_ = {};
        speech_.begin();
    }
}

void Voices::draw(Ink& ink, const State& state, const LandView& view, const PageSize& page) {
    box_ = body_ = {};
    if (!now_.there()) return;
    const double s = page.s, high = kSaid * s;
    const auto stands = [&](double x, double y, double tall) {
        const double ground = state.land.height_at(x, y);
        const auto head = view.seen(x, y, ground + tall), foot = view.seen(x, y, ground), side = view.seen(x + kHalf, y, ground);
        const double half = std::abs(side.x - foot.x) * page.w;
        return Box{head.x * page.w - half, head.y * page.h, head.x * page.w + half, foot.y * page.h};
    };
    std::vector<Box> others;
    const bool is_hero = now_.who < 0, is_there = !is_hero && static_cast<size_t>(now_.who) < state.people.size();
    const Box hero = stands(state.hero.x, state.hero.y, state.kneels() ? kSits : kTall);
    if (is_hero) body_ = hero;
    else others.push_back(hero);
    for (size_t i = 0; i < state.people.size(); i++) {
        const Person& one = state.people[i];
        const Box body = stands(one.x, one.y, one.seat || one.small ? kSits : kTall);
        if (static_cast<int>(i) == now_.who) body_ = body;
        else if (!one.inside) others.push_back(body);
    }
    // She shows with her eyes where she wants to go, and to whom she talks.
    if (is_hero && state.after_days.sits) {
        others.push_back(stands(state.after_days.to.x, state.after_days.to.y, kStone));
        if (state.jar.is_down) others.push_back(stands(state.jar.at.x, state.jar.at.y, kJar));
    }
    if (!is_hero && !is_there) body_ = stands(now_.at.x, now_.at.y, kTall);

    const auto rows = rows_of(ink, now_.text, high, std::min(kWidest * s, page.w - 2 * kEdge * s));
    double wide = 0;
    for (const auto& row : rows) wide = std::max(wide, ink.wide(Face::kText, row, high));
    const double tall = (static_cast<double>(rows.size()) - 1) * kRow * s + 1.5 * high;
    box_ = speech_.place(body_, others, wide, tall, page);
    covers_ = false, rows_ = static_cast<int>(rows.size());
    for (const Box& one : others) covers_ = covers_ || box_.meets(one);
    const double alpha = speech_.there() * smooth(0, 7, now_.t * 60) * smooth(0, 5, (now_.lasts - now_.t) * 60);
    const auto line = speech_.line(box_, body_, page);
    double y = box_.top + 0.75 * high;
    const double middle = (box_.left + box_.right) / 2;
    ink.stroke(line.from.x, line.from.y, line.to.x, line.to.y, std::max(1.0, 0.5 * s), alpha);
    for (const auto& row : rows) {
        ink.write(Face::kText, row, middle - ink.wide(Face::kText, row, high) / 2, y, high, kWhite, alpha, 1, false);
        y += kRow * s;
    }
}

}  // namespace reclaim
