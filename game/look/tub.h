// The tub in which Okka washes herself and her cloths: low, of wood that has gone grey, and with a little grey water in it.
#pragma once

#include "view/modeller.h"

namespace reclaim {

// `taken` is how much of its water she has carried to her beans, from 0 to 1.
void add_tub(double taken, bool fine, beyond::Modeller& to);

}  // namespace reclaim
