// The physical places on a controller. The game, pages, signs and hand in the tests share them.
// Run tools/buttons.py to put this table in GAME.md.
#pragma once

#include "system/input.h"

namespace reclaim {

enum class Key { kUse, kSweep, kStone, kEmber, kRoll, kRun, kBack, kPause, kMap, kFurther, kNearer, kUp, kDown, kLeft, kRight, kMove };  // the last one is the stick, or all four

struct Button {
    Key action;
    int pad, key;
    const char* name;
    const char* verb;
    int arrow = 0;

    // The engine reads either Shift under one number. A script has to press a particular one.
    int script_key() const { return key == 16 ? 160 : key; }

    bool pressed(const beyond::Input& devices, int slot) const {
        return devices.controllers.pressed(slot, beyond::Controllers::kFirstButton + pad) ||
               devices.keyboard.pressed(key) || (arrow && devices.keyboard.pressed(arrow));
    }
    bool down(const beyond::Input& devices, int slot) const {
        return devices.controllers.down(slot, beyond::Controllers::kFirstButton + pad) ||
               devices.keyboard.down(key) || (arrow && devices.keyboard.down(arrow));
    }
};

inline constexpr Button kButtons[] = {
    {Key::kUse, 0, 'E', "E", "Use"},
    {Key::kSweep, 2, 'J', "J", "Sweep"},
    {Key::kStone, 5, 'K', "K", "Throw"},
    {Key::kEmber, 3, 'I', "I", "Light"},
    {Key::kRoll, 1, 32, "Space", "Dodge"},
    {Key::kRun, 7, 16, "Shift", "Run"},
    {Key::kBack, 1, 27, "Esc", "Back"},
    {Key::kPause, 9, 'P', "P", "Pause"},
    {Key::kMap, 8, 'M', "M", "Map"},
    {Key::kFurther, 4, 'Q', "Q", "Further"},
    {Key::kNearer, 5, 'R', "R", "Nearer"},
    {Key::kUp, 12, 'W', "W", "Up", 38},
    {Key::kDown, 13, 'S', "S", "Down", 40},
    {Key::kLeft, 14, 'A', "A", "Left", 37},
    {Key::kRight, 15, 'D', "D", "Right", 39},
};

constexpr const Button& binding(Key key) {
    return kButtons[static_cast<int>(key)];
}

inline constexpr Key kSkillKeys[] = {Key::kSweep, Key::kStone, Key::kEmber, Key::kRoll};

static_assert([] {
    for (const Button& button : kButtons) if (&binding(button.action) != &button) return false;
    return true;
}(), "keep the rows in Key order");

}  // namespace reclaim
