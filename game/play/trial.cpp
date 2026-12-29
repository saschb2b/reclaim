#include "game/play/trial.h"

#include <cstdio>

#include "core/png.h"
#include "game/look/land_view.h"

namespace reclaim {

void Trial::start(beyond::Input& devices, bool keys, bool wait) {
    // Choose Play at 12. The second hand first walks out of reach, listens and comes back.
    first_ = wait ? 545 : 13;
    const int t = first_;
    std::vector<beyond::ScriptedPress> taps;
    const auto tap = [&](Key action, int start, int end) {
        const auto& b = binding(action);
        taps.push_back({start, keys ? b.script_key() : b.pad, end});
    };
    tap(Key::kUse, 12, 14);
    if (!push) {
        tap(Key::kSweep, t + 191, t + 194);
        tap(Key::kSweep, t + 213, t + 214);
        tap(Key::kStone, t + 234, t + 238);
    }
    if (keys) {
        if (wait) {
            tap(Key::kRight, 195, 255);
            tap(Key::kLeft, 640, 700);
        }
        tap(Key::kLeft, t + 178, t + 188);
        tap(Key::kLeft, t + 300, t + 328);
        devices.add_keys(taps);
    } else {
        devices.controllers.add_script(taps, beyond::ControllerKind::kXbox);
        std::vector<beyond::ScriptedPush> walk;
        if (wait) walk = {{195, 0, 1, 255}, {640, 0, -1, 700}};
        if (push) walk = {{210, 0, push / 100.0, 390}};
        else walk.insert(walk.end(), {{t + 178, 0, -1, t + 188}, {t + 300, 0, -1, t + 328}});
        devices.controllers.push_sticks(walk);
    }
}

bool Trial::picture(int step, const State& state, const LandView& view, bool sweep_sign, beyond::Graphics& graphics, int canvas, int width, int height) {
    if (push) {
        if (step < 210) return true;
        walked_ |= state.hero.moves;
        char name[32];
        std::snprintf(name, sizeof name, "walk-%03d", step - 210);
        return save(name, graphics, canvas, width, height);
    }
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
    const auto tap = [&](int step, Key action) {
        const auto& b = binding(action);
        presses.push_back({step, keys ? b.script_key() : b.pad, step + 2});
    };
    tap(12, Key::kDown);
    tap(17, Key::kUse);
    tap(30, Key::kNext);
    tap(42, Key::kRight);
    tap(51, Key::kLeft);
    tap(62, Key::kDown);
    tap(68, Key::kUse);
    tap(77, Key::kUse);
    tap(90, Key::kBack);
    tap(100, Key::kUp);
    tap(110, Key::kUse);
    tap(314, Key::kPause);
    tap(335, Key::kDown);
    tap(341, Key::kUse);
    tap(344, Key::kUp);
    tap(348, Key::kLeft);
    tap(352, Key::kBack);
    tap(360, Key::kDown);
    tap(365, Key::kDown);
    tap(370, Key::kUse);
    tap(382, Key::kBack);
    tap(390, Key::kPause);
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
    case 351: return menu.options().sound == Options().sound - 1 && take(Pages::kPicture, "sound");
    case 379: return take(Pages::kLeave, "leave");
    default: return true;
    }
}

}  // namespace reclaim
