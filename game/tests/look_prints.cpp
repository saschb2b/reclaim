// Old prints in the mud (game/look/prints.h): what somebody reads out of them has to be in their numbers.
#include <algorithm>
#include <cmath>
#include <string>

#include "game/look/prints.h"
#include "system_checks.h"

using namespace reclaim;
using beyond::check;

namespace {

double far_between(const OldPrint& a, const OldPrint& b) { return std::hypot(a.x - b.x, a.y - b.y); }

void running() {
    const std::vector<OldPrint> all = prints_of_a_run({{0, 0}, {300, 0}}, 4);
    const auto count = [&](OldPrint::Kind kind) { return std::count_if(all.begin(), all.end(), [&](const OldPrint& one) { return one.kind == kind; }); };
    check(count(OldPrint::kSlip) == 1 && count(OldPrint::kHand) == 1, "they slip once, and one hand comes down");
    check(far_between(all[0], all[1]) > 25, "a step of a run is long: " + std::to_string(far_between(all[0], all[1])));
    check(std::all_of(all.begin(), all.end(), [](const OldPrint& one) { return std::cos(one.way) > 0.5; }), "all of it points the same way");
}

void walking() {
    const std::vector<OldPrint> all = prints_of_two({{0, 0}, {100, 0}}, {{100, 20}, {0, 20}});
    const auto steps = [&](bool away, bool left_line) {
        return std::count_if(all.begin(), all.end(), [&](const OldPrint& one) { return (std::cos(one.way) < 0) == away && (away || (one.y < 0) == left_line); });
    };
    check(steps(false, true) > steps(false, false) * 4 / 3, "the old one takes more steps for the same way");
    check(steps(true, false) > 0 && steps(true, false) * 2 < steps(false, false), "one leaves again, with long steps");
}

void pressing() {
    OldPrint hand;
    hand.kind = OldPrint::kHand, hand.x = 50, hand.y = 50;
    std::vector<beyond::Dent> dents;
    press({OldPrint{}, hand}, dents);
    check(dents.size() == 7 && dents[0].is_foot && !dents[1].is_foot, "a boot is one dent, and a hand is a palm and five fingers");
    check(std::all_of(dents.begin() + 1, dents.end(), [](const beyond::Dent& one) { return std::hypot(one.x - 50, one.y - 50) < 5; }), "close together");
    std::vector<OldPrint> step;
    const Point stick{20, 14};
    leave_print(step, {20, 20}, 0, true), leave_print(step, {30, 26}, 0, false, &stick);
    press(step, dents);
    check(dents.size() == 3 && dents[1].is_foot && !dents[2].is_foot && dents[2].y == 14, "whoever needs a stick leaves its hole as well");
    press({}, dents);
    check(dents.empty(), "what has been washed away is gone");
}

}  // namespace

int main() {
    running();
    walking();
    pressing();
    return beyond::result();
}
