// Old prints in mud that has dried as hard as stone: a boot, a boot that has slid, and a hand. Each is a hollow with the edge that was pushed up around it, so the light
// of every hour shows it.
#pragma once

#include <vector>

#include "game/look/things.h"

namespace reclaim {

void add_print(const OldPrint& print, Corners& to);
// Somebody runs along that line. In the step `slips` they slip, and one hand comes down.
std::vector<OldPrint> prints_of_a_run(const std::vector<Point>& line, int slips);
// Two walk along the first line side by side, slowly, and one of them is old. Only the other one leaves again, and runs along the second line.
std::vector<OldPrint> prints_of_two(const std::vector<Point>& there, const std::vector<Point>& away);

}  // namespace reclaim
