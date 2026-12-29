#include "game/play/trial.h"

#include <cstdio>

#include "core/png.h"

namespace reclaim {

void Trial::start(beyond::Input& devices, bool keys) {
    // At 213 the first stroke still has four steps to go. A tap has to survive that.
    if (keys) {
        devices.add_keys({{178, 'A', 188}, {191, 'J', 194}, {213, 'J', 214}, {234, 'K', 238}});
    } else {
        devices.controllers.add_script({{191, beyond::kRightButton, 194}, {213, beyond::kRightButton, 214}, {234, beyond::kLeftButton, 238}}, beyond::ControllerKind::kXbox);
        devices.controllers.push_sticks({{178, 0, -1, 188}});
    }
}

bool Trial::picture(int step, const State& state, beyond::Graphics& graphics, int canvas, int width, int height) {
    if (step == 184) walked_ = state.hero.moves && state.hero.x < 365;
    for (const Event& event : state.events) {
        if (event.kind == Event::kLeaves) swept_ = true;
        if (event.kind == Event::kSweeps) {
            printf("step %d sweep\n", step);
            strokes_++;
        }
        if (event.kind == Event::kThrows) {
            printf("step %d throw\n", step);
            thrown_ = !state.shots.empty() && state.shots.back().kind == kThrow;
        }
    }
    const char* name = step < 0 ? "loading" : step == 184 ? "walk" : step == 197 ? "sweep" : step == 243 ? "stone" : nullptr;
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

}  // namespace reclaim
