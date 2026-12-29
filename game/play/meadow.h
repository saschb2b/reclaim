// Try a skill in the place she found the piece. Only the choice belongs to the journey.
#pragma once

#include <optional>

#include "game/rules/rules.h"

namespace reclaim {

class Meadow {
public:
    void step(const Rules& state, const Input& input);
    const Rules& shown(const Rules& state) const { return trial_ ? *trial_ : state; }
    int age() const { return age_; }
    double sentence() const { return 1 - smooth(95, 116, reading_); }

private:
    std::optional<Rules> trial_;
    Piece piece_ = kPieces;
    Skill skill_ = kSkills;
    int age_ = 0, reading_ = 0;
};

}  // namespace reclaim
