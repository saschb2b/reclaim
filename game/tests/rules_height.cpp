// How high the ground of a land is.
#include "play.h"

using namespace reclaim;
using beyond::check;

int main() {
    Play g(1);
    g.start_heath();
    Land& land = g.land;
    land.high.clear();
    check(land.height_at(300, 300) == 0, "without heights all of it is level");

    // A slope that rises by a quarter to the east and by an eighth to the south, so every answer is known.
    for (int row = 0; row <= land.rows; row++) for (int column = 0; column <= land.columns; column++) land.high.push_back(static_cast<float>(column * kCell / 4.0 + row * kCell / 8.0));
    const auto is_about = [](double a, double b) { return std::fabs(a - b) < 0.01; };
    check(is_about(land.height_at(80, 160), 40), "at a corner it is what that says");
    check(is_about(land.height_at(83, 165), 83 / 4.0 + 165 / 8.0), "between them it goes on evenly");
    check(is_about(land.height_at(-50, 0), 0), "beyond the edge it stays as high as there");
    check(is_about(land.height_at(land.width + 90, land.height + 90), land.width / 4.0 + land.height / 8.0), "and at the last one, too");
    return beyond::result();
}
