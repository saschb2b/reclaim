#include <cmath>

#include "game/look/sky.h"
#include "game/play/controllers_drawn.h"
#include "game/play/page_parts.h"
#include "game/play/pages.h"

namespace reclaim {

namespace {

constexpr double kHeading = 29;  // from the upper edge to the middle of the word that says which page it is

std::string place_and_hour(const Rules& rules) {
    const Point at{rules.hero.x, rules.hero.y};
    const auto near = [&](Point p, double r) { return length(p.x - at.x, p.y - at.y) < r; };
    const char* place = rules.is_home() ? "Her house" : near(kSpring, 138) ? (rules.garden ? "The garden" : "The stone")
                        : kIsle.inside(at.x, at.y) >= 0 ? "The island" : kLake.inside(at.x, at.y) > -60 ? "The lake"
                        : near(kShelter, 80) ? "The shelter" : near(kFire, 180) ? "The village" : "The heath";
    const int minutes = int(std::round(sky_of(rules).hour.clock * 60)) % 1440;
    return std::string(place) + ", " + std::to_string(minutes / 60) + (minutes % 60 < 10 ? ":0" : ":") + std::to_string(minutes % 60);
}

}  // namespace

int Pages::land(int w, int h) {
    auto& g = draw_.graphics;
    if (!land_) land_ = g.add_surface(w, h);
    else if (w != g.width(land_) || h != g.height(land_)) g.resize_surface(land_, w, h);
    return land_;
}

void Pages::remember(int canvas) {
    auto& g = draw_.graphics;
    const int w = g.width(canvas), h = g.height(canvas);
    if (!old_) old_ = g.add_surface(w, h);
    else if (w != g.width(old_) || h != g.height(old_)) g.resize_surface(old_, w, h), fade_ = 0;
    if (changed_ && fade_) g.copy(old_, 0, 0, canvas, {0, 0, w, h});
    changed_ = false;
}

void Pages::fade(int canvas) {
    if (!fade_) return;
    auto& g = draw_.graphics;
    const auto before = g.settings();
    g.set_target(canvas);
    draw_.surface_ext(old_, 0, 0, 1, 1, 0, 0xffffff, smooth(0, 7, fade_));
    g.reset_target();
    g.set_settings(before);
}

void Pages::draw(int canvas, const Rules& rules) {
    auto& g = draw_.graphics;
    const auto before = g.settings();
    const int w = g.width(canvas), h = g.height(canvas);
    remember(canvas);
    g.set_filter(true);
    g.set_target(canvas);
    const PageSize page(w, h);
    if (page_ == kOptions || page_ == kControls) {
        g.clear(0xff0a0b0c);
        ink_.on_land = false;
        ink_.write(Face::kHead, page_ == kOptions ? "Options" : "Controls", kEdge * page.s, kHeading * page.s, kWord * page.s, kWhite, 0.6);
        if (page_ == kOptions) draw_options(page);
        else draw_controls(page);
        ink_.on_land = true;
    } else {
        g.set_blending(false);
        draw_.surface_stretched(land_, 0, 0, w, h);
        g.set_blending(true);
        draw_beside(page, rules);
    }
    g.reset_target();
    g.set_settings(before);
    fade(canvas);
}

std::string_view Pages::name(Word word) const {
    switch (word) {
    case Word::kPlay: return page_ == kPause ? "Resume" : continuing ? "Continue" : unsaved ? "Play unsaved" : "Play";
    case Word::kMap: return "Map";
    case Word::kOptions: return "Options";
    case Word::kControls: return "Controls";
    case Word::kTitle: return "Back to title";
    case Word::kQuit: return "Quit";
    case Word::kStay: return asks_ == Asks::kNew ? "Keep the old one" : "Stay";
    case Word::kNew: return "New journey";
    case Word::kBegin: return "Begin";
    default: return "Leave";
    }
}

std::string_view Pages::trouble() const {
    if (page_ == kHome && journey == Read::kUnknown) return "Unknown save version. File kept.";
    if (page_ == kHome && journey == Read::kDamaged) return "Cannot read journey. File kept.";
    if (page_ == kHome && stuck_) return "Could not begin. Your journey is kept.";
    if (page_ == kPause && lost_) return "Controller lost.";
    return unsaved ? "Journey not saved." : settings_failed ? "Settings not saved." : "";
}

// The title, pause and the question before one leaves: the game stays sharp, and the words stand low on the left.
void Pages::draw_beside(const PageSize& page, const Rules& rules) {
    const double s = page.s, left = kEdge * s;
    const bool yard = page_ == kHome && rules.at_bench;
    if (yard) {
        ink_.fade(0, 0, page.w, page.h * 0.41, 0x090808, 0.65, false);
        ink_.fade(0, page.h, page.w, -page.h * 0.48, 0x090808, 0.85, false);
    } else darken_aside(ink_, page);
    if (page_ != kHome) draw_foot(ink_, page, {{Key::kBack}, "Back"}, {{{Key::kUse}, "Choose"}});
    else draw_foot(ink_, page, {{}, ""}, {{{Key::kUse}, "Choose"}});
    std::vector<std::string_view> names;
    for (const Word word : words()) names.push_back(name(word));
    const double first = draw_words(ink_, page, names, rows_[page_]);
    std::string small(trouble());
    if (page_ == kHome) {
        if (small.empty() && continuing) small = place_and_hour(rules);
        ink_.write(Face::kHead, "Reclaim", left, yard ? 42 * s : first - (small.empty() ? 38 : 53) * s, 27 * s);
    } else if (page_ == kLeave) {
        ink_.write(Face::kHead, asks_ == Asks::kNew ? "Begin a new journey?" : asks_ == Asks::kDesktop ? "Quit Reclaim?" : "Back to the title?", left, first - 45 * s, 13 * s);
        small = asks_ == Asks::kNew ? "It takes the place of the old one." : unsaved ? "Could not save. Leave anyway?" : "Your journey is kept.";
    }
    ink_.write(Face::kText, small, left, yard ? 72 * s : first - 23 * s, kSmall * s);
}

void Pages::draw_options(const PageSize& page) {
    constexpr const char* kFamilies[] = {"Automatic", "Nintendo", "Xbox", "PlayStation", "Steam"};
    constexpr double kTop = 60, kHigh = 20, kNext = 22;
    const double s = page.s, left = kEdge * s, wide = 0.47 * page.w - left, inside = 7 * s;
    const auto on = [](bool yes) { return yes ? "On" : "Off"; };
    const double beside = left + wide + 24 * s, room = page.w - kEdge * s - beside;
    double y = kTop * s;
    int at = 0;
    for (const Row row : kRows) {
        const char *name = "", *says = "";
        std::string value;
        switch (row) {
        case Row::kFull: name = "Full screen", value = on(window_.full_screen()), says = "Fill the screen, or play in a window."; break;
        case Row::kSync: name = "Vertical sync", value = on(sync_), says = "Wait for the screen, so that no picture is torn."; break;
        case Row::kSound: name = "Sound", value = sound_ ? std::to_string(sound_) : "Off", says = "How loud everything is."; break;
        case Row::kSigns: name = "Button signs", value = kFamilies[family_], says = "The signs as they are on your controller."; break;
        case Row::kRumble: name = "Vibration", value = on(rumble_), says = "Feel a hit in your hands."; break;
        }
        const bool is_it = at++ == rows_[page_];
        const double middle = y + kHigh * s / 2, end = left + wide - inside;
        ink_.block(left, std::round(y), wide, std::round(kHigh * s), kWhite, is_it ? 0.1 : 0.04);
        if (is_it) draw_line(ink_, page, left, y + kHigh * s, wide);
        ink_.write(Face::kText, name, left + inside, middle, kSmall * s, is_it ? kGold : kWhite);
        ink_.write(Face::kText, value, end - ink_.wide(Face::kText, value, kSmall * s), middle, kSmall * s, is_it ? kGold : kWhite, is_it ? 1 : 0.75);
        if (row == Row::kSound) {
            const double bar = 46 * s, from = end - 20 * s - bar, thick = std::max(2.0, std::round(0.8 * s)), at_y = std::round(middle - thick / 2);
            ink_.block(from, at_y, bar, thick, kWhite, 0.2);
            ink_.block(from, at_y, bar * sound_ / 10, thick, is_it ? kGold : kWhite, is_it ? 1 : 0.75);
        }
        if (is_it) {
            ink_.write(Face::kHead, name, beside, kTop * s + kHigh * s / 2, 1.2 * kWord * s);
            const double under = draw_sentence(ink_, page, says, beside, kTop * s + 33 * s, room);
            double x = beside;
            if (row == Row::kSigns) for (const Key key : {Key::kUse, Key::kRoll, Key::kSweep, Key::kEmber}) x += ink_.button(key, x, under + 12 * s, 19 * s) + 7 * s;
        }
        y += kNext * s;
    }
    draw_foot(ink_, page, {{Key::kBack}, "Back"}, {{{Key::kUse}, "Change"}});
}

// What lies in the player's hands. Whatever they press there turns to gold.
void Pages::draw_controls(const PageSize& page) {
    if (devices_.shows_controller()) draw_controller(page);
    else draw_keyboard(page);
    draw_foot(ink_, page, {{Key::kBack}, "Back"}, {});
}

void Pages::draw_controller(const PageSize& page) {
    using beyond::Controllers;
    const auto& hands = devices_.controllers;
    const int slot = devices_.controller_in_hand();
    const double s = page.s, thick = std::max(1.0, 0.6 * s), thin = std::max(1.0, std::round(0.36 * s)), high = kSmall * s;
    const PadDrawing pad = draw_pad(hands.kind(slot), !hands.has(slot, Controllers::kLeftStick) && !hands.has(slot, Controllers::kFirstAxis), page.w / s);
    const auto at = [&](const Point& one) { return Point{page.w / 2 + one.x * s, page.h / 2 + one.y * s}; };
    const auto line = [&](Path path, double weight, bool lit, double alpha) {
        for (Point& one : path) one = at(one);
        ink_.pen(path, weight, lit ? kGold : kWhite, lit ? 1 : alpha);
    };
    const auto circle = [&](const Point& middle, double radius, double weight, bool lit, double alpha) {
        const int corners = std::max(12, static_cast<int>(2 * radius * s));
        Path path;
        for (int i = 0; i <= corners; i++) path.push_back({middle.x + radius * std::cos(i * kTau / corners), middle.y + radius * std::sin(i * kTau / corners)});
        line(std::move(path), weight, lit, alpha);
    };
    const auto ring = [&](const Point& middle, double radius, bool lit, double alpha) { circle(middle, radius, thick, lit, alpha); };
    const auto dot = [&](const Point& middle, bool lit) { circle(middle, 0.6, 1.2 * s, lit, 0.7); };
    const auto held = [&](int place) { return hands.down(slot, Controllers::kFirstButton + place); };
    const auto pushed = [](const Point& tilt) { return length(tilt.x, tilt.y) > 0.25; };
    const auto left = hands.left_stick(slot);
    const Point tilts[] = {{left.first, left.second}, {hands.axis(slot, Controllers::kFirstAxis + 2), hands.axis(slot, Controllers::kFirstAxis + 3)}};
    const bool crossed = held(kPadUp) || held(kPadDown) || held(kPadWest) || held(kPadEast);
    const auto pressed = [&](Key key) { return key == Key::kMove ? crossed || (pad.has_sticks && pushed(tilts[0])) : held(binding(key).pad); };

    // The lines to the names lie below everything else. Upright and level ones stand on whole pixels.
    const double half = std::fmod(thin, 2) / 2;
    for (const PadName& name : pad.names) {
        Path path, whole = name.path;
        if (!name.has_sign && binding(name.key).pad < 4 && name.key != Key::kMove) {
            // The letter on a button is a hole in it, so the line begins at its edge.
            const Point &from = whole[0], &to = whole[1], own = pad.faces[static_cast<size_t>(binding(name.key).pad)];
            const double far = length(to.x - from.x, to.y - from.y), aside = length(from.x - own.x, from.y - own.y), edge = 0.48 * pad.face;
            const double part = std::sqrt(std::max(0.0, edge * edge - aside * aside)) / far;
            whole[0] = {lerp(from.x, to.x, part), lerp(from.y, to.y, part)};
        }
        for (const Point& one : whole) path.push_back({std::floor(at(one).x) + half, std::floor(at(one).y) + half});
        const bool lit = pressed(name.key);
        ink_.pen(path, thin, lit ? kGold : kWhite, lit ? 1 : 0.42);
        if (name.has_sign) dot(name.path.front(), lit);
    }
    for (const PadLine& one : pad.lines) {
        const bool has_name = one.place != kPadL1 && one.place != kPadL2, lit = one.place == kPadCross ? crossed : one.place != kPadBody && held(one.place);
        line(one.path, thick, lit, one.alpha * (has_name ? 0.85 : 0.4));
    }
    constexpr int kArms[][3] = {{kPadUp, 0, -1}, {kPadDown, 0, 1}, {kPadWest, -1, 0}, {kPadEast, 1, 0}};
    const bool is_cross = std::any_of(pad.lines.begin(), pad.lines.end(), [](const PadLine& one) { return one.place == kPadCross; });  // one piece, whose arms cannot light up alone
    for (const auto& arm : kArms) if (is_cross && held(arm[0])) dot({pad.cross.x + 0.68 * pad.arm * arm[1], pad.cross.y + 0.68 * pad.arm * arm[2]}, true);
    for (int i = 0; pad.has_sticks && i < 2; i++) {
        const auto& stick = pad.sticks[i];
        const Point tilt = tilts[i];
        const bool down = held(i ? kPadR3 : kPadL3), lit = down || pushed(tilt);
        const double alpha = i ? 0.3 : 0.75, way = stick.ring - stick.cap;
        ring(stick.at, stick.ring, lit, alpha);
        if (stick.cap > 0) ring({stick.at.x + tilt.x * way, stick.at.y + tilt.y * way}, stick.cap * (down ? 0.85 : 1), lit, alpha);
    }
    for (const PadName& name : pad.names) {
        const bool lit = pressed(name.key);
        const unsigned colour = lit ? kGold : kWhite;
        const Point says = at(name.at);
        ink_.write(Face::kText, name.word, says.x - (name.to_left ? ink_.wide(Face::kText, name.word, high) : 0), says.y, high, colour);
        if (name.key == Key::kMove || name.key == Key::kMap || name.key == Key::kPause) continue;
        const double big = (name.has_sign ? 9.2 : pad.face) * s, wide = ink_.button(name.key, 0, 0, big, 0);
        const Point middle = name.has_sign ? Point{says.x - 4 * s - wide / 2, says.y} : at(pad.faces[static_cast<size_t>(binding(name.key).pad)]);
        ink_.button(name.key, middle.x - wide / 2, middle.y, big, 1, colour);
    }
}

// Where the keys lie, and below it what each of them does
void Pages::draw_keyboard(const PageSize& page) {
    constexpr Key kKeys[] = {Key::kUse, Key::kSweep, Key::kStone, Key::kEmber, Key::kRoll, Key::kRun, Key::kMove, Key::kMap, Key::kPause};
    constexpr Key kWays[] = {Key::kUp, Key::kLeft, Key::kDown, Key::kRight};
    constexpr Key kShown[] = {Key::kUse, Key::kSweep, Key::kStone, Key::kEmber, Key::kRoll, Key::kRun, Key::kMap, Key::kPause, Key::kUp, Key::kLeft, Key::kDown, Key::kRight};
    constexpr double kUnit = 18, kCap = 15.6, kTop = 66;
    const double s = page.s, high = kSmall * s, thick = std::max(1.0, 0.5 * s), side = (page.w - kKeysWide * kUnit * s) / 2;
    const auto down = [&](Key key) { return devices_.keyboard.down(binding(key).key) || (binding(key).arrow && devices_.keyboard.down(binding(key).arrow)); };
    for (const KeyPlace& one : keyboard_places()) {
        const double left = side + (one.left * kUnit + (kUnit - kCap) / 2) * s, y = (kTop + (one.top + 0.5) * kUnit) * s, wide = (one.wide * kUnit - kUnit + kCap) * s;
        const Key* const key = std::find_if(std::begin(kShown), std::end(kShown), [&](Key what) { return binding(what).key == one.code; });
        if (key != std::end(kShown)) {
            ink_.key(binding(*key).name, left, y, wide, kCap * s, 1, down(*key) ? kGold : kWhite);
            continue;
        }
        const bool lit = one.code && devices_.keyboard.down(one.code);
        const double r = 2.6 * s, right = left + wide, top = y - kCap * s / 2, foot = y + kCap * s / 2;
        const Point corners[] = {{right - r, top + r}, {right - r, foot - r}, {left + r, foot - r}, {left + r, top + r}};
        Path path;
        for (int i = 0; i < 4; i++) for (int k = 0; k <= 6; k++) {
            const double turn = (i - 1 + k / 6.0) * kPi / 2;
            path.push_back({corners[i].x + r * std::cos(turn), corners[i].y + r * std::sin(turn)});
        }
        path.push_back(path.front());
        ink_.pen(path, thick, lit ? kGold : kWhite, lit ? 1 : 0.24);
    }
    const double big = 18 * s, words = 30 * s, apart = 104 * s, first = (page.w - 2 * apart - words - ink_.wide(Face::kText, "Pause", high)) / 2;
    int i = 0;
    for (const Key key : kKeys) {
        const bool lit = key == Key::kMove ? std::any_of(std::begin(kWays), std::end(kWays), down) : down(key);
        const double x = first + (i / 3) * apart + words, y = (184 + 25 * (i % 3)) * s;
        ink_.button(key, x - 7 * s - ink_.button(key, 0, 0, big, 0), y, big, 1, lit ? kGold : kWhite);
        ink_.write(Face::kText, key == Key::kMove ? "Walk" : binding(key).verb, x, y, high, lit ? kGold : kWhite);
        i++;
    }
}

}  // namespace reclaim
