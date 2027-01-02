// Back after days. She sits only where it is quiet, and she walks as soon as ever.
#include "play.h"

using namespace reclaim;
using beyond::check;

namespace {

constexpr Point kQuiet{640, 420};  // on the dry heath, far from the camp and from the stone

Play heath(double clock = 0.2) {
    Play g(1);
    g.start_heath();
    g.clock = clock;
    g.put_near(kQuiet.x, kQuiet.y);
    return g;
}

void sits() {
    Play g = heath();
    check(!g.come_back(1.9) && !g.after_days.sits && g.hero.jar, "not before two days");
    check(g.come_back(2) && g.after_days.sits && g.jar.is_down && !g.hero.jar, "after two days she sits, and the jar stands on the ground");
    const double far = length(g.jar.at.x - g.hero.x, g.jar.at.y - g.hero.y);
    check(far > 8 && far < 14, "right beside her");
    check(std::fabs(turn(g.hero.dir, std::atan2(kSpring.y - g.hero.y, kSpring.x - g.hero.x))) < 0.01, "she looks to the stone");
    g.after_days.words = "These words are only for the test.";
    int spoken = 0;
    double first = 0;
    for (int i = 0; i < 120 * 60; i++) {
        const bool was = g.caption.there();
        g.press();
        if (!was && g.caption.there()) spoken++, first = i / 60.0;
    }
    check(spoken == 1 && first > 1 && first < 1.5, "one sentence after a breath, and nothing more in two minutes");
    check(g.after_days.sits, "she still sits");
    g.press({1, 0});
    check(!g.after_days.sits && g.hero.jar && !g.jar.is_down, "a push gets her up, with the jar at her belt");
}

// The same push with and without the days away, step by step
void walks_at_once() {
    for (const int waits : {0, 1, 90, 200}) {
        Play today = heath(), back = heath();
        check(back.come_back(3), "she sits");
        back.after_days.words = "These words are only for the test.";
        today.hero.dir = back.hero.dir;
        today.run(waits / 60.0), back.run(waits / 60.0);
        bool same = true;
        for (int i = 0; i < 60; i++) {
            today.press({0.6, 0.8}), back.press({0.6, 0.8});
            same = same && today.hero.x == back.hero.x && today.hero.y == back.hero.y && back.hero.moves == today.hero.moves;
        }
        check(same && today.hero.walked > 1, "pushed after " + std::to_string(waits) + " steps she is at the same place in each step");
    }
    for (bool Input::*const key : {&Input::sweep, &Input::stone, &Input::roll}) {
        Play today = heath(), back = heath();
        back.come_back(3);
        today.hero.dir = back.hero.dir;
        today.press(button(key)), back.press(button(key));
        const Hero &a = today.hero, &b = back.hero;
        check(a.roll == b.roll && a.sweep == b.sweep && a.throwing == b.throwing && (a.roll > 0 || a.sweep > 0 || a.throwing > 0) && !back.after_days.sits, "a skill begins with its press");
    }
}

void only_where_quiet() {
    Play g = heath(0.7);
    Beast& wolf = g.wolves.front();
    wolf.under = false, wolf.rising = 0;
    wolf.x = g.hero.x + 200, wolf.y = g.hero.y;
    wolf.state = Beast::kGuard;
    check(!g.come_back(9) && g.hero.jar, "not with something awake nearby");
    wolf.state = Beast::kSleep;
    check(g.come_back(9), "but beside one that is asleep");
    g.after_days.words = "These words are only for the test.";
    wolf.state = Beast::kChase;
    g.press();
    check(!g.after_days.sits && g.hero.jar, "she gets up when it wakes");
    bool spoke = false;
    for (int i = 0; i < 300; i++) {
        g.wolves.clear();
        g.press(), spoke = spoke || g.caption.there();
    }
    check(!spoke, "and the sentence does not come later");

    Play bite = heath(0.7);
    bite.come_back(9);
    check(bite.hurt_hero(1, bite.hero.x + 10, bite.hero.y), "sitting protects her from nothing");

    Play wet = heath();
    wet.bring_all_water();
    double x = 1600;
    while (x > 700 && !(wet.depth_at(x, 700) > 0.1 && wet.depth_at(x, 700) < kDeep && wet.fits(x, 700, 5, Rules::kAsHero))) x -= 4;
    wet.wolves.clear(), wet.sleepers.clear(), wet.put(x, 700);
    check(wet.depth_at(x, 700) > 0.1 && !wet.come_back(9), "not in the water");
    Play cut = heath();
    cut.sleep_until(0.62);
    check(!cut.come_back(9), "not while the night goes by");
    Play talk = heath();
    talk.people.front().x = talk.hero.x + 16, talk.people.front().y = talk.hero.y;
    talk.press(), talk.press(button(&Input::act));
    check(talk.talk.on() && !talk.come_back(9) && talk.talk.on(), "not in a talk");
    Play home(1);
    home.start_home();
    check(!home.come_back(9) && !home.jar.is_down, "not at home, where Gran is alive");
}

void places() {
    Play g = heath();
    check(g.place_in_story() == Away::kFirstNight, "the first night");
    g.waits_for_okka = true;
    check(g.place_in_story() == Away::kToTheFire, "before the camp");
    check(g.come_back(5) && std::fabs(turn(g.hero.dir, std::atan2(kFire.y - g.hero.y, kFire.x - g.hero.x))) < 0.01, "where she looks to the fire");
    g.waits_for_okka = false, g.notes.rests = 1;
    check(g.place_in_story() == Away::kToTheStone, "after a rest");
    g.hero.x = kSpring.x - 60, g.hero.y = kSpring.y + 40, g.remember();
    check(g.place_in_story() == Away::kAtTheStone, "at the stone");
    g = heath();
    g.bring_all_water(0.2);
    check(g.place_in_story() == Away::kWaterComes, "the water comes");
    g.bring_all_water(2);
    check(g.place_in_story() == Away::kWaterThere, "the water is there");
    check(!g.hero.jar && g.come_back(5) && !g.jar.is_down, "from then on without the jar");
    g.have[kRoot] = true, g.wake_old();
    check(g.place_in_story() == Away::kOldAwake, "the old one is awake");
    g.old.front().state = Beast::kRests;
    check(g.place_in_story() == Away::kOldRests, "the old one rests");
    int missing = 0;
    for (int i = 0; i < Away::kPlaces; i++) {
        const std::string words = Away::words_at(static_cast<Away::Place>(i));
        missing += words.empty();
        check(words.size() <= 115, "her sentence is short enough");
    }
    if (missing) printf("%d of %d sentences are not written yet\n", missing, static_cast<int>(Away::kPlaces));
}

}  // namespace

int main() {
    sits();
    walks_at_once();
    only_where_quiet();
    places();
    return beyond::result();
}
