// The night on the dry lake, when one sip is left: the hard wind, the hat against it, and the small things that one hears behind it. docs/research/sip-sounds.md says why they are like this.
#pragma once

#include "game/sound/noise.h"

namespace reclaim {

Wave lake_wind(Wave to);     // over bare, cracked mud, at an ear that stands in it
Wave behind_hat(Wave to);    // the same wind from the other side of the felt
Wave crumb(int k);           // The wind has pulled it off a dry lump, and it rolls over hard mud.
Wave cork();                 // out of a bottle with hardly anything in it
Wave sip_runs();             // one thin thread into a dry dent
constexpr double kSipRuns = 2.4;
Wave sip_drop(int k);        // the last three. The earth has drunk, so the third one falls on mud and not into water.
Wave first_breath();         // in and out, without a voice

}  // namespace reclaim
