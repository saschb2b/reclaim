// Old prints in ground that has got hard: a boot, a heel that has slid, a hand, and the hole of a walking stick. They are pressed into the slopes of the ground (Dent), like the prints that
// Taper leaves herself, so the light of every hour shows them.
#pragma once

#include <vector>

#include "game/rules/land.h"
#include "view/prints.h"

namespace reclaim {

constexpr double kBootSize = 0.95;  // a quarter larger than the prints that Taper leaves herself (Scene), or nobody knows it for a boot at the size of a game
// For every boot in the game: where the middle of it is, and which way its toes point. `stick`: where that of somebody who needs one went into the ground beside it
void leave_print(std::vector<OldPrint>& to, const Point& foot, double way, bool left, const Point* stick = nullptr, double size = kBootSize, double deep = 0.9);
void press(const std::vector<OldPrint>& prints, std::vector<beyond::Dent>& to);
// Somebody runs along that line. In the step `slips` they slip, and one hand comes down.
std::vector<OldPrint> prints_of_a_run(const std::vector<Point>& line, int slips);
// Two walk along the first line side by side, slowly, and one of them is old. Only the other one leaves again, and runs along the second line.
std::vector<OldPrint> prints_of_two(const std::vector<Point>& there, const std::vector<Point>& away);

}  // namespace reclaim
