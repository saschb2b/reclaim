// The leaves on the path at home, as one sees them: they lie until the blade has met their heap, they go with the wind, and one can sweep them once more.
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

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
Seen look(const Blown& leaves, double x, double y, double r) {
    beyond::LooseBodies bodies;
    leaves.build(bodies, flat, nullptr);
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
    const Seen before = look(leaves, heap.x, heap.y, 14);
    wait(60, false);
    const Seen still = look(leaves, heap.x, heap.y, 14);
    check(before.count > 30 && before.near > 8, "leaves lie on the path: " + std::to_string(before.count) + ", " + std::to_string(before.near) + " of them in the heap");
    check(still.near >= before.near, "and the wind leaves those in the heap alone");
    const int others = look(leaves, kLeaves[2].x, kLeaves[2].y, 14).near;
    wait(240, true);
    const Seen swept = look(leaves, heap.x, heap.y, 14);
    check(swept.near == 0, "the blade takes the whole heap: " + std::to_string(swept.near) + " are left");
    check(swept.count > before.count / 2, "and they lie somewhere else");
    // One of the few strays may have lain among them, and those go with the wind.
    const int left = look(leaves, kLeaves[2].x, kLeaves[2].y, 14).near;
    check(left + 1 >= others, "but not those that she has not met: " + std::to_string(left) + " of " + std::to_string(others));
    check(swept.across < before.across - 5, "where the wind goes to: " + std::to_string(swept.across - before.across));
}

// Nobody has swept since she died.
void autumn() {
    Rules rules;
    rules.start_home();
    Blown leaves;
    leaves.step(rules, kStep);
    const Seen summer = look(leaves, kLeaves[1].x, kLeaves[1].y, 60);
    rules.autumn = true;
    leaves.step(rules, kStep);
    const Seen later = look(leaves, kLeaves[1].x, kLeaves[1].y, 60);
    check(later.near > summer.near * 5, "many more lie on the path in the autumn: " + std::to_string(later.near) + " beside " + std::to_string(summer.near));
}

// What the graphics processor has of those that lie, if only the quads that have changed are sent to it
struct Sent {
    std::vector<beyond::Corner> corners;
    uint32_t version = 0;
    size_t quads = 0;   // in the last picture
    bool whole = false;

    void take(const beyond::LooseBodies::Block& from) {
        quads = 0, whole = false;
        if (version == from.version) return;
        whole = version != from.before || from.parts.empty();
        if (whole) corners = from.corners, quads = corners.size() / 4;
        else for (const beyond::LooseBodies::Block::Part& part : from.parts) quads += part.count, std::copy_n(from.corners.begin() + 4 * static_cast<ptrdiff_t>(part.first), 4 * part.count, corners.begin() + 4 * static_cast<ptrdiff_t>(part.first));
        version = from.version;
    }
    bool is_like(const beyond::LooseBodies::Block& from) const {
        return corners.size() == from.corners.size() && std::equal(corners.begin(), corners.end(), from.corners.begin(), [](const beyond::Corner& a, const beyond::Corner& b) { return a.x == b.x && a.y == b.y && a.z == b.z; });
    }
};

// 2700 of them lie in the autumn. Whatever one of them does must not cost as much as all.
void laying() {
    Rules rules;
    rules.start_home();
    rules.autumn = true, rules.cut = {}, rules.people.clear();
    const Point heap = kLeaves[1];
    rules.hero.x = heap.x + 20, rules.hero.y = heap.y, rules.hero.dir = kPi;
    Blown leaves;
    beyond::LooseBodies bodies;
    Sent sent;
    int wholes = 0, changes = 0, wrong = 0, lost = 0;
    size_t most = 0, all = 0, first = 0;
    for (int i = 0; i < 1800; i++) {
        Input pressed;
        pressed.sweep = i % 200 == 100;
        rules.step(kStep, pressed);
        for (const Event& event : rules.events) if (event.kind == Event::kSweeps) leaves.sweep(event.x, event.y, rules.hero.dir, 38);
        leaves.step(rules, kStep);
        rules.events.clear();
        bodies.moving.clear(), bodies.shades.clear();
        leaves.lay(bodies.many, flat, nullptr), leaves.build(bodies, flat, nullptr);
        sent.take(bodies.many);
        if (i == 0) first = bodies.moving.bodies.size(), all = sent.quads;
        else wholes += sent.whole, changes += !sent.whole && sent.quads > 0, most = std::max(most, sent.whole ? 0 : sent.quads);
        wrong += !sent.is_like(bodies.many);
        size_t lie = 0;
        for (const beyond::LooseBodies::Body& body : bodies.many.bodies) {
            bool is_there = false;
            for (size_t corner = 4 * body.first; corner < 4 * static_cast<size_t>(body.first + body.count); corner++) is_there = is_there || bodies.many.corners[corner].x != 0;
            lie += is_there;
        }
        lost += lie == 0;
    }
    check(first <= 1, "all of them lie in the first picture, but for one that the wind brings: " + std::to_string(first) + " do not");
    check(wrong == 0 && lost == 0, "what is sent is what lies there");
    check(changes > 20, "some come and go: in " + std::to_string(changes) + " pictures");
    check(wholes <= 2, "and hardly ever all of them are laid again: " + std::to_string(wholes) + " times");
    check(most * 4 < all, "at most " + std::to_string(most) + " quads at once, of " + std::to_string(all));
    bodies.moving.clear(), bodies.shades.clear();
    printf("%zu leaves, %zu in the air, %d pictures with a change, %d times all, at most %zu of %zu quads\n", leaves.count(), bodies.moving.bodies.size(), changes, wholes, most, all);
}

}  // namespace

int main() {
    sweeping();
    autumn();
    laying();
    return beyond::result();
}
