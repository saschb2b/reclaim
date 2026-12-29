// The leaves on the path at home, as one sees them: they lie until the blade has met their heap, they go with the wind, and one can sweep them once more.
#include <algorithm>
#include <string>

#include "game/look/blown.h"
#include "system_checks.h"

using namespace reclaim;
using beyond::check;

namespace {

constexpr double kStep = 1.0 / 60;
double flat(const void*, double, double) { return 0; }

struct Seen {
    int near = 0, count = 0;
    double across = 0;  // where they are in the middle
};
Seen look(const Rules& rules, const Blown& leaves, double x, double y, double r) {
    beyond::LooseBodies bodies;
    leaves.build(rules, bodies, flat, nullptr);
    Seen seen;
    for (const beyond::LooseBodies::Body& body : bodies.moving.bodies) seen.count++, seen.across += body.x, seen.near += length(body.x - x, body.y - y) < r;
    seen.across /= std::max(seen.count, 1);
    return seen;
}

void sweeping() {
    Rules rules;
    rules.start_home();
    rules.cut = {};  // the words before it
    const Point heap = kLeaves[1];
    rules.hero.x = heap.x + 20, rules.hero.y = heap.y, rules.hero.dir = kPi;
    Blown leaves;
    const auto wait = [&](int steps, bool sweeps) {
        for (int i = 0; i < steps; i++) {
            Input pressed;
            pressed.sweep = sweeps && i == 0;
            rules.step(kStep, pressed);
            for (const Event& event : rules.events) if (event.kind == Event::kSweeps) leaves.sweep(event.x, event.y, rules.hero.dir, 38);
            leaves.step(rules, kStep);
            rules.events.clear();
        }
    };
    wait(60, false);
    const Seen before = look(rules, leaves, heap.x, heap.y, 14);
    wait(60, false);
    const Seen still = look(rules, leaves, heap.x, heap.y, 14);
    check(before.count > 30 && before.near > 8, "leaves lie on the path: " + std::to_string(before.count) + ", " + std::to_string(before.near) + " of them in the heap");
    check(still.near == before.near && still.across == before.across, "and nobody has moved them");
    const int others = look(rules, leaves, kLeaves[2].x, kLeaves[2].y, 14).near;
    wait(240, true);
    const Seen swept = look(rules, leaves, heap.x, heap.y, 14);
    check(swept.near == 0, "the blade takes the whole heap: " + std::to_string(swept.near) + " are left");
    check(swept.count > before.count / 2, "and they lie somewhere else");
    check(look(rules, leaves, kLeaves[2].x, kLeaves[2].y, 14).near >= others, "but not those that she has not met");
    check(swept.across < before.across - 5, "where the wind goes to: " + std::to_string(swept.across - before.across));
}

}  // namespace

int main() {
    sweeping();
    return beyond::result();
}
