#include "game/play/hand.h"

namespace reclaim {

Point stick(const beyond::Controllers& pad, int slot) {
    constexpr double middle = 0.18, rim = 0.96;
    const auto [x, y] = pad.left_stick(slot);
    const double far = length(x, y);
    if (far <= middle) return {};
    const double scale = std::min(1.0, (far - middle) / (rim - middle)) / far;
    return {x * scale, y * scale};
}

Piece choosing(const Panel& panel) {
    if (!panel.open() || panel.rows.empty()) return kPieces;
    const auto row = panel.rows[static_cast<size_t>(panel.row)];
    return row == Panel::kWindRow ? kWind : row == Panel::kRootRow ? kRoot : kPieces;
}

Input Hand::read(const beyond::Input& devices, const State& state) {
    const auto& pad = devices.controllers;
    const int slot = devices.shows_controller() ? devices.controller_in_hand() : -1;
    const auto held = [&](Key key) { return binding(key).down(devices, slot); };
    const auto tap = [&](Key key) { return binding(key).pressed(devices, slot); };
    Input input;
    const int x = held(Key::kRight) - held(Key::kLeft);
    const int y = held(Key::kDown) - held(Key::kUp);
    const Point tilt = stick(pad, slot);
    input.x = x || y ? x : tilt.x;
    input.y = x || y ? y : tilt.y;
    const double size = length(input.x, input.y);
    if (size > 1) input.x /= size, input.y /= size;

    input.act = tap(Key::kUse);
    input.skip = (state.at_bench || state.sip.busy()) && held(Key::kRoll);
    input.hold = held(Key::kUse);
    input.back = state.panel.open() && tap(Key::kBack);
    input.run = !state.panel.open() && held(Key::kRun);
    // One move for each tilt. Let the stick come back near the middle before counting the same way again.
    int way = direction_;
    if (size < 0.3) way = 0;
    else if (size > 0.6) way = std::abs(input.x) > std::abs(input.y) ? (input.x > 0 ? 1 : -1) : (input.y > 0 ? 2 : -2);
    if (way != direction_) {
        input.left = way == -1, input.right = way == 1;
        input.up = way == -2, input.down = way == 2;
        direction_ = way;
    }

    bool* const use[] = {&input.sweep, &input.stone, &input.ember, &input.roll};
    if (state.sip.busy()) {
        for (int& left : left_) left = 0;
        return input;
    }
    if (choosing(state.panel) != kPieces) {
        // B tries the dodge here. Escape still closes the choice.
        input.back = devices.keyboard.pressed(binding(Key::kBack).key);
        for (int i = 0; i < kSkills; i++) *use[i] = tap(kSkillKeys[i]), left_[i] = 0;
        return input;
    }
    for (int i = 0; i < kSkills; i++) {
        int& left = left_[i];
        if (tap(kSkillKeys[i])) {
            left = 7;  // this step and the next tenth of a second
            if (i == kRoll) {
                input.tapped_dodge = true;
                dodge_dir_ = size > 0 ? Point{input.x, input.y} : Point{std::cos(state.hero.dir), std::sin(state.hero.dir)};
            }
        }
        if (state.panel.open() || state.dead > 0 || state.hold > 0) left = 0;
        if (!left) continue;
        if (state.hero.hit_stop > 0 && i != kRoll) continue;
        left--;
        if (state.hero.stumble > 1.0 / 60 + 1e-9 || state.cut.on() || (state.hero.sits && !(state.has_stone && i == kThrow)) || state.hero.roll > 0 || state.hero.cool[i] > 1.0 / 60) continue;
        *use[i] = true;
        if (i == kRoll) input.dodge_dir = dodge_dir_;
        left = 0;
    }
    return input;
}

void Hand::feel(beyond::Input& devices, const State& state) const {
    if (!devices.shows_controller()) return;
    const int slot = devices.controller_in_hand();
    for (const Event& event : state.events) {
        if (event.kind == Event::kHurt) return devices.controllers.rumble(slot, 0.55, 0.3, 0.13);
        if (event.kind == Event::kHit) devices.controllers.rumble(slot, 0.17, 0.32, 0.055);
    }
}

}  // namespace reclaim
