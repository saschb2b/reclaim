#include "game/play/screen.h"

#include "game/play/hand.h"

namespace reclaim {

void Screen::begin() {
    meadow = {};
    hp_ = health_ = kHearts;
    flash_ = shine_ = visibility_ = 0;
    voices = {};
    now_ = {};
    hops_ = was_hold_ = false, was_home_ = true;
    skip_left_ = place_ = hidden_ = recent_ = step_ = better_ = 0;
    near_ = Act::kNone, side_ = -1;
    for (auto& device : used_) for (int& times : device) times = 0;
}

void Screen::resume(const Rules& state) {
    hp_ = health_ = state.hero.hp;
    voices.resume(state);
    was_home_ = state.is_home();
}

void Screen::step(const Rules& state, const Input& input) {
    meadow.step(state, input);
    step_++;
    if (state.skip > 0) skip_left_ = 60, skip_part_ = state.opening;
    else if (skip_part_ != state.opening) skip_left_ = 0;
    else if (skip_left_ > 0) skip_left_--;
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
    voices.step(state);
    // Whoever comes to another land reads its name once the dark has gone.
    if (state.is_home() != was_home_) was_home_ = state.is_home(), place_ = was_home_ ? 0 : kPlaceLasts;
    if (place_ > 0 && !state.cut.on()) place_--;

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
    if (voices.quiet() && (!state.talk.on() || state.talk.runs()) && !state.panel.open() && !state.cut.on() && state.dead <= 0 && !state.over) {
        const double still = state.hero.still * 60;
        if (state.has_stone) next = {"Throw", Key::kStone, {state.hero.x, state.hero.y}, 0, true};
        else if (near_ != Act::kNone) {
            if (state.at_bench || state.hold > 0 || still >= 90 || used[kSkills + static_cast<int>(near_)] < 2)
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
                if (state.is_home() && !state.at_bench && (cleared || best >= 40)) next = {};
            }
            if (skill == kEmber) for (const Thing& t : state.land.things) if (t.kind == Thing::kFire) nearer(t.x, t.y);
        }
    }
    if (next.key == Key::kRoll && state.has(kWind, kRoll)) next.word = "Glide";
    // NovaThing. A word leaves the first thing before it arrives at the next.
    if (state.over) visibility_ = 0;
    if (now_.below && now_.key != Key::kStone && (now_.key == Key::kRun ? state.signs.run : state.signs.dodge) <= 0) visibility_ = 0;
    if (visibility_ <= 0 && !next.word.empty()) {
        now_ = next;
        side_ = -1;
        above_run_ = 0;
    }
    const bool same = next.word == now_.word && next.key == now_.key &&
                      (next.key == Key::kRun || length(next.at.x - now_.at.x, next.at.y - now_.at.y) < 12);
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
    if (skip_left_ > 0) {
        const PageSize page(static_cast<int>(w_), static_cast<int>(h_));
        draw_sign(ink, page, Key::kRoll, "Skip", w_ / 2, h_ - 22 * page.s, smooth(0, 12, skip_left_), state.skip);
        return;
    }
    if ((state.at_bench || state.opening == State::kRiver) && state.talk.on() && state.saying.there()) {
        const PageSize page(static_cast<int>(w_), static_cast<int>(h_));
        draw_sign(ink, page, Key::kUse, "Next", w_ / 2, h_ - 22 * page.s, smooth(0.3, 0.6, state.talk.t));
        return;
    }
    if (!voices.quiet() || visibility_ <= 0) return;
    const auto& p = now_;
    const PageSize page(static_cast<int>(w_), static_cast<int>(h_));
    const double high = 11 * page.s;
    const auto hero = view.seen(state.hero.x, state.hero.y, state.land.height_at(state.hero.x, state.hero.y) + 13);
    // The jar stands on the table. Leave the knot in its cloth in sight.
    const bool table = state.at_bench && state.jar.is_down && p.at.x == state.jar.at.x && p.at.y == state.jar.at.y;
    const auto place = view.seen(p.at.x, p.at.y, state.land.height_at(p.at.x, p.at.y) + (table ? 25 : 7));
    const double x = place.x * w_, y = place.y * h_, half = draw_sign(ink, page, p.key, p.word, 0, 0) / 2;
    const double gap = p.below ? 2.8 * high : 3.5 * stage_ / 224 + high * 1.15;
    Point choices[] = {{x, y - gap}, {x, y + gap}, {x - half - gap, y}, {x + half + gap, y}};
    const int first = p.below || std::sin(state.hero.dir) > 0.5 ? 1 : 0;
    std::vector<Box> others;
    if (p.key == Key::kRun) {
        // As for a voice, keep the head and feet clear. A hunter can land on either side of her.
        const auto leave_clear = [&](const Body& one, double across, double deep, double tall) {
            const double ground = state.land.height_at(one.x, one.y);
            const auto back = view.seen(one.x, one.y - deep, ground + tall);
            const auto front = view.seen(one.x, one.y + deep, ground);
            const auto side = view.seen(one.x + across, one.y + deep, ground);
            const double by = std::abs(side.x - front.x);
            others.push_back({(std::min(back.x, front.x) - by) * w_, back.y * h_, (std::max(back.x, front.x) + by) * w_, front.y * h_});
        };
        for (const Person& one : state.people) if (!one.inside) leave_clear(one, 6, 0, one.seat || one.small ? 19 : 25);
        for (const Beast& wolf : state.wolves) if (!wolf.under) leave_clear(wolf, 15, 11, wolf.state == Beast::kLeap ? 26 : 19);
        for (const Beast& one : state.sleepers) if (one.state != Beast::kUnder && one.state != Beast::kGone) leave_clear(one, 8, 8, 19 + one.z);
        for (const Beast& one : state.old) if (one.state != Beast::kUnder && one.state != Beast::kRests) leave_clear(one, 30, 30, 26 + one.z);
        // Two can cross at once. Allow room above the second instead of swapping sides in mid-leap.
        double room = std::max(above_run_, gap);
        for (const Box& body : others) {
            const Box above{x - half, y - room - high, x + half, y - room + high};
            if (above.meets(body)) room = y - body.top + high + page.s;
        }
        above_run_ = std::min(room, 3 * gap);  // never follow somebody off into the distance
        choices[0].y = y - above_run_;
    }
    const auto fits = [&](int i) {
        const auto at = choices[i];
        if ((health_ < kHearts || recent_) && at.x + half > w_ - high * 12 && at.y < high * 5) return false;
        if (at.x < half + high || at.x > w_ - half - high || at.y < high || at.y > h_ - 2 * high) return false;
        const Box sign{at.x - half, at.y - high, at.x + half, at.y + high};
        for (const Box& body : others) if (sign.meets(body)) return false;
        return std::abs(at.x - hero.x * w_) > half + high || std::abs(at.y - hero.y * h_) > high * 2.2;
    };
    int best = -1;
    for (int i : {first, 1 - first, 2, 3}) if (fits(i)) { best = i; break; }
    if (best < 0) return;
    // Once Run has moved, let it stay there until somebody gets in its way again.
    if (side_ < 0 || !fits(side_) || (p.key != Key::kRun && (p.below || (step_ % 6 == 0 && step_ >= better_)))) side_ = best;
    if (side_ == best) better_ = step_ + 60;
    const auto at = choices[side_];
    draw_sign(ink, page, p.key, p.word, at.x, at.y, smooth(0, 1, visibility_), p.hold);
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

// Until the hand and bottle are on the body. Project the neck above the one that will drink.
static void bottle(Ink& ink, const Rules& state, const LandView& view, beyond::Size size) {
    const auto& sip = state.sip;
    using S = LastSip;
    if (!sip.busy() || !state.hero.sits || sip.phase == S::kWake) return;
    const int tick = sip.ticks;
    const double alpha = sip.phase == S::kKneel ? smooth(270, 312, tick) : sip.given() ? 1 - smooth(309, 340, tick) : 1;
    if (!alpha) return;
    // The bowl rests between two hands, just in front of the flat one's head.
    const bool bowl = sip.at == 0;
    const double x = sip.hand + (bowl ? 0.2 : sip.at == 1 ? 2.5 : 0);
    const double y = S::middle.y + (bowl ? 1.4 : 0), z = state.land.height_at(x, y);
    const auto there = [&](double high) {
        const auto p = view.seen(x, y, z + high);
        return Point{p.x * size.width, p.y * size.height};
    };
    const PageSize page(size.width, size.height);
    const double s = page.s, tilt = sip.given() ? smooth(0, 14, tick) * (1 - smooth(280, 308, tick)) : 0;
    const Point above = there(14);
    const auto at = [&](double across, double h) {
        const double a = -2.35 * tilt;
        return Point{above.x + s * (across * std::cos(a) - h * std::sin(a) + 3.5 * tilt),
                     above.y + s * (h * std::cos(a) + across * std::sin(a))};
    };
    const Point lip = at(0, -5);
    if (sip.given()) {
        const Point dent = there(bowl ? 1.15 : sip.at == 1 ? 2.5 : 5);
        const auto water = [&](double part) { return Point{lerp(lip.x, dent.x, part), lerp(lip.y, dent.y, part)}; };
        const int stream = tick - S::stream;
        if (stream > 0 && stream < S::runs + 9)
            ink.pen({water(smooth(S::runs, S::runs + 9, stream)), water(smooth(0, 9, stream))}, 0.75 * s, 0x7adaff, 1);
        for (const int drop : S::drops) if (tick >= drop - 11 && tick <= drop) {
            const double a = (tick - drop + 11) / 11.;
            ink.pen({water(a * a), water(a * a + 0.12)}, 1.1 * s, 0x7adaff, 1);
        }
    }
    ink.pen({at(0, -5), at(0, 3)}, 3.2 * s, 0x473326, alpha);
    ink.pen({at(0, -2), at(0, 4)}, 5.6 * s, 0x543b2b, alpha);
    ink.pen({at(0, -4.7), at(0, 3.4)}, 1.8 * s, 0xeecf95, alpha);
    ink.pen({at(0, -1.5), at(0, 3.4)}, 4.4 * s, 0xc98d53, alpha);
    ink.pen({at(0, 1.5), at(0, 3.4)}, 4.1 * s, 0x69d8ff, alpha * (sip.given() ? 1 - smooth(S::stream, S::stream + S::runs, tick) : 1));
    ink.pen({at(2.6, -1), at(2.6, 1.7)}, 2.4 * s, 0xe8c6a3, alpha);
    ink.pen({at(1, -0.5), at(3, -0.5)}, 1.6 * s, 0xffe6c6, alpha);
    if (sip.phase == LastSip::kChoose && sip.at >= 0 && sip.hand == LastSip::place(sip.at))
        draw_sign(ink, page, Key::kUse, "Pour", above.x, above.y - 20 * s, 1);
}

void Screen::draw(const Rules& state, const LandView& view, beyond::Size size) {
    const auto before = g_.settings();
    g_.set_filter(true);
    w_ = size.width, h_ = size.height;
    stage_ = std::min(h_, w_ * 0.75), top_ = (h_ - stage_) / 2;
    s_ = std::max(0.5, std::min(std::round(stage_ / 120 + 0.02) / 2, w_ / 184));
    const double pixels = std::max(14. / 11, std::min(w_ / 400, h_ / 300) * 0.6);
    hint_ = 11 * (pixels < 1.75 ? pixels : std::round(pixels));
    if (state.sip.phase != LastSip::kAway && state.sip.phase != LastSip::kSeen) bottle(ink, state, view, size);
    else if (state.panel.open()) panel(state);
    else if (state.cut.kind == Cut::kFade) {  // Nobody says anything in the dark.
        const auto& cut = state.cut;
        const double dark = clamp(std::min(cut.t, cut.hold + 1.2 - cut.t) / 0.6, 0, 1);
        ink.block(0, 0, w_, h_, 0x100e13, dark);
    } else {
        const bool brim = (state.opening == State::kSwapped || (state.at_bench && state.autumn && state.hero.sits)) && !state.hat.lifted;
        if (brim && state.talk.which != Talk::kMyTurn) {
            // The boots and what lies beside them. Keep words and signs above the brim.
            const double x = w_ / 2, y = h_ / 2, r = w_ / 6;
            constexpr unsigned felt = 0x160f0c;
            ink.block(0, 0, x - r, h_, felt, 1);
            ink.block(x + r, 0, w_ - x - r, h_, felt, 1);
            for (int i = -48; i < 48; i++) {
                const double across = (i + 0.5) / 48.;
                const double side = x + r * i / 48., wide = r / 48.;
                const double d = std::sqrt(1 - across * across) * 0.38 * r;
                ink.block(side, 0, wide, y - d, felt, 1);
                ink.block(side, y + d, wide, h_ - y - d, felt, 1);
                ink.fade(side, y - d, wide, d, felt, 1, false);
                ink.fade(side, y + d, wide, -d, felt, 1, false);
            }
        }
        if (brim && !state.talk.on() && !state.talked[Talk::kTree] && !skip_left_ && state.near.act == Act::kNone)
            draw_sign(ink, PageSize(size.width, size.height), Key::kMove, "Look", w_ / 2, h_ - 22 * s_, 1);
        if (!state.cut.on()) {
            hearts(state, view);
            prompt(state, view);
        }
        const PageSize page(size.width, size.height);
        if (place_ > 0) draw_place(ink, page, "The heath", smooth(0, 30, kPlaceLasts - place_) * smooth(0, 40, place_));
        voices.draw(ink, state, view, page);
    }
    g_.set_settings(before);
}

}  // namespace reclaim
