// From her house to the garden. We only read the land and press buttons, even when a try goes wrong.
#include "garden.h"

using namespace reclaim;

namespace {

struct Story : Garden {
    using Garden::Garden;

    bool home() {
        start_home();
        settle();
        for (const Point& leaf : kLeaves) {
            walk(leaf.x + 22, leaf.y);
            aim(leaf, &Input::sweep);
            run(0.5);
        }
        if (story.at < 1 || !wait(20, [&] { return people.at(0).inside; })) return false;
        walk(261, 220);
        act();
        if (story.at != 2 || near.act != Act::kOpen || !saying.there()) return false;
        walk(399, 218);
        act();
        settle();
        if (story.at != 4) return false;
        walk(kHouse.step.x + 6, kHouse.step.y + 14);
        run(1.6, button(&Input::hold));
        if (!wait(6, [&] { return story.at == 6; })) return false;
        walk(kHouse.hearth.x - 82, kHouse.hearth.y + 24);
        aim(kHouse.hearth, &Input::ember);
        if (!wait(2, [&] { return hearth_lit; })) return false;
        const auto at_fire = [](const auto& one) { return one.x == kHouse.hearth.x && one.y == kHouse.hearth.y; };
        if (std::none_of(land.things.begin(), land.things.end(), [&](const Thing& t) { return t.kind == Thing::kFire && at_fire(t); })) return false;
        if (std::none_of(events.begin(), events.end(), [&](const Event& e) { return e.kind == Event::kKindle && at_fire(e); })) return false;
        run(1);
        if (!hearth_lit || !burning.empty() || people.at(0).dir != wind.a) return false;
        if (!wait(12, [&] { return autumn && story.at == 9 && !cut.on(); })) return false;
        if (hearth_lit || !burning.empty()) return false;
        walk(kHouse.bench.x + 8, kHouse.bench.y + 22);
        act();
        if (!hero.jar) return false;
        walk(750, 300);
        return wait(6, [&] { return !is_home() && !cut.on(); });
    }
};

void play(int seed) {
    Story g(seed);
    const auto reached = [&](bool ok, const char* where) {
        printf("Seed %d, %s at %.0f s, %.0f %.0f, %d hearts, story %d, %d falls\n", seed, where, g.time, g.hero.x, g.hero.y, g.hero.hp, g.story.at, g.notes.fell);
        beyond::check(ok, std::string(where) + " from beginning " + std::to_string(seed));
        return ok;
    };
    if (!reached(g.home(), "heath")) return;
    if (!reached(g.stone(), "wind")) return;
    if (!reached(g.isle(), "root")) return;
    if (!reached(g.lake(), "old one asleep")) return;
    reached(g.stay(), "end and back");
}

}  // namespace

int main() {
    for (int seed : {1, 2, 3}) play(seed);
    return beyond::result();
}
