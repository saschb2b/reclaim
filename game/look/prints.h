// Old prints in mud that has dried as hard as stone: a boot, a heel that has slid, and a hand. They are pressed into the slopes of the ground (Dent), like the prints that
// Taper leaves herself, so the light of every hour shows them.
#pragma once

#include <vector>

#include "game/rules/land.h"
#include "view/prints.h"

namespace reclaim {

void press(const std::vector<OldPrint>& prints, std::vector<beyond::Dent>& to);
// Somebody runs along that line. In the step `slips` they slip, and one hand comes down.
std::vector<OldPrint> prints_of_a_run(const std::vector<Point>& line, int slips);
// Two walk along the first line side by side, slowly, and one of them is old. Only the other one leaves again, and runs along the second line.
std::vector<OldPrint> prints_of_two(const std::vector<Point>& there, const std::vector<Point>& away);

}  // namespace reclaim
