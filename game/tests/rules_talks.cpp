// Two who speak in turn: the whole row, a row that Taper walks away from, and the order in which they come.
#include "play.h"

using namespace reclaim;
using beyond::check;

namespace {

using Step = Talk::Step;

const Input kUse = button(&Input::act);

int find(const Rules& g, Person::Kind kind) {
    for (size_t i = 0; i < g.people.size(); i++) if (g.people[i].kind == kind) return static_cast<int>(i);
    return -1;
}

Play camp(int seed = 3) {
    Play g(seed);
    g.start_heath();
    g.wolves.clear(), g.dog.there = false;
    g.blow(0);
    return g;
}

void go_to(Play& g, Person::Kind kind) {
    const Person& one = g.people[static_cast<size_t>(find(g, kind))];
    g.put_near(one.x, one.y + 14);
    g.press();
}

struct Heard {
    std::string all;     // T: Taper, O: the other one
    double seconds = 0, quiet = 0;
};

// Listen to the end. Every step of it takes the time that the row gives it.
Heard listen(Play& g) {
    Heard h;
    std::string last;
    int step = -1;
    double since = 0;
    for (int i = 0; i < 60 * 90 && g.talk.on(); i++) {
        if (g.talk.step != step) step = g.talk.step, since = 0, last.clear();
        if (g.saying.there() && g.saying.text != last) last = g.saying.text, h.all += (g.saying.who < 0 ? "T " : "O ") + last + "\n";
        const Step now = *g.talk.now();
        const double lasts = g.talk.lasts();
        check(g.near.act == Act::kNone, "no sign stands over a talk");
        if (now.kind != Step::kSays) check(!g.saying.there(), "nobody speaks over a silence");
        g.press();
        since += 1.0 / 60, h.seconds += 1.0 / 60;
        if (!g.saying.there()) h.quiet += 1.0 / 60;
        if (g.talk.step != step) check(std::fabs(since - lasts) < 0.04, "a step lasts as long as it should");
    }
    return h;
}

constexpr const char* kHat =
    "O Where did you get that hat?\nT From my gran.\nO She still has my goat.\nT She's in here.\nO And the goat?\nT It ate the curtains.\nO Good.\n";

void hear_okka() {
    Play g = camp();
    const int okka = find(g, Person::kOkka);
    go_to(g, Person::kOkka);
    check(g.near.act == Act::kTalk && g.near.which == okka, "she can be spoken to");
    g.press(kUse);
    check(g.talk.on() && g.talk.who == okka, "one press begins it");
    const double back = std::remainder(g.people[static_cast<size_t>(okka)].dir - g.hero.dir, kTau);
    check(std::fabs(std::fabs(back) - kPi) < 0.01, "they turn to each other");
    const Heard first = listen(g);
    printf("Okka's first talk lasts %.1f s, %.1f of them without a word\n%s", first.seconds, first.quiet, first.all.c_str());
    check(first.all == kHat, "every line of it, in turn");
    check(g.stool == 1 && g.jar.is_down && !g.hero.jar, "the stool is pushed and the jar stands there");
    Point stool;
    check(g.stool_place(stool) && std::fabs(length(stool.x - g.hero.x, stool.y - g.hero.y) - 12) < 0.01 && length(stool.x - g.jar.at.x, stool.y - g.jar.at.y) > 8, "beside Taper, and not on the jar");
    check(g.near.act == Act::kNone || g.near.act == Act::kTalk, "and the sign may come back");
    g.press(kUse);
    const Heard second = listen(g);
    check(second.all == "T Did she touch the stone?\nO She made me smell her hand.\nT Onions?\nO Onions.\n", "her second one");
    g.press(kUse);
    check(!g.talk.on() && g.saying.text == "The beans aren't for the dog.", "after it she says something else");
    g.put_near(300, 880);
    g.press();
    check(!g.jar.is_down && g.hero.jar, "the jar comes along by itself");
}

constexpr const char* kRike = "T What barn?\nO Well. Rike came by, and...\nT Who's Rike?\n";

void go_away(Talk::Which which, Person::Kind kind_of, const char* lines) {
    // At each step of it. What has begun ends, and nothing is lost or said twice.
    for (int at = 0; at < Talk::steps_of(which); at++) {
        Play g = camp();
        for (int i = 0; i < which; i++) g.talked[i] = static_cast<int8_t>(Talk::steps_of(i));
        go_to(g, kind_of);
        const Point stood{g.hero.x, g.hero.y};
        g.press(kUse);
        std::string all, last;
        const auto hear = [&] {
            if (g.saying.there() && g.saying.t == 0) last = g.saying.text, all += (g.saying.who < 0 ? "T " : "O ") + last + "\n";
        };
        hear();
        while (g.talk.on() && g.talk.step < at) g.press(), hear();
        g.run(0.1);
        const Step::Kind kind = g.talk.now()->kind;
        const std::string line = g.saying.text;
        g.put(stood.x - 5, stood.y + 5);
        g.press();
        check(g.talk.on(), "a small step does not end it");
        const double left = g.saying.lasts - g.saying.t;
        g.put(stood.x - 30, stood.y + 30);
        g.press();
        if (kind == Step::kSays) {
            check(!g.talk.on() && g.talked[which] == at + 1, "the next line waits");
            check(g.saying.text == line && !g.wait(left - 0.1, [&] { return g.saying.text != line; }), "the line is said to its end");
        } else if (kind == Step::kSilent) {
            const bool is_last = at + 1 == Talk::steps_of(which);
            check(!g.talk.on() && g.talked[which] == at + is_last, "a silence begins again, unless it was the end");
        } else {
            check(g.talk.on(), "what somebody does goes on");
            g.run(g.talk.lasts());
            check(!g.talk.on() && g.talked[which] == at + 1, "to its end, and then it waits");
        }
        g.run(6);
        check(g.hero.jar && !g.jar.is_down, "the jar is with her");
        check(!g.saying.there(), "nobody speaks to her back");
        if (g.talked[which] < Talk::steps_of(which)) {
            g.put(stood.x, stood.y);
            g.press();
            g.press(kUse);
            check(g.talk.on() && g.talk.step == g.talked[which], "it goes on where it was");
            hear();
            while (g.talk.on()) g.press(), hear();
        }
        check(all == lines, "nothing is missing and nothing comes twice, left at step " + std::to_string(at));
    }
}

// What one does meanwhile does not matter, as long as she stays. A bite does.
void fight() {
    Play g = camp();
    go_to(g, Person::kOkka);
    const double clock = g.clock;
    g.press(kUse);
    g.press(button(&Input::sweep));
    check(g.talk.on() && g.hero.sweep > 0, "she can sweep meanwhile");
    g.run(0.5);
    check(g.talk.on() && g.clock == clock, "the talk goes on, and the day waits for it");
    const std::string line = g.saying.text;
    check(g.hurt_hero(1, g.hero.x - 5, g.hero.y), "something hits her");
    g.press();
    check(!g.talk.on() && g.saying.text == line && g.talked[Talk::kHat] == 1, "the line is said, and the next one waits");
}

void hurry() {
    Play g = camp();
    go_to(g, Person::kOkka);
    g.press(kUse);
    double seconds = 0;
    for (; g.talk.on(); seconds += 1.0 / 60) {
        const Step now = *g.talk.now();
        const int step = g.talk.step;
        const double t = g.talk.t;
        g.press(kUse);
        if (now.kind == Step::kSays) check(!g.talk.on() || g.talk.step == step + 1, "the button brings the next line at once");
        else check(g.talk.step != step ? t > now.lasts - 0.03 : g.talk.t > t, "and never cuts off a silence");
    }
    check(seconds > 3.9 && seconds < 4.3, "only the silences and what they do are left");
}

void take_turns() {
    Play g = camp();
    for (const auto kind : {Person::kTjark, Person::kJelle, Person::kFenna}) {
        go_to(g, kind);
        g.press(kUse);
        check(!g.talk.on() && g.saying.there(), "before Okka knows it the others only say a word");
    }
    g.talked[Talk::kHat] = static_cast<int8_t>(Talk::steps_of(Talk::kHat));
    const struct {
        Person::Kind kind;
        const char* all;
    } kNext[] = {
        {Person::kTjark, "O Mind the sparks. The barn...\n"},
        {Person::kTjark, kRike},
        {Person::kJelle, "O She was going to pay on Monday.\n"},
        {Person::kFenna, "O Is she all in there?\nT Not the hat.\nO Does she snore?\n"},
    };
    for (const auto& one : kNext) {
        go_to(g, one.kind);
        const Person before = g.people[static_cast<size_t>(find(g, one.kind))];
        g.press(kUse);
        check(g.talk.on(), "the next talk begins");
        double went = 0;
        if (one.kind == Person::kFenna) {
            const Person& child = g.people[static_cast<size_t>(find(g, one.kind))];
            Play all = g;
            while (all.talk.now()->kind != Step::kSays) {
                const Person& now = all.people[static_cast<size_t>(find(g, one.kind))];
                const Point was{now.x, now.y};
                all.press();
                went += length(now.x - was.x, now.y - was.y);
                check(length(now.x - all.hero.x, now.y - all.hero.y) > 9, "she does not walk through Taper");
            }
            check(went > 60, "she walks once round it");
            check(length(child.x - before.x, child.y - before.y) < 0.01, "from her place");
        }
        check(listen(g).all == one.all, "all of it is said");
        const Person& after = g.people[static_cast<size_t>(find(g, one.kind))];
        check(length(after.x - before.x, after.y - before.y) < 0.01, "and everybody is back at their place");
    }
    go_to(g, Person::kTjark);
    g.press(kUse);
    check(!g.talk.on() && g.saying.text == "If you feed him once, he...", "Tjark does not begin with the barn again");
    go_to(g, Person::kJelle);
    g.press(kUse);
    check(g.saying.text == "Want to buy a mill?", "and Jelle comes round to the mill");
    // Once the water is there nobody speaks of her.
    Play green(3);
    green.start_heath(true);
    for (const Person& one : green.people) check(green.talk_with(one) == Talk::kNothing, "none of it comes after the water");
}

}  // namespace

int main() {
    hear_okka();
    go_away(Talk::kHat, Person::kOkka, kHat);
    go_away(Talk::kRike, Person::kTjark, kRike);
    fight();
    hurry();
    take_turns();
    return beyond::result();
}
