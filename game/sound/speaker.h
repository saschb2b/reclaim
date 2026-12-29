// The only place in the game that opens the sound device. Somebody works at the PC on which the team starts the game dozens of times a day, so a run that nobody
// plays must never be heard. Such a run always has something on its command line. A person who plays has nothing there.
#pragma once

#include "sound/mixer.h"
#include "system/sound_device.h"

namespace reclaim {

class Speaker {
public:
    // `arguments` is argc of main(): one means that somebody has started the game to play it.
    explicit Speaker(int arguments) : may_(arguments == 1) {}
    bool may_open() const { return may_; }

    void open(beyond::Mixer& mixer) {
        if (may_) device_.open(mixer), opened_ = true;
    }
    // In each turn of the loop. Without a device the time of the voices goes on all the same.
    void update(beyond::Mixer& mixer, double seconds) {
        if (!opened_ || !device_.update()) mixer.advance(seconds);
    }
    void close() { device_.close(); }

private:
    const bool may_;
    bool opened_ = false;
    beyond::SoundDevice device_;
};

}  // namespace reclaim
