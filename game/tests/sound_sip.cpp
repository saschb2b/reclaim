// The night on the dry lake. When the hat is up, the wind is outside at once, and every small thing is heard, down to the third drop. It plays the sounds and measures how loud they are to an ear.
#include <cstdio>
#include <functional>

#include "game/sound/sounds.h"
#include "game/sound/tape.h"
#include "game/tests/loudness.h"

using namespace reclaim;

namespace {
constexpr double kOver = 0.1;  // seconds: a drop is short
int wrong = 0;
void check(bool right, const char* what) {
    printf("%s  %s\n", right ? "right" : "WRONG", what);
    if (!right) wrong++;
}

Rules lake() {
    Rules rules{7};
    rules.start_heath(), rules.wolves.clear(), rules.people.clear(), rules.cut = {};
    return rules;
}
std::vector<double> play(Sounds& sounds, Rules& rules, double seconds, const std::function<void(int step)>& change = [](int) {}) {
    Tape tape;
    size_t from = 0;
    for (int i = -180; i < static_cast<int>(seconds * 60); i++) {
        if (i == 0) from = tape.samples().size() / 2;
        rules.events.clear(), rules.heard.clear(), rules.wind.a = kPi, rules.wind.strong = 0.15;
        if (i >= 0) change(i);
        sounds.step(rules, 1.0 / 60, static_cast<float>(i + 180)), tape.step(sounds.mixer);
    }
    return loudness(tape, from, kOver);
}
double usual(std::vector<double> of) { return std::sort(of.begin(), of.end()), of[of.size() / 2]; }
}  // namespace

int main() {
    Sounds sounds;
    sounds.wait();
    Rules rules = lake();
    sounds.lake = {1, 0};
    const std::vector<double> storm = play(sounds, rules, 12);
    sounds.lake = {1, 1};
    const std::vector<double> behind = play(sounds, rules, 12);
    printf("the wind of the lake %.1f LUFS, at most %.1f. Behind the hat %.1f, at most %.1f\n", usual(storm), most(storm), usual(behind), most(behind));
    check(usual(storm) > usual(behind) + 15, "behind the hat the wind is far away");
    check(usual(behind) > -50, "and still there, outside");
    sounds.lake = {1, 0};
    const std::vector<double> turns = play(sounds, rules, 2, [&](int step) { if (step == 30) sounds.lake.hat = 1; });
    check(most({turns.begin() + 110, turns.end()}) < usual(storm) - 10, "and that within half a second");
    sounds.lake = {1, 1};
    using Small = Sounds::Small;
    const struct { Small what; const char* name; } things[] = {{Small::kCrumb, "a crumb"}, {Small::kCork, "the cork"}, {Small::kSip, "the water"}, {Small::kDrop1, "the first drop"}, {Small::kDrop2, "the second"}, {Small::kDrop3, "the third"}};
    double least = 99, loudest = -99;
    for (const auto& thing : things) {
        const double loud = most(play(sounds, rules, 3, [&](int step) { if (step == 6) sounds.hear(thing.what, rules.hero.x - 14, rules.hero.y, rules); }));
        printf("%-15s %.1f LUFS, %.1f over the wind behind the hat\n", thing.name, loud, loud - usual(behind));
        least = std::min(least, loud - usual(behind)), loudest = std::max(loudest, loud);
    }
    check(least > 7, "behind the hat one hears each small thing, down to the third drop");
    check(loudest < usual(storm), "and none of them is as loud as the storm was");
    printf("%d wrong\n", wrong);
    return wrong ? 1 : 0;
}
