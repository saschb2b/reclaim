#include "game/look/sky.h"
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
    darken_aside(ink_, page);
    if (page_ != kHome) draw_foot(ink_, page, {{Key::kBack}, "Back"}, {{{Key::kUse}, "Choose"}});
    else draw_foot(ink_, page, {{}, ""}, {{{Key::kUse}, "Choose"}});
    std::vector<std::string_view> names;
    for (const Word word : words()) names.push_back(name(word));
    const double first = draw_words(ink_, page, names, rows_[page_]);
    std::string small(trouble());
    if (page_ == kHome) {
        if (small.empty() && continuing) small = place_and_hour(rules);
        ink_.write(Face::kHead, "Reclaim", left, first - (small.empty() ? 38 : 53) * s, 27 * s);
    } else if (page_ == kLeave) {
        ink_.write(Face::kHead, asks_ == Asks::kNew ? "Begin a new journey?" : asks_ == Asks::kDesktop ? "Quit Reclaim?" : "Back to the title?", left, first - 45 * s, 13 * s);
        small = asks_ == Asks::kNew ? "It takes the place of the old one." : unsaved ? "Could not save. Leave anyway?" : "Your journey is kept.";
    }
    ink_.write(Face::kText, small, left, first - 23 * s, kSmall * s);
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

// What the thumbs and the fingers lie on. The picture of the controller is from tools/pages/pad.py, and so are the places on it.
void Pages::draw_controls(const PageSize& page) {
    const double s = page.s, high = kSmall * s;
    const auto wide_of = [&](std::string_view word) { return ink_.wide(Face::kText, word, high); };
    if (devices_.shows_controller()) {
        struct Spot { Key key; double x, y, says_at; };
        constexpr double kEnd = 494, kAbove = -9;
        constexpr Spot kSpots[] = {{Key::kRun, 364, 23, 23}, {Key::kStone, 364, 57, 57}, {Key::kEmber, 364, 97, 97},
                                   {Key::kRoll, 395, 128, 128}, {Key::kUse, 364, 159, 159}, {Key::kSweep, 333, 128, 190}};
        const double wide = std::min(0.64 * page.w, 300 * s), one = wide / Ink::kPadWide, left = (page.w - wide) / 2, top = 65 * s, gap = 5 * s;
        const double thick = std::max(1.0, std::round(0.3 * s));
        const bool stick_above = family_of(devices_.controllers.kind(devices_.controller_in_hand())) != beyond::ControllerFamily::kPlayStation;
        const auto across = [&](double from, double to, double y) { ink_.block(left + from * one, std::round(top + y * one), (to - from) * one, thick, kWhite, 0.45); };
        const auto along = [&](double x, double from, double to) { ink_.block(std::round(left + x * one), top + from * one, thick, (to - from) * one, kWhite, 0.45); };
        ink_.pad(left, top, wide, stick_above);
        for (const Spot& at : kSpots) {
            if (at.says_at > at.y) along(at.x, at.y, at.says_at);
            across(at.x, kEnd, at.says_at);
        }
        for (const Spot& at : kSpots) {
            const double big = (binding(at.key).pad < 4 ? 27 : 22) * one, size = ink_.button(at.key, 0, 0, big, 0);
            ink_.button(at.key, left + at.x * one - size / 2, top + at.y * one, big);
            ink_.write(Face::kText, binding(at.key).verb, left + kEnd * one + gap, top + at.says_at * one, high);
        }
        // The left stick, and the two small buttons in the middle, whose words stand above the controller.
        const double stick_x = stick_above ? 148 : 212, stick_y = stick_above ? 128 : 184;
        const double begin = Ink::kPadWide - kEnd;
        across(begin, stick_x - 27, stick_y);
        ink_.write(Face::kText, "Walk", left + begin * one - gap - wide_of("Walk"), top + stick_y * one, high);
        for (const double x : {232., 280.}) along(x, kAbove + 14, 112);
        const std::string_view map = binding(Key::kMap).verb;
        ink_.write(Face::kText, map, left + 241 * one - wide_of(map), top + kAbove * one, high);
        ink_.write(Face::kText, binding(Key::kPause).verb, left + 271 * one, top + kAbove * one, high);
    } else {
        constexpr Key kKeys[] = {Key::kUse, Key::kSweep, Key::kStone, Key::kEmber, Key::kRoll, Key::kRun, Key::kMove, Key::kMap, Key::kPause};
        const double big = 25 * s, words = 35 * s, apart = 118 * s, left = (page.w - 2 * apart - words - wide_of("Pause")) / 2;
        int i = 0;
        for (const Key key : kKeys) {
            const double x = left + (i / 3) * apart + words, y = (105 + 40 * (i % 3)) * s;
            ink_.button(key, x - 9 * s - ink_.button(key, 0, 0, big, 0), y, big);
            ink_.write(Face::kText, key == Key::kMove ? "Walk" : binding(key).verb, x, y, high);
            i++;
        }
    }
    draw_foot(ink_, page, {{Key::kBack}, "Back"}, {});
}

}  // namespace reclaim
