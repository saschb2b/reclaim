// The game writes only in its own folder. Hidden plays use no files unless given a test folder.
#pragma once

#include <string>
#include <vector>

#include "game/rules/rules.h"

namespace reclaim {

struct Options {
    bool full = false, sync = true, rumble = true;
    int family = 0, sound = 8;  // from 0, silent, to 10
    bool operator==(const Options& other) const {
        return full == other.full && sync == other.sync && rumble == other.rumble && family == other.family && sound == other.sound;
    }
};

enum class Read { kEmpty, kReady, kUnknown, kDamaged };

class Save {
public:
    explicit Save(std::string folder);
    static std::string folder(bool sip = false);
    Read options(Options& into);
    bool write(const Options& options);
    Read load(Rules& into);
    bool write(Rules& state);
    double days_away() const;  // since the journey was written, by the date of its file. 0 if there is none or if the clock was put back
    // For a new journey: the old one is called `journey.old` from now on, and one that lay there goes. A file that nobody could read stays where it is.
    // False if the old one could not be moved. Then it is as it was.
    bool set_aside();
    bool due(const Rules& state);
    bool blocked() const { return locked_; }

private:
    Read read(const char* name, std::vector<uint8_t>& data, uint8_t latest = 1) const;
    bool put(const char* name, std::vector<uint8_t>& data);
    std::string folder_;
    bool locked_ = true, options_locked_ = true;
    State::Part part_ = State::kJourney;
    int steps_ = 0, rests_ = 0;
    double dark_ = 0;
    bool home_ = true, awake_ = false, autumn_ = false, panel_ = false, sitting_ = false;
};

}  // namespace reclaim
