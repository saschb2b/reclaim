// One hand, whichever device it holds.
#pragma once

#include "game/rules/state.h"
#include "game/play/buttons.h"

namespace reclaim {

Point stick(const beyond::Controllers& pad, int slot);
Piece choosing(const Panel& panel);

class Hand {
public:
    Input read(const beyond::Input& devices, const State& state);
    void feel(beyond::Input& devices, const State& state) const;

private:
    int left_[kSkills]{};
    Point dodge_dir_;
    int direction_ = 0;
};

}  // namespace reclaim
