// On the second morning follow Okka, with Taper in her way.
#include "game/rules/wash.h"
#include "play.h"

using namespace reclaim;
using beyond::check;

namespace {

Play morning(double wind, Point taper) {
    Play g(3);
    g.start_heath(false);
    g.clock = Rules::kDawn;
    g.blow(wind);
    g.put(taper.x, taper.y);
    return g;
}

bool trip(double wind, Point taper) {
    auto g = morning(wind, taper);
    const auto& one = g.people.front();
    bool washed = false, carried = false;
    int pours = 0, frames = 0;
    for (int step = 0; step < 70 * 60; ++step) {
        const auto before = one.hands();
        g.press();
        if (one.hands() == Person::kWashes && !one.walks && std::abs(length(one.x - Wash::kTub.x, one.y - Wash::kTub.y) - 13) < 1) washed = true;
        if (one.hands() == Person::kCarries && one.walks && washed) carried = true;
        if (one.hands() == Person::kWaters) {
            if (before != Person::kWaters) ++pours;
            if (carried && !one.walks && std::abs(length(one.x - Wash::kBeans.x, one.y - Wash::kBeans.y) - 10) < 1) ++frames;
        }
    }
    const Point seat = one.is_east ? one.west : one.east;
    const bool home = one.seat && !one.walks && length(one.x - seat.x, one.y - seat.y) < 4;
    const bool stays = g.hero.x == taper.x && g.hero.y == taper.y;
    const bool good = pours == 1 && std::abs(frames - Wash::kPour * 60) <= 1 && home && stays;
    if (!good) std::printf("wind %.2f Taper %.0f %.0f, washes %d carries %d pours %d frames %d home %d stays %d\n",
                           wind, taper.x, taper.y, washed, carried, pours, frames, home, stays);
    return good;
}

void question(Person::Work when, bool about_gran) {
    auto g = morning(0, {120, 790});
    if (!about_gran) g.hero.jar = false;
    const auto& one = g.people.front();
    const bool walking = when == Person::kToTub || when == Person::kCarries || when == Person::kBackToFire;
    check(g.wait(58, [&] { return one.hands() == when && (walking ? one.walks : one.worked > 0.4); }), "find her at work");
    g.put_near(one.x, one.y + 19);
    const double x = one.x, y = one.y, time = one.worked;
    g.press(button(&Input::act));
    check(about_gran ? g.talk.on() : g.saying.there(), "she can answer on the way as well");
    g.run(0.5);
    check(one.x == x && one.y == y && one.worked == time && !one.walks, "the hands and feet wait for the words");
    check(one.hands() == (when == Person::kCarries || when == Person::kWaters ? Person::kHolds : Person::kIdle), "a full bowl stays in her hands");
    g.put(120, 790);
    check(g.wait(9, [&] { return one.hands() == when && (one.walks || one.worked > time); }), "the job continues");
}

}  // namespace

int main() {
    int passed = 0;
    for (double wind : {0., kPi}) {
        for (const Point at : {Point{120, 790}, Point{229, 787}, Point{176, 790}, Point{203, 789}, Point{250, 798}}) passed += trip(wind, at);
    }
    std::printf("From washing to beans and back, %d of 10\n", passed);
    check(passed == 10, "Taper can stand at either end and between");
    for (bool about_gran : {false, true}) {
        for (auto work : {Person::kToTub, Person::kWashes, Person::kCarries, Person::kWaters, Person::kBackToFire}) question(work, about_gran);
    }
    auto g = morning(kPi, {120, 790});
    g.clock = 0.64;
    g.sleep_until(0.04);
    check(g.wait(12, [&] { return g.people.front().hands() == Person::kWaters; }), "after sleeping Taper can still see the water go on the beans");
    g.sleep_until(0.62);
    g.run(3);
    check(g.people.front().hands() == Person::kIdle, "a skipped day leaves no bowl in the evening");
    return beyond::result();
}
