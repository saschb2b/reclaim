#include "game/play/meadow.h"

#include "game/play/hand.h"

namespace reclaim {

void Meadow::step(const Rules& state, const Input& input) {
    const Piece piece = choosing(state.panel);
    if (piece == kPieces) {
        trial_.reset();
        age_ = 0;
        return;
    }
    const auto skill = static_cast<Skill>(state.on[piece]);
    Input move;
    if (!trial_ || piece != piece_ || skill != skill_ || age_ >= 165 || input.sweep || input.stone || input.ember || input.roll) {
        if (!trial_ || piece != piece_ || skill != skill_) reading_ = 0;
        piece_ = piece;
        skill_ = skill;
        age_ = 0;
        trial_ = state;
        trial_->panel = {};
        trial_->hold = 0;
        Hero& hero = trial_->hero;
        hero.sits = hero.flies = false;
        hero.roll = hero.laid = hero.throwing = hero.sweep = 0;
        hero.cool[skill] = 0;
        hero.dir = state.wind.a;
        move.sweep = skill == kSweep;
        move.stone = skill == kThrow;
        move.ember = skill == kEmber;
        move.roll = skill == kRoll;
    }
    // Let the wind already here blow at full strength, even in a lull.
    if (piece == kWind) {
        trial_->wind.phase = Wind::kBlows;
        trial_->wind.t = 0;
        trial_->wind.strong = 1;
    }
    trial_->events.clear();
    trial_->step(1. / 60, move);
    age_++;
    if (reading_ < 116) reading_++;
}

}  // namespace reclaim
