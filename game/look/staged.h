// What Moments has put into the yard for a picture, so that the owner can choose by eye. Nothing of this is in the game, and this file never goes there.
#pragma once

#include <string>

#include "game/look/things.h"

namespace reclaim {

struct Staged {
    static inline bool prints = false;  // Two went to the bench, and one came back
    static inline bool jar = false;     // with what is left of her
    static void choose(const std::string& names);
};

// The jar, on the bench at her end
void add_jar(double x, double y, double z, beyond::Modeller& to);

}  // namespace reclaim
