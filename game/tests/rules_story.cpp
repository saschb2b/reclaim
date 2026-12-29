// From her house to the garden. We only read the land and press buttons, even when a try goes wrong.
#include "garden.h"

using namespace reclaim;

namespace {

struct Story : Garden {
    using Garden::Garden;

    // From every side she comes to the nearer arm and stays behind Taper, where the hat hides neither of them.
    bool beside_her() {
        for (const Point& from : {Point{-14, 0}, Point{14, 0}, Point{4, 14}, Point{-4, -14}}) {
            const Person& her = people.at(0);
            const Point at{her.x + from.x, her.y + from.y};
            walk(at.x, at.y);
            if (at_hand || !wait(4, [&] { return at_hand != 0; })) return false;
            if ((at_hand > 0) != (her.x > hero.x) || her.y >= hero.y || std::abs(std::abs(her.x - hero.x) - 11.7) > 1.1) return false;
            press(to(hero.x, hero.y + 10));
            if (at_hand) return false;
        }
        return true;
    }

    bool home() {
        start_home();
        settle();
        if (!beside_her()) return false;
        for (const Point& leaf : kLeaves) {
            walk(leaf.x + 22, leaf.y);
            aim(leaf, &Input::sweep);
            run(0.5);
        }
        if (story.at < 1 || !wait(20, [&] { return people.at(0).inside; })) return false;
        walk(Indoors::door(0).x, Indoors::door(0).y);
        act();
        if (story.at != 2 || near.act != Act::kOpen || !saying.there()) return false;
        walk(Indoors::door(1).x, Indoors::door(1).y);
        walk(Indoors::at(50, -20).x, Indoors::at(50, -20).y);
        if (!wait(4, [&] { return story.at == 3; }) || cut.on() || gust(hero.x, hero.y) > 0) return false;
        // Out and in again, and it is the same hour. Only what the two of them have in there takes the tale on.
        walk(Indoors::door(1).x, Indoors::door(1).y);
        run(9);
        if (cut.on() || story.at != 3 || dark != 0) return false;
        walk(Indoors::at(50, -20).x, Indoors::at(50, -20).y);
        if (!wait(10, [&] { return cut.on(); })) return false;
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
        if (!wait(6, [&] { return wrap == 1; }) || !hearth_lit || !burning.empty()) return false;
        const auto& her = people.front();
        const double towards = std::atan2(hero.y - her.y, hero.x - her.x);
        if (std::abs(turn(her.dir, towards) + 61 * kPi / 180) > 0.01) return false;
        // A step before a whole second under the wrap is still a real step.
        const double before = hero.x;
        run(0.5);
        press(to(before + 10, hero.y));
        if (hero.x <= before || wrap >= 1 || cut.on()) return false;
        if (!wait(2, [&] { return wrap == 0; }) || !wait(3, [&] { return wrap == 1; })) return false;
        // A long wait must leave the clock of the other route alone.
        run(24.9);
        if (wrap != 1 || cut.on()) return false;
        if (!wait(1.3, [&] { return wrap == 0; }) || cut.on()) return false;
        if (!wait(10, [&] { return autumn && story.at == 9 && !cut.on(); })) return false;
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
