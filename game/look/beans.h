// Okka's beans: ridges of bare earth, and rough poles that lean together in pairs. She has put them there when the ditch ran again, and the beans climb up them for three days.
#pragma once

#include "game/look/things.h"

namespace reclaim {

// A ridge, if the thing is `deep`, and otherwise two poles with what grows up them. `grown` goes from 0, where nothing is there yet, to 1.
void add_beans(const Thing& thing, double grown, bool fine, beyond::Modeller& to);

// The few beside her house that she had before the ditch ran: dry on poles of uneven length, and one of them still green at its foot. `wet` is how far the earth is dark from her washing water.
void add_dry_beans(const Thing& thing, double wet, bool fine, beyond::Modeller& to);

}  // namespace reclaim
