// What one sees when Taper is hurt: she never goes away, she is driven back within a few pictures, she looks at what has done it, and her head stays down as long as nothing can hurt her.
#include <algorithm>
#include <cmath>
#include <string>

#include "game/look/taper.h"
#include "system_checks.h"

using namespace reclaim;
using beyond::check;

namespace {

constexpr double kStep = 1.0 / 60;

void bitten(double from_x, double from_y, bool walks) {
    Rules rules;
    rules.start_heath();
    rules.wolves.clear();
    rules.cut = {};
    rules.hero.x = 880, rules.hero.y = 650, rules.hero.dir = 0;
    Taper taper;
    taper.begin();
    const auto step = [&] {
        Input pressed;
        if (walks) pressed.x = -1;
        rules.events.clear();
        rules.step(kStep, pressed);
        taper.step(rules, kStep);
    };
    step();
    double x = taper.stand(rules).x, y = taper.stand(rules).y;
    const std::string how = walks ? " while she walks" : " while she stands";
    rules.events.clear();
    check(rules.hurt_hero(1, rules.hero.x + from_x, rules.hero.y + from_y), "it hurts her");
    taper.step(rules, kStep);
    const double looks = taper.moment(rules).turned * kPi / 180;
    check(std::sin(looks) * from_x + std::cos(looks) * from_y > 0.9 * length(from_x, from_y), "she looks at what has done it" + how);
    double most = 0;
    bool is_there = true, is_down = true;
    int steps = 0;
    for (; rules.hero.immune > 0 && steps < 200; steps++) {
        const beyond::Stand stand = taper.stand(rules);
        most = std::max(most, length(stand.x - x, stand.y - y)), x = stand.x, y = stand.y;
        is_there = is_there && !stand.blinks;
        if (rules.hero.immune > 0.25) is_down = is_down && taper.moment(rules).ducks > 0.99;
        if (steps == 18) check(length(stand.x - rules.hero.x, stand.y - rules.hero.y) < 1, "soon she is seen where she is" + how);
        step();
    }
    check(steps > 50 && steps < 70, "she is safe for a second");
    check(is_there, "she never goes away" + how);
    check(is_down, "and her head stays down" + how);
    check(most < 17, "she does not jump" + how + ", but moved " + std::to_string(most) + " pixels in one step");
    check(taper.moment(rules).ducks <= 0, "she stands up when somebody can hurt her again" + how);
}

}  // namespace

int main() {
    for (const bool walks : {false, true}) bitten(12, 0, walks), bitten(-8, 9, walks), bitten(0, -13, walks);
    return beyond::checks_done("What one sees of a hit");
}
