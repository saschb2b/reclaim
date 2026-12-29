#include "game/play/screen.h"

#include "game/play/hand.h"

namespace reclaim {

namespace {

const char* speaker(const Rules& state, int who) {
    constexpr const char* names[] = {"", "Okka", "Fenna", "Tjark", "Jelle"};
    if (who < 0) return "Taper";
    if (static_cast<size_t>(who) >= state.people.size()) return "";
    return names[state.people[static_cast<size_t>(who)].kind];
}
}  // namespace

void Screen::begin() {
    meadow = {};
    hp_ = health_ = kHearts;
    flash_ = shine_ = visibility_ = lower_ = 0;
    voice_ = waiting_ = {};
    now_ = {};
    caption_ = waits_caption_ = above_ = hops_ = was_hold_ = false;
    place_ = true;
    hidden_ = pause_ = recent_ = step_ = better_ = 0;
    near_ = Act::kNone, side_ = -1;
    for (auto& device : used_) for (int& times : device) times = 0;
}

void Screen::resume(const Rules& state) {
    hp_ = health_ = state.hero.hp;
    caption_ = state.caption.there();
    voice_ = caption_ ? state.caption : state.saying;
    if (caption_ && state.saying.there()) {
        waiting_ = state.saying;
        waiting_.t = 0;
    }
}

void Screen::step(const Rules& state, const Input& input) {
    meadow.step(state, input);
    step_++;
    if (hidden_) hidden_--;
    if (recent_) recent_--;
    if (state.hero.hp != health_) {
        recent_ = 120;
        flash_ = 16;
        shine_ = 24;
        health_ = state.hero.hp;
    }
    hp_ += clamp(health_ - hp_, -0.05, 0.05);
    flash_ = std::max(0., flash_ - 1);
    shine_ = std::max(0., shine_ - 1);
    // Let the first voice finish. The next still gets its full time after a short silence.
    if (pause_) pause_--;
    if (voice_.there() && (voice_.t += 1. / 60) >= voice_.lasts) voice_ = {}, pause_ = 18;
    if (state.cut.kind == Cut::kFade) {
        voice_ = waiting_ = {};
        pause_ = 0;
    } else {
        for (const Text* one : {&state.caption, &state.saying}) {
            if (one->there() && one->t == 0) {
                waiting_ = *one;
                waits_caption_ = one == &state.caption;
            }
        }
        if (quiet() && waiting_.there()) {
            voice_ = waiting_;
            waiting_ = {};
            caption_ = waits_caption_;
            place_ = true;
        }
    }

    const bool pad = devices_.shows_controller();
    const int device = pad ? 1 + static_cast<int>(devices_.controllers.kind(devices_.controller_in_hand())) : 0;
    auto& used = used_[device];
    for (const Event& e : state.events) {
        if (e.kind == Event::kSweeps) used[kSweep]++;
        if (e.kind == Event::kThrows) used[input.ember ? kEmber : kThrow]++;
        if (e.kind == Event::kRolls || e.kind == Event::kGlides) used[kRoll]++;
    }
    if (near_ != Act::kNone && ((input.act && !was_hold_) || (was_hold_ && input.hold && state.hold == 0)))
        used[kSkills + static_cast<int>(near_)]++;
    near_ = state.near.act;
    was_hold_ = state.near.hold > 0;
    Prompt next;
    if (quiet() && !state.panel.open() && !state.cut.on() && state.dead <= 0 && !state.over) {
        const double still = state.hero.still * 60;
        if (near_ != Act::kNone) {
            if (state.hold > 0 || still >= 90 || used[kSkills + static_cast<int>(near_)] < 2)
                next = {near_ == Act::kLift ? "Lift" : state.near.word, Key::kUse, {state.near.x, state.near.y}, was_hold_ ? state.hold / state.near.hold : 0};
        } else if (state.signs.dodge > 0 || state.signs.run > 0) {
            const Key key = state.signs.dodge > 0 ? Key::kRoll : Key::kRun;
            next = {binding(key).verb, key, {state.hero.x, state.hero.y}, 0, true};
        } else if (state.hint >= 0 && !(state.is_home() && state.hearth_lit) && (used[state.hint] < 2 || still >= 240)) {
            const auto skill = static_cast<Skill>(state.hint);
            next = {binding(kSkillKeys[skill]).verb, kSkillKeys[skill], {state.hero.x, state.hero.y}};
            double best = 1e9;
            const auto nearer = [&](double x, double y) {
                const double far = length(state.hero.x - x, state.hero.y - y);
                if (far < best) best = far, next.at = {x, y};
            };
            if (skill == kSweep) {
                bool cleared = false;
                for (const Swept& leaf : state.swept) {
                    if (leaf.gone) cleared = true;
                    else nearer(leaf.x, leaf.y);
                }
                // Bare ground teaches the next stroke, even if the first came before her words.
                if (state.is_home() && (cleared || best >= 40)) next = {};
            }
            if (skill == kEmber) for (const Thing& t : state.land.things) if (t.kind == Thing::kFire) nearer(t.x, t.y);
        }
    }
    // NovaThing. A word leaves the first thing before it arrives at the next.
    if (now_.below && (now_.key == Key::kRun ? state.signs.run : state.signs.dodge) <= 0) visibility_ = 0;
    if (visibility_ <= 0 && !next.word.empty()) {
        now_ = next;
        side_ = -1;
    }
    const bool same = next.word == now_.word && next.key == now_.key &&
                      length(next.at.x - now_.at.x, next.at.y - now_.at.y) < 12;
    if (same && !next.word.empty()) {
        now_ = next;
        visibility_ = std::min(1., visibility_ + 1. / (hops_ ? 8 : 14));
        if (visibility_ >= 1) hops_ = false;
    } else {
        hops_ = !next.word.empty();
        visibility_ = std::max(0., visibility_ - 1. / (hops_ ? 6 : 8));
    }
}

void Screen::prompt(const Rules& state, const LandView& view) {
    if (!quiet() || visibility_ <= 0) return;
    const auto& p = now_;
    const auto hero = view.seen(state.hero.x, state.hero.y, 13);
    const auto place = view.seen(p.at.x, p.at.y, 7);
    const double x = place.x * w_, y = place.y * h_, half = ink.hint(p.key, p.word, hint_) / 2;
    const double gap = p.below ? 2.8 * hint_ : 3.5 * stage_ / 224 + hint_ * 1.15;
    const Point choices[] = {{x, y - gap}, {x, y + gap}, {x - half - gap, y}, {x + half + gap, y}};
    const int first = p.below || std::sin(state.hero.dir) > 0.5 ? 1 : 0;
    const auto fits = [&](int i) {
        const auto at = choices[i];
        if ((health_ < kHearts || recent_) && at.x + half > w_ - hint_ * 12 && at.y < hint_ * 5) return false;
        if (at.x < half + hint_ || at.x > w_ - half - hint_ || at.y < hint_ || at.y > h_ - 2 * hint_) return false;
        return std::abs(at.x - hero.x * w_) > half + hint_ || std::abs(at.y - hero.y * h_) > hint_ * 2.2;
    };
    int best = -1;
    for (int i : {first, 1 - first, 2, 3}) if (fits(i)) { best = i; break; }
    if (best < 0) return;
    if (p.below || side_ < 0 || !fits(side_) || (step_ % 6 == 0 && step_ >= better_)) side_ = best;
    if (side_ == best) better_ = step_ + 60;
    const auto at = choices[side_];
    ink.hint(p.key, p.word, at.x, at.y, hint_, smooth(0, 1, visibility_), p.hold);
}

std::vector<std::string> Screen::lines(const std::string& text, double high, double wide) const {
    std::vector<std::string> rows;
    size_t i = 0;
    while (i < text.size()) {
        size_t end = text.find_first_of(" \n", i);
        if (end == std::string::npos) end = text.size();
        const auto word = text.substr(i, end - i);
        if (!word.empty()) {
            if (rows.empty() || text[i - 1] == '\n' || ink.width(rows.back() + " " + word, high) > wide) rows.push_back(word);
            else rows.back() += " " + word;
        }
        i = end + 1;
    }
    return rows;
}

void Screen::passage(const std::string& text, double y, double high, double alpha, Face face) {
    const auto rows = lines(text, high, std::min(w_ * 0.86, 220 * s_));
    y -= (double(rows.size()) - 1) * high;
    for (const auto& row : rows) {
        ink.text(row, w_ / 2, y, high, kCream, alpha, 1, face);
        y += high * 2;
    }
}

void Screen::words(const Rules& state, const LandView& view) {
    const auto& say = voice_;
    if (say.there() && !caption_) {
        const double high = 9.5 * s_, wide = 160 * s_;
        const auto rows = lines(say.text, high, wide);
        const int count = static_cast<int>(rows.size());
        const double seconds = say.lasts / std::max(1, (count + 2) / 3);
        const int page = int(say.t / seconds), start = page * 3, n = std::min(count - start, 3);
        const double steps = 60 * (say.t - page * seconds);
        const double alpha = smooth(0, 7, steps) * smooth(0, 5, seconds * 60 - steps);
        const double many = clamp(count, 1.5, 3), tall = (16 + many * 15) * s_;
        const double below = top_ + stage_ * 0.907 - tall, above = top_ + 24 * s_;
        if (place_) {
            place_ = false;
            const auto hides = [&](double y, double x1, double y1) {
                const auto foot = view.seen(x1, y1);
                const auto head = view.seen(x1, y1, 26);
                return std::abs(foot.x * w_ - w_ / 2) < wide / 2 + 11 * s_ && foot.y * h_ >= y - 10 * s_ && head.y * h_ <= y + tall;
            };
            const auto& h = state.hero;
            const auto& a = say.at;
            const bool low = hides(below, h.x, h.y), up = hides(above, h.x, h.y);
            above_ = low && !up;
            lower_ = 0;
            if (say.who >= 0 && low == up) above_ = hides(below, a.x, a.y) && !hides(above, a.x, a.y);
            if (above_ && say.who >= 0 && hides(above, a.x, a.y) && !hides(below + stage_ * 0.06, h.x, h.y))
                above_ = false, lower_ = 0.06;
        }
        const double y = (above_ ? above : below + lower_ * stage_) + (above_ ? -4 : 4) * s_ * (1 - alpha);
        const double x = (w_ - wide) / 2;
        const auto row = [&](const std::string& text, double centre, double size, unsigned colour, double shown) {
            const double span = ink.width(text, size);
            ink.text(text, x + span / 2, centre, size, colour, alpha, shown);
        };
        const auto* name = speaker(state, say.who);
        if (*name) row(name, y - 2 * s_, 8 * s_, kGold, 1);
        for (int i = 0; i < n; i++) {
            const double at = y + (16 + (many - n) * 7.5 + 15 * i) * s_;
            row(rows[static_cast<size_t>(start + i)], at, high, kCream, clamp((steps - 3 - i * 4) / 6, 0, 1));
        }
    }
    const auto& cap = voice_;
    if (caption_ && cap.there()) passage(cap.text, top_ + stage_ * 0.83, 8 * s_,
                             smooth(0, 7, cap.t * 60) * smooth(0, 5, (cap.lasts - cap.t) * 60));
}

void Screen::hearts(const Rules& state, const LandView& view) {
    if (health_ == kHearts && !recent_) return;
    const double visible = health_ < kHearts ? 1 : smooth(0, 18, recent_);
    const double fit = stage_ / 224, status = std::max(std::min(fit, 2.), fit * 0.75);
    const double gap = std::max(17.4, 9.8 * status), side = gap + status * 0.9;
    const double left = w_ - 14 * status - kHearts * gap, y = 12 * status;
    const auto behind = [&](const Body& body) {
        const auto p = view.seen(body.x, body.y, 14);
        if (p.x * w_ > left - side && p.x * w_ < left + kHearts * gap + side && std::abs(p.y * h_ - y) < 2 * side) hidden_ = 40;
    };
    behind(state.hero);
    for (const auto& wolf : state.wolves) if (wolf.hp && !wolf.under) behind(wolf);
    for (int i = 0; i < kHearts; i++) {
        const double pulse = std::sin(state.time * kPi / 0.3);
        const double glow = health_ == 1 && !i ? 0.5 * pulse * pulse : std::sin(shine_ * kPi / 24);
        ink.heart(left + i * gap, y, side, hp_ - i, flash_ * 0.85 / 16, glow, visible * (1 - 0.8 * smooth(0, 12, hidden_) * (1 - smooth(0, 18, recent_))));
    }
}

void Screen::piece(const Rules& state, Piece which) {
    const auto skill = static_cast<Skill>(state.on[which]);
    const double left = w_ * 0.055;
    ink.fade(0, h_, w_, -h_ * 0.34, 0x090b10, 0.82, false);
    if (const auto* made = state.made(skill)) {
        const double title = 11 * s_, y = h_ * 0.764;
        const double width = ink.width(made->name, title, Face::kHead);
        ink.text(made->name, left + width / 2, y, title, kCream, 1, 1, Face::kHead);
        const char* from = Rules::name_of(which);
        ink.text(from, left + width + title + ink.width(from, 7 * s_) / 2, y, 7 * s_, kGold);
        std::string_view words = made->text;
        const auto end = words.find(". ");
        if (end != words.npos) words = words.substr(0, end + 1);
        const double high = std::min(7.5 * s_, (w_ - 2 * left) / ink.width(words, 1));
        ink.text(words, left + ink.width(words, high) / 2, h_ * 0.834, high, kCream, meadow.sentence());
    }

    const double high = std::min(8 * s_, w_ / 45), y = h_ * 0.925;
    const double keep = ink.hint(Key::kUse, "Keep", high);
    double widths[kSkills], total = keep;
    for (int i = 0; i < kSkills; i++) {
        widths[i] = ink.hint(kSkillKeys[i], binding(kSkillKeys[i]).verb, high);
        total += widths[i];
    }
    const double gap = std::min(22 * s_, (w_ - 2 * left - total) / kSkills);
    double x = left;
    for (int i = 0; i < kSkills; i++) {
        ink.hint(kSkillKeys[i], binding(kSkillKeys[i]).verb, x + widths[i] / 2, y, high, 1, 0, i == skill ? kGold : kCream);
        if (i == skill) ink.fade(x, y + high, widths[i] + gap / 2, s_, kGold, 1, true);
        x += widths[i] + gap;
    }
    ink.hint(Key::kUse, "Keep", w_ - left - keep / 2, y, high, 1);
}

void Screen::panel(const Rules& state) {
    const Panel& p = state.panel;
    if (const auto which = choosing(p); which != kPieces) return piece(state, which);
    constexpr const char* labels[] = {"Until morning", "Until night", "The wind", "The root", "Stay", "Get up"};
    const double mid = w_ / 2;
    double y = h_ * 0.38 - (double(p.rows.size()) - 1) * 11 * s_;
    ink.block(0, 0, w_, h_, 0x110e14, 0.62);
    for (size_t i = 0; i < p.rows.size(); i++) {
        const auto row = p.rows[i];
        const bool selected = int(i) == p.row;
        std::string label = labels[row];
        if (row == Panel::kWindRow || row == Panel::kRootRow) {
            const auto skill = static_cast<Skill>(state.on[row == Panel::kWindRow ? kWind : kRoot]);
            label += "    " + std::string(Rules::name_of(skill));
        }
        ink.text(label, mid, y, 10 * s_, selected ? kGold : kCream, selected ? 1 : 0.72, 1, Face::kHead);
        y += 22 * s_;
    }
    ink.hint(Key::kUse, "Choose", mid - 37 * s_, h_ * 0.91, hint_, 1);
    ink.hint(Key::kBack, "Back", mid + 37 * s_, h_ * 0.91, hint_, 1);
}

void Screen::draw(const Rules& state, const LandView& view, beyond::Size size) {
    const auto before = g_.settings();
    g_.set_filter(true);
    w_ = size.width, h_ = size.height;
    stage_ = std::min(h_, w_ * 0.75), top_ = (h_ - stage_) / 2;
    s_ = std::max(0.5, std::min(std::round(stage_ / 120 + 0.02) / 2, w_ / 184));
    const double pixels = std::max(14. / 11, std::min(w_ / 400, h_ / 300) * 0.6);
    hint_ = 11 * (pixels < 1.75 ? pixels : std::round(pixels));
    if (state.panel.open()) panel(state);
    else if (state.over) ink.hint(Key::kUse, "Continue", w_ / 2, h_ * 0.88, hint_, smooth(0, 0.6, state.over_t));
    else if (state.cut.kind == Cut::kFade) {
        const auto& cut = state.cut;
        const double dark = clamp(std::min(cut.t, cut.hold + 1.2 - cut.t) / 0.6, 0, 1);
        ink.block(0, 0, w_, h_, 0x100e13, dark);
        passage(cut.text, h_ / 2, 10 * s_, smooth(0.7, 1, dark), Face::kHead);
    } else {
        if (!state.cut.on()) {
            hearts(state, view);
            prompt(state, view);
        }
        words(state, view);
    }
    g_.set_settings(before);
}

}  // namespace reclaim
