// Old prints in mud that has dried as hard as stone: a boot, and the two halves of a small hoof. Each is a hollow with the edge that the foot has pushed up around it,
// so the light of every hour shows it.
#pragma once

#include <vector>

#include "game/look/things.h"

namespace reclaim {

void add_print(const OldPrint& print, Corners& to);
// Someone who walks from one place to the other with a small goat on a short rope beside them
std::vector<OldPrint> walk_with_goat(Point from, Point to);

}  // namespace reclaim
