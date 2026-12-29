#include "game/play/pages.h"

#include "game/look/sky.h"
#include "game/play/shaders.h"

namespace reclaim {

int Pages::land(int w, int h) {
    auto& g = draw_.graphics;
    if (!land_) land_ = g.add_surface(w, h);
    else if (w != g.width(land_) || h != g.height(land_)) g.resize_surface(land_, w, h);
    return land_;
}

// NovaUI_MakeBackdrop. Make the soft picture just once, from the last view of the land.
void Pages::backdrop(int canvas) {
    auto& g = draw_.graphics;
    if (!half_) {
        half_ = g.add_surface(512, 384);
        soft_ = g.add_surface(160, 120);
        temp_ = g.add_surface(160, 120);
        blur_ = g.add_shader("Soft land", kVertex, kBlur);
    }
    const auto pass = [&](int from, int to, float dx, float dy) {
        g.set_target(to);
        const float delta[] = {dx, dy};
        g.set_uniform(g.find_uniform(blur_, "u_Step"), delta, 2);
        draw_.surface_stretched(from, 0, 0, g.width(to), g.height(to));
        g.reset_target();
    };
    g.set_blending(false);
    g.set_shader(blur_);
    pass(canvas, half_, 1.f / float(g.width(canvas)), 0);
    pass(half_, soft_, 1.f / 512, 1.f / 384);
    for (int i = 0; i < 3; i++) {
        pass(soft_, temp_, 1.f / 160, 0);
        pass(temp_, soft_, 0, 1.f / 120);
    }
    g.set_shader(-1);
    g.set_blending(true);
}

bool Pages::remember(int canvas) {
    auto& g = draw_.graphics;
    const int w = g.width(canvas), h = g.height(canvas);
    const bool fresh = !old_ || w != g.width(old_) || h != g.height(old_);
    if (fresh) {
        if (old_) g.resize_surface(old_, w, h), fade_ = 0;
        else old_ = g.add_surface(w, h);
    }
    if (changed_ && fade_) g.copy(old_, 0, 0, canvas, {0, 0, w, h});
    changed_ = false;
    return fresh;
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

// The first blur can wait on the driver, too. Do it while the grass still moves.
void Pages::prepare_background(int canvas) {
    draw_.graphics.set_filter(true);
    const bool changed = changed_, fades = fade_ != 0, comes = page_ == kPause && from_map_;
    if (remember(canvas) || comes || (changed && !fades)) backdrop(land_), from_map_ = false;
}

// Keep the land below Home sharp. On the other pages only its colours and light come through.
void Pages::draw(int canvas, const Rules& rules) {
    auto& g = draw_.graphics;
    const auto before = g.settings();
    const int w = g.width(canvas), h = g.height(canvas);
    prepare_background(canvas);
    s_ = std::min(w / 400., h / 300.);
    x_ = w / 2. - 200 * s_;
    y_ = h / 2. - 112 * s_;
    g.set_target(canvas);
    g.set_blending(false);
    draw_.surface_stretched(page_ == kHome ? land_ : soft_, 0, 0, w, h);
    g.set_blending(true);
    if (page_ != kHome) ink_.block(0, 0, w, h, 0x141022, 0.53);
    paint(rules);
    g.reset_target();
    g.set_settings(before);
    fade(canvas);
}

void Pages::paint(const Rules& rules) {
    const double s = s_;
    const auto px = [&](double x) { return x_ + x * s; };
    const auto py = [&](double y) { return y_ + y * s; };
    const auto word = [&](std::string_view text, double x, double y, double high, unsigned colour = kCream, double alpha = 1.) {
        ink_.text(text, px(x) + ink_.width(text, high * s) / 2, py(y), high * s, colour, alpha);
    };
    const auto line = [&](double x, double y, double w, double alpha = 0.5) {
        ink_.block(px(x), py(y), w * s, std::max(1., 0.55 * s), kGold, alpha);
    };
    const auto sign = [&](Key key, std::string_view verb, double x, double y) {
        ink_.hint(key, verb, px(x), py(y), 9 * s, 1);
    };
    const auto strip = [&](std::string_view verb, std::string_view back) {
        double right = 375;
        const auto add = [&](Key key, std::string_view label) {
            if (label.empty()) return;
            const double wide = ink_.hint(key, label, 9 * s) / s;
            sign(key, label, right - wide / 2, 241);
            right -= wide + 16;
        };
        add(Key::kBack, back);
        add(Key::kUse, verb);
    };
    const int row = rows_[page_];
    const auto item = [&](int index, std::string_view label, double x, double y, double w) {
        if (row == index) {
            ink_.fade(px(x + 9), py(y + 9), w * s, std::max(1., 0.65 * s), kGold, 1, true);
        }
        word(label, x + 9, y, 10.5, row == index ? kGold : kCream);
    };

    const Point at{rules.hero.x, rules.hero.y};
    const auto near = [&](Point p, double r) { return length(p.x - at.x, p.y - at.y) < r; };
    const char* place = rules.is_home() ? "Her house" : near(kSpring, 138) ? (rules.garden ? "The garden" : "The stone")
                        : kIsle.inside(at.x, at.y) >= 0 ? "The island" : kLake.inside(at.x, at.y) > -60 ? "The lake"
                        : near(kShelter, 80) ? "The shelter" : near(kFire, 180) ? "The village" : "The heath";
    const int minutes = int(std::round(sky_of(rules).hour.clock * 60)) % 1440;
    const std::string hour = std::to_string(minutes / 60) + (minutes % 60 < 10 ? ":0" : ":") + std::to_string(minutes % 60);
    if (page_ == kHome) {
        const double title = 168 / ink_.width("Reclaim", 1);
        word("Reclaim", 34, 6, title);
        line(40, 48, 148, 0.78);
        const char* labels[] = {continuing ? "Continue" : unsaved ? "Play unsaved" : "Play", "Options", "Quit"};
        if (continuing) {
            word(std::string(place) + "   " + hour, 42, 63, 9);
        }
        if (unsaved || settings_failed) {
            word(journey == Read::kUnknown ? "Unknown save version. File kept." :
                 journey == Read::kDamaged ? "Cannot read journey. File kept." :
                 unsaved ? "Journey not saved." : "Settings not saved.", 40, 206, 9, kGold);
        }
        for (int i = 0; i < 3; i++) item(i, labels[i], 40, 93.5 + 26 * i, 148);
        strip("Choose", "");
        return;
    }
    if (page_ == kLeave) {
        ink_.text(desktop_ ? "Quit Reclaim?" : "Return to the title?", px(200), py(65), 17 * s);
        ink_.text(unsaved ? "Could not save. Leave anyway?" : "Continue here next time.", px(200), py(103), 10 * s, kGold);
        item(0, "Stay", 114, 151, 75);
        item(1, desktop_ ? "Quit" : "Leave", 218, 151, 75);
        strip("Choose", "Back");
        return;
    }
    if (page_ == kPause) {
        word("Paused", 30, -12, 18);
        constexpr const char* labels[] = {"Resume", "Options", "Controls", "Back to title", "Quit"};
        constexpr const char* help[] = {"Return to play.", "Picture, sound and controls.", "See the buttons.", "Keep this journey.", "Keep this journey."};
        line(25, 12, 350);
        for (int i = 0; i < 5; i++) item(i, labels[i], 35, 45 + 29 * i + (i >= 3 ? 14 : 0), 155);
        line(41, 124, 140);
        word(place, 220, 45, 13, kGold);
        word(hour, 220, 68, 10);
        for (const Piece p : {kWind, kRoot}) {
            if (!rules.have[p]) continue;
            const double y = 100 + 26 * p;
            word(Rules::name_of(p), 220, y, 9, kGold);
            word(rules.on[p] < 0 ? "Free" : Rules::name_of(static_cast<Skill>(rules.on[p])), 306, y, 9);
        }
        line(220, 162, 146);
        word(unsaved ? "Journey not saved." : settings_failed ? "Settings not saved." : lost_ ? "Controller lost" : help[row], 220, 183, 8.5);
        strip("Choose", "Back");
        return;
    }

    const bool picture = page_ == kPicture;
    if (parent_ == kPause) word("Paused  /", 30, -12, 18, kCream, 0.55);
    word("Options", parent_ == kPause ? 152 : 30, -12, 18);
    sign(Key::kFurther, "", 36, 12.5);
    sign(Key::kNearer, "", 364, 12.5);
    ink_.text("Picture, sound", px(152), py(12.5), 10 * s, picture ? kGold : kCream);
    ink_.text("Controls", px(248), py(12.5), 10 * s, picture ? kCream : kGold);
    line(picture ? 106 : 217, 24, picture ? 92 : 62, 1);
    const auto choice = [&](int i, const char* label, const char* value) {
        const double y = 52 + i * 27;
        item(i, label, 33, y, 198);
        const std::string text = std::string("<  ") + value + "  >";
        ink_.text(text, px(188), py(y), 8.5 * s, i == row ? kGold : kCream);
    };
    const auto on = [](bool yes) { return yes ? "On" : "Off"; };
    if (picture) {
        choice(0, "Full screen", on(window_.full_screen()));
        choice(1, "Vertical sync", on(sync_));
        choice(2, "Sound", sound_ ? std::to_string(sound_).c_str() : "Off");
        draw_.surface_stretched(land_, px(247), py(37), 128 * s, 128 * s * draw_.graphics.height(land_) / draw_.graphics.width(land_));
    } else {
        constexpr const char* signs[] = {"Auto", "Nintendo", "Xbox", "PlayStation", "Steam"};
        choice(0, "Button signs", signs[family_]);
        choice(1, "Vibration", on(rumble_));
        double y = 44;
        for (Key key : {Key::kUse, Key::kSweep, Key::kRoll, Key::kRun, Key::kStone, Key::kEmber}) {
            sign(key, binding(key).verb, 307, y);
            y += 20;
        }
    }
    line(25, 170, 350);
    const char* tip = picture ? (row == 2 ? "How loud everything is." : row ? "Wait for the display before each picture." : "Fill the screen or play in a window.")
                              : (row ? "Feel hits through the controller." : "Match the signs to your controller.");
    word(tip, 33, 192, 9);
    strip("Change", "Back");
}

}  // namespace reclaim
