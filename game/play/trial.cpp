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

}  // namespace reclaim
