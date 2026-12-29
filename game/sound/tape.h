// What the mixer gives, as a file and not in the air. Every run that nobody plays uses this one: no such run opens the sound device (speaker.h).
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "sound/mixer.h"

namespace reclaim {

class Tape {
public:
    static constexpr int kSpeed = 48000, kFrames = kSpeed / 60;  // of one step of the rules
    void step(beyond::Mixer& mixer) {
        const size_t at = samples_.size();
        samples_.resize(at + 2 * kFrames);
        mixer.mix(samples_.data() + at, kFrames);
    }
    size_t steps() const { return samples_.size() / (2 * kFrames); }
    const std::vector<int16_t>& samples() const { return samples_; }
    bool save(const std::string& path) const;  // a WAV file, left and right

private:
    std::vector<int16_t> samples_;
};

}  // namespace reclaim
