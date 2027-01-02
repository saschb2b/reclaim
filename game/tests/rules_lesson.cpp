// Both readers need the same word and time to get there.
#include "play.h"

using namespace reclaim;
using beyond::check;

namespace {

Play morning(bool wet, double wind) {
    Play g(3);
    g.start_heath(wet);
    g.hero.jar = false;
    g.blow(wind);
    g.clock = Rules::kDawn - 1 + 109 / kDay;
    g.put(284, 776);
    return g;
}

void read(bool wet, double wind) {
    auto g = morning(wet, wind);
    const auto& o = g.people[0];
    const auto& f = g.people[1];
    check(g.wait(9, [&] { return o.finger > 0; }), "Okka begins after both have sat down");
    check(o.seat && f.seat && o.hands() == Person::kTeaches && f.hands() == Person::kReads, "one teaches and one reads");
    check(std::abs(f.x - o.x - 8) < 1 && std::abs(f.y - o.y) < 1, "two seats within reach of one book");
    check(Rules::to_wood({o.x, o.y}) < 1 && Rules::to_wood({f.x, f.y}) < 1, "both sit on the same log");
    int words = 0;
    bool waits = true;
    double word = 0;
    for (int i = 0; i < 12 * 60 && f.finger < 1; ++i) {
        const double before = o.finger, child = f.finger;
        g.press();
        if (child < f.finger && !word) word = before;
        if (f.finger > o.finger || (word && word != o.finger)) waits = false;
        if (word && f.finger == word) words++, word = 0;
    }
    std::printf("Water %d wind %.2f seats (%.1f,%.1f) (%.1f,%.1f), %d words\n", wet, wind, o.x, o.y, f.x, f.y, words);
    check(waits && words == 4 && f.finger == 1, "Okka waits for Fenna at every word");
    check(g.wait(2, [&] { return f.finger == 0 && o.finger == 0; }), "they go back to the start of the next line");
    g.clock = Rules::kDawn - 1 + 153 / kDay;
    g.run(9);
    check(!o.by_book() && !f.by_book() && !o.walks && !f.walks && o.seat && !f.seat, "both go back to their own places");
}

void ask(int who) {
    auto g = morning(false, 0);
    const auto& o = g.people[0];
    const auto& f = g.people[1];
    check(g.wait(9, [&] { return f.finger > 0.02; }), "in the middle of a word");
    g.put(who ? 270 : 245, 765);
    const double word = o.finger, letter = f.finger;
    g.press(button(&Input::act));
    g.run(0.5);
    check(g.saying.there() && g.saying.who == who, "the nearer reader answers");
    check(o.finger == word && f.finger == letter && o.paused && f.paused, "neither loses her place");
    check(g.wait(6, [&] { return f.finger > letter; }), "they continue together");
    g.put(255, 768);
    g.run(0.4, {0, -1});
    check(g.hero.y < 731, "Taper can walk across the log between the readers");
    g.put(255, 748);
    g.run(0.35);
    check(g.hero.x == 255 && g.hero.y == 748 && length(o.x - 255, o.y - 748) >= 12.9 && length(f.x - 255, f.y - 748) >= 12.9, "Taper has room even between the two seats");
    g.put(284, 776);
    check(g.wait(3, [&] { return f.seat && o.seat; }), "they can sit back down");
}

}  // namespace

int main() {
    for (bool wet : {false, true}) for (double wind : {0., kPi}) read(wet, wind);
    ask(0);
    ask(1);
    auto g = morning(false, 0);
    g.waits_for_okka = true;
    g.run(8);
    check(!g.people[0].by_book() && !g.people[1].by_book(), "the first meeting has its own day");
    g = morning(true, 0);
    g.wake = 0.1;
    g.run(8);
    check(!g.people[0].by_book() && !g.people[1].by_book(), "everyone still goes to the first water");
    return beyond::result();
}
