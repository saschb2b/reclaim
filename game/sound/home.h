// What one hears at home: the gate, the tea and the cups, her stick, and a goat that nobody sees. docs/research/home-sounds.md says why it is like this.
#pragma once

#include "game/sound/noise.h"

namespace reclaim {

Wave gate(int k, bool shuts);
Wave pour(int k);            // tea into a small cup, from the bottom to the brim
Wave sugar(int k);           // A large piece cracks in the hot tea.
Wave cup_down(int k);        // onto the table
Wave cup_breaks();
Wave stick(int k);           // the end of a stick on wet earth
Wave goat(int k);

}  // namespace reclaim
