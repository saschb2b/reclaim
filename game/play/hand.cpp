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

bool hunted_talk(const State& state) {
    return state.near.act == Act::kTalk && std::any_of(state.wolves.begin(), state.wolves.end(), [](const Beast& wolf) {
        return wolf.hp > 0 && !wolf.under && wolf.hunts();
    });
}

Input Hand::read(const beyond::Input& devices, const State& state) {
    using Pad = beyond::Controllers;
    const auto& pad = devices.controllers;
    const auto& keys = devices.keyboard;
    const int slot = devices.shows_controller() ? devices.controller_in_hand() : -1;
    const auto held = [&](int button, int key) { return pad.down(slot, Pad::kFirstButton + button) || keys.down(key); };
    const auto tap = [&](int button, int key) { return pad.pressed(slot, Pad::kFirstButton + button) || keys.pressed(key); };
    Input input;
    const int x = (held(15, 'D') || keys.down(39)) - (held(14, 'A') || keys.down(37));
    const int y = (held(13, 'S') || keys.down(40)) - (held(12, 'W') || keys.down(38));
    const Point tilt = stick(pad, slot);
    input.x = x || y ? x : tilt.x;
    input.y = x || y ? y : tilt.y;
    const double size = length(input.x, input.y);
    if (size > 1) input.x /= size, input.y /= size;

    const bool rolls = !state.panel.open() && !state.over && (state.near.act == Act::kNone || hunted_talk(state));
    const bool lower = pad.pressed(slot, Pad::kFirstButton + beyond::kLowerButton);
    input.act = keys.pressed('E') || (lower && !rolls);
    input.hold = keys.down('E') || (!rolls && pad.down(slot, Pad::kFirstButton + beyond::kLowerButton));
    input.back = tap(beyond::kRightButton, 27);
    // One move for each tilt. Let the stick come back near the middle before counting the same way again.
    int way = direction_;
    if (size < 0.3) way = 0;
    else if (size > 0.6) way = std::abs(input.x) > std::abs(input.y) ? (input.x > 0 ? 1 : -1) : (input.y > 0 ? 2 : -2);
    if (way != direction_) {
        input.left = way == -1, input.right = way == 1;
        input.up = way == -2, input.down = way == 2;
        direction_ = way;
    }

    const bool pressed[] = {tap(beyond::kRightButton, 'J'), tap(beyond::kLeftButton, 'K'), tap(beyond::kUpperButton, 'I'), tap(5, 32) || (lower && rolls)};
    bool* const use[] = {&input.sweep, &input.stone, &input.ember, &input.roll};
    if (choosing(state.panel) != kPieces) {
        // The right button sweeps here too. Keep with the lower button.
        input.back = keys.pressed(27);
        for (int i = 0; i < kSkills; i++) *use[i] = pressed[i], left_[i] = 0;
        return input;
    }
    for (int i = 0; i < kSkills; i++) {
        int& left = left_[i];
        if (pressed[i]) left = 7;  // this step and the next tenth of a second
        if (state.panel.open() || state.over || state.dead > 0 || state.hold > 0) left = 0;
        if (!left) continue;
        left--;
        if (state.cut.on() || state.hero.sits || state.hero.roll > 0 || state.hero.cool[i] > 1.0 / 60) continue;
        *use[i] = true;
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
