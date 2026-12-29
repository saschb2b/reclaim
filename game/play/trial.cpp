#include "game/play/trial.h"

#include <cstdio>

#include "core/png.h"
#include "game/look/land_view.h"

namespace reclaim {

void Trial::start(beyond::Input& devices, bool keys, bool wait) {
    // Choose Play at 12. The second hand first walks out of reach, listens and comes back.
    first_ = wait ? 545 : 13;
    const int t = first_;
    if (keys) {
        std::vector<beyond::ScriptedPress> taps{{12, 'E', 14}};
        if (wait) {
            taps.push_back({195, 'D', 255});
            taps.push_back({640, 'A', 700});
        }
        taps.insert(taps.end(), {{t + 178, 'A', t + 188}, {t + 191, 'J', t + 194}, {t + 213, 'J', t + 214}, {t + 234, 'K', t + 238},
                                 {t + 300, 'A', t + 328}});
        devices.add_keys(taps);
    } else {
        devices.controllers.add_script({{12, 0, 14}, {t + 191, beyond::kRightButton, t + 194},
            {t + 213, beyond::kRightButton, t + 214}, {t + 234, beyond::kLeftButton, t + 238}}, beyond::ControllerKind::kXbox);
        std::vector<beyond::ScriptedPush> walk;
        if (wait) walk = {{195, 0, 1, 255}, {640, 0, -1, 700}};
        walk.insert(walk.end(), {{t + 178, 0, -1, t + 188}, {t + 300, 0, -1, t + 328}});
        devices.controllers.push_sticks(walk);
    }
}

bool Trial::picture(int step, const State& state, const LandView& view, bool sweep_sign, beyond::Graphics& graphics, int canvas, int width, int height) {
    if (step == 9) return state.time == 0 && save("title", graphics, canvas, width, height);
    if (sweep_sign && (first_ == 13 || step <= 630 || step > first_ + 207)) return false;
    if (step == last()) {
        for (const Swept& leaf : state.swept) {
            if (!leaf.gone && length(leaf.x - state.hero.x, leaf.y - state.hero.y) < 40)
                return save("quiet", graphics, canvas, width, height);
        }
        return false;
    }
    if (step == 630 && first_ > 13) return save("away", graphics, canvas, width, height);
    if (step == 718) return sweep_sign && save("near", graphics, canvas, width, height);
    if (step < first_) return true;
    step -= first_;
    if (step == 184) walked_ = state.hero.moves && state.hero.x < 365;
    for (const Event& event : state.events) {
        if (event.kind == Event::kLeaves && !swept_) {
            // The path goes west. A second pile must still be in sight ahead.
            for (const Swept& leaf : state.swept) {
                if (leaf.gone || leaf.x >= event.x) continue;
                const auto at = view.seen(leaf.x, leaf.y);
                if (at.x > 0 && at.x < 1 && at.y > 0 && at.y < 1) swept_ = true;
            }
            if (!swept_) return false;
        }
        if (event.kind == Event::kSweeps) {
            printf("step %d sweep\n", step);
            strokes_++;
        }
        if (event.kind == Event::kThrows) {
            printf("step %d throw\n", step);
            thrown_ = !state.shots.empty() && state.shots.back().kind == kThrow;
        }
    }
    const char* name = step == 184 ? "walk" : step == 201 ? "sweep" : step == 243 ? "stone" : nullptr;
    return !name || save(name, graphics, canvas, width, height);
}

bool Trial::save(const std::string& name, beyond::Graphics& graphics, int canvas, int width, int height) {
    beyond::Pixels picture{width, height, std::vector<uint8_t>(static_cast<size_t>(width * height * 4))};
    graphics.read(canvas, {0, 0, width, height}, picture.rgba.data());
    for (size_t i = 3; i < picture.rgba.size(); i += 4) picture.rgba[i] = 255;
    const auto png = beyond::write_png(picture);
    const std::string path = folder_ + "/" + name + ".png";
    FILE* const file = std::fopen(path.c_str(), "wb");
    if (!file) return false;
    const size_t written = std::fwrite(png.data(), 1, png.size(), file);
    return std::fclose(file) == 0 && written == png.size();
}

void Trial::pages(beyond::Input& devices, bool keys) {
    std::vector<beyond::ScriptedPress> presses;
    const auto tap = [&](int step, int button, int key) { presses.push_back({step, keys ? key : button, step + 2}); };
    tap(12, 13, 'S');
    tap(17, 0, 'E');
    tap(30, 5, 'R');
    tap(42, 15, 'D');
    tap(51, 14, 'A');
    tap(62, 13, 'S');
    tap(68, 0, 'E');
    tap(77, 0, 'E');
    tap(90, 1, 27);
    tap(100, 12, 'W');
    tap(110, 0, 'E');
    tap(314, 9, 'P');
    tap(335, 13, 'S');
    tap(341, 0, 'E');
    tap(352, 1, 27);
    tap(360, 13, 'S');
    tap(365, 13, 'S');
    tap(370, 0, 'E');
    tap(382, 1, 27);
    tap(390, 9, 'P');
    if (keys) devices.add_keys(presses);
    else devices.controllers.add_script(presses, beyond::ControllerKind::kXbox);
}

bool Trial::page(int step, const Pages& menu, const State& state, beyond::Graphics& graphics, int canvas, int width, int height) {
    const auto shown = menu.page();
    if (step == 49 && menu.signs() != beyond::ControllerFamily::kNintendo) return false;
    if (step == 60 && menu.signs() != beyond::ControllerFamily::kAutomatic) return false;
    if (step == 73 && menu.vibrates()) return false;
    if (step == 85 && !menu.vibrates()) return false;
    if (step < 110 && state.time != 0) return false;
    if (step == 314) paused_ = state.time;
    if (step >= 314 && step < 390 && (paused_ <= 0 || state.time != paused_)) return false;
    if (step == kPages && state.time <= paused_) return false;
    const auto take = [&](Pages::Page expected, const char* name) {
        return shown == expected && save(name, graphics, canvas, width, height);
    };
    switch (step) {
    case 9: return take(Pages::kHome, "start");
    case 26: return take(Pages::kPicture, "picture");
    case 40: return take(Pages::kControls, "controls");
    case 330: return take(Pages::kPause, "pause");
    case 350: return shown == Pages::kPicture;
    case 379: return take(Pages::kLeave, "leave");
    default: return true;
    }
}

void Trial::maps(beyond::Input& devices, bool keys) {
    std::vector<beyond::ScriptedPress> presses;
    const auto hold = [&](int step, int button, int key, int end) { presses.push_back({step, keys ? key : button, end}); };
    const auto tap = [&](int step, int button, int key) { hold(step, button, key, step + 2); };
    constexpr int kMap = beyond::Controllers::kSelect - beyond::Controllers::kFirstButton;
    tap(12, 0, 'E');
    tap(40, kMap, 'M');
    hold(130, 5, 'R', 165);
    hold(175, 4, 'Q', 255);
    tap(262, kMap, 'M');
    tap(276, kMap, 'M');
    tap(288, 1, 27);
    for (const int land : {kHomeMap, kWaterMap}) {
        tap(land + 10, kMap, 'M');
        tap(land + 40, kMap, 'M');
    }
    if (keys) {
        hold(70, 0, 'A', 115);
        hold(70, 0, 'S', 94);
        devices.add_keys(presses);
    } else {
        devices.controllers.add_script(presses, beyond::ControllerKind::kXbox);
        devices.controllers.push_sticks({{70, 0, -1, 114}, {92, 1, 1, 113}});
    }
}

bool Trial::map(int step, const Pages& menu, const MapPage& map, const State& state, beyond::Graphics& graphics, int canvas, int width, int height) {
    const bool shown = menu.page() == Pages::kMap;
    if (step == 40) paused_ = state.time, stood_ = {state.hero.x, state.hero.y};
    // The game stands still behind it, and her feet feel nothing of what moves the map.
    if (step >= 40 && step < 262 && (!shown || state.time != paused_ || state.hero.x != stood_.x || state.hero.y != stood_.y)) return false;
    if (step == 262 || step == 288) return !menu.open();  // in the step of the press
    if (step == 276 || step == kHomeMap + 10 || step == kWaterMap + 10) return shown;
    const auto take = [&](bool is_right, const char* name) {
        if (!is_right) printf("step %d: the map is not as it has to be for %s: at %.0f, %.0f, %.2f near, \"%s\"\n", step, name, map.middle().x, map.middle().y, map.near(), map.named());
        return is_right && save(name, graphics, canvas, width, height);
    };
    switch (step) {
    case 43: return take(true, "fades");
    case 60: return take(length(map.middle().x - stood_.x, map.middle().y - stood_.y) < 1, "opens");
    case 128: return take(std::string(map.named()) == "The village", "village");
    case 170: return take(map.near() > 0.5, "near");
    case 258: return take(map.near() < 0.3, "far");
    case 272: return take(!shown && state.time > paused_, "back");
    case kHomeMap + 30: return take(shown, "home");
    case kWaterMap + 30: return take(shown, "water");
    default: return true;
    }
}

}  // namespace reclaim
