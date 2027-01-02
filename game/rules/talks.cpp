// Two who talk in turn about Gran, on the first day at the camp (docs/ABOUT-GRAN.md). A talk is a row of steps: a line, a silence or something that one of them does.
// The hands stay free all the time. Whoever goes away hears the line to its end, and the next one waits until Taper is back.
#include <cstring>

#include "game/rules/rules.h"
#include "game/rules/yard_lines.h"

namespace reclaim {

namespace {

using Step = Talk::Step;

constexpr Step says(const char* text) { return {Step::kSays, Talk::kThem, 0, text}; }
constexpr Step taper(const char* text) { return {Step::kSays, Talk::kTaper, 0, text}; }
constexpr Step silence(double seconds) { return {Step::kSilent, Talk::kThem, seconds, nullptr}; }
using yard_lines::kDown;
using yard_lines::kAround;
using yard_lines::kNoBarn;
using yard_lines::kSpark;
using yard_lines::kAtHat;

constexpr Step kStone[] = {taper("Did she touch the stone?"), says("She made me smell her hand."), taper("Onions?"), says("Onions.")};
constexpr Step kBarn[] = {says("Mind the sparks. The barn...")};
constexpr Step kRike[] = {kNoBarn, taper("What barn?"), says("Well. Rike came by, and..."), kSpark, taper("Who's Rike?"), kAtHat, silence(1)};
constexpr Step kMonday[] = {says("She was going to pay on Monday.")};
constexpr Step kAll[] = {kDown, kAround, says("Is she all in there?"), taper("Not the hat."), says("Does she snore?"), silence(1.5)};

// In the yard the people can keep moving as they speak. Each line waits for a press.
enum Way : uint8_t { kOneBegins, kRuns, kAcross };
struct Row {
    Person::Kind with;
    const Step* steps;
    int count;
    Way way = kOneBegins;
};
template <int N>
constexpr Row row(Person::Kind with, const Step (&steps)[N], Way way = kOneBegins) { return {with, steps, N, way}; }

// As Talk::Which has them. Of two with the same one the first comes first.
constexpr Row kRows[] = {row(Person::kOkka, yard_lines::kAtFire), row(Person::kOkka, kStone), row(Person::kTjark, kBarn), row(Person::kTjark, kRike), row(Person::kJelle, kMonday), row(Person::kFenna, kAll),
                         row(Person::kHer, yard_lines::kGotYou, kRuns), row(Person::kHer, yard_lines::kTooBig, kRuns), row(Person::kHer, yard_lines::kHorse, kRuns),
                         row(Person::kHer, yard_lines::kUncle, kRuns), row(Person::kHer, yard_lines::kRain, kRuns), row(Person::kHer, yard_lines::kMyTurn, kRuns),
                         row(Person::kHer, yard_lines::kTree, kRuns), row(Person::kHer, yard_lines::kMoved, kRuns), row(Person::kHer, yard_lines::kSways, kRuns), row(Person::kHer, yard_lines::kShoulder, kRuns),
                         row(Person::kFenna, yard_lines::kHalfBarrel, kRuns),
                         row(Person::kHer, yard_lines::kAtTheGate, kAcross), row(Person::kHer, yard_lines::kDidYouLook, kAcross), row(Person::kHer, yard_lines::kLooked, kAcross),
                         row(Person::kHer, yard_lines::kBroom, kAcross), row(Person::kHer, yard_lines::kHat, kAcross), row(Person::kHer, yard_lines::kBasket, kRuns),
                         row(Person::kHer, yard_lines::kNeverLooked, kRuns), row(Person::kFenna, yard_lines::kStoneInHand, kRuns), row(Person::kFenna, yard_lines::kWoodBack, kRuns),
                         row(Person::kHer, yard_lines::kAshes, kRuns), row(Person::kHer, yard_lines::kSlippery, kRuns), row(Person::kHer, yard_lines::kHens, kRuns),
                         row(Person::kTjark, yard_lines::kHarmsBottle, kRuns)};
static_assert(std::size(kRows) == Talk::kMany);

constexpr double kBreath = 0.3;  // between two lines
constexpr double kStepAway = Hero::kCycle / 2;
constexpr double kFarthest = 14;  // from her feet to the jar at most

template <class From, class To>
double way(const From& from, const To& to) {
    return std::atan2(to.y - from.y, to.x - from.x);
}

}  // namespace

int Talk::steps_of(int which) { return which >= 0 && which < kMany ? kRows[which].count : 0; }

const Talk::Step* Talk::now() const { return on() && step < steps_of(which) ? &kRows[which].steps[step] : nullptr; }

bool Talk::across() const { return on() && kRows[which].way == kAcross; }
bool Talk::runs() const { return on() && kRows[which].way != kOneBegins; }

double Talk::lasts() const {
    const Step* const one = now();
    return !one ? 0 : one->kind == Step::kSays ? Text::needs(std::strlen(one->text)) + kBreath : one->lasts;
}

Talk::Step::Kind Talk::looks() const {
    const Step* one = now();
    if (one && one->kind == Step::kSilent && step > 0) one--;
    return one && one->kind == Step::kLooksAtHat ? one->kind : Step::kSays;
}

int Rules::talk_with(const Person& person) const {
    if (awake || !(hero.jar || jar.is_down)) return Talk::kNothing;
    for (int i = 0; i < Talk::kMany; i++) {
        const bool is_over = talked[i] >= Talk::steps_of(i);
        if (i > Talk::kHat && talked[Talk::kHat] < Talk::steps_of(Talk::kHat)) return Talk::kNothing;  // Okka is the first who is told.
        if (kRows[i].way == kOneBegins && kRows[i].with == person.kind && !is_over) return i;
    }
    return Talk::kNothing;
}

bool Rules::is_told(const Person& person) const {
    for (int i = 0; i < Talk::kMany; i++) if (kRows[i].way == kOneBegins && kRows[i].with == person.kind && talked[i] < Talk::steps_of(i)) return false;
    return true;
}

void Rules::begin_talk(int which, int who) {
    talk = {};
    talk.which = static_cast<int8_t>(which), talk.who = who, talk.step = talked[which];
    talk.from = {hero.x, hero.y};
    if (!talk.runs()) near = {};
    people[static_cast<size_t>(who)].talks = 0;  // Afterwards they begin with the first of their own lines.
    begin_step();
}

bool Rules::stool_place(Point& at) const {
    if (is_home() || awake) return false;
    at = stool_at;
    if (stool >= 1) return true;
    for (const Person& one : people) {
        if (one.kind != Person::kOkka) continue;
        const Point was{one.x + clamp((kFire.x - one.x) / 3, -10, 10), one.y + 16};  // on the side of the fire, and so far down that it hides neither of her feet. She takes it along when she goes round.
        at = {was.x + (at.x - was.x) * stool, was.y + (at.y - was.y) * stool};
        return true;
    }
    return false;
}

// They turn to each other for each of them, so nobody looks past somebody who has moved.
void Rules::begin_step() {
    Person& person = people[static_cast<size_t>(talk.who)];
    talk.t = 0;
    if (!talk.runs()) {
        person.dir = way(person, hero);
        if (!hero.moves && hero.roll <= 0) hero.dir = way(hero, person);
    }
    const Talk::Step& now = *talk.now();
    if (now.kind == Talk::Step::kPutsDown && jar.is_down) return end_step();  // It stands there already.
    if (now.kind == Talk::Step::kSays) say(who_does(now), now.text);
    if (now.kind == Talk::Step::kPutsDown) {
        // Between the two and a little nearer to whoever looks at the picture, so that neither hides it
        constexpr double kAside = 8;
        const double out = std::min(kFarthest - 4, length(person.x - hero.x, person.y - hero.y) / 2), dir = way(hero, person), side = std::cos(dir) < 0 ? -1 : 1;
        jar = {true, {hero.x + out * std::cos(dir) - side * kAside * std::sin(dir), hero.y + out * std::sin(dir) + side * kAside * std::cos(dir)}};
        hero.jar = false;
    }
    if (Point was; now.kind == Talk::Step::kPushes && stool <= 0 && stool_place(was)) {
        stool_at = {hero.x + (hero.x > was.x ? -3 : 3), hero.y + 16};  // right before her feet
    }
    if (now.kind == Talk::Step::kWalksRound) talk.start = {person.x, person.y}, talk.round = {hero.x, hero.y};
}

void Rules::end_step() {
    const Talk::Step& now = *talk.now();
    if (now.kind == Talk::Step::kPushes) stool = 1;
    if (now.kind == Talk::Step::kTiesBottle) story.told |= Story::kBottle;
    if (now.kind == Talk::Step::kWalksRound) {
        Person& person = people[static_cast<size_t>(talk.who)];
        person.x = talk.start.x, person.y = talk.start.y;
    }
    talked[talk.which] = static_cast<int8_t>(++talk.step);
    if (talk.step >= Talk::steps_of(talk.which) || is_away()) talk = {};
    else begin_step();
}

int Rules::who_does(const Talk::Step& step) const {
    if (step.by == Talk::kTaper) return -1;
    for (size_t i = 0; i < people.size(); i++) if (people[i].kind == step.by) return static_cast<int>(i);
    return talk.who;
}

// A hit ends it as well (hurt_hero).
bool Rules::is_away() const {
    if (talk.at_gate()) return length(hero.x - Gate::kHarm.x, hero.y - Gate::kHarm.y) > 40;
    return !talk.runs() && length(hero.x - talk.from.x, hero.y - talk.from.y) > kStepAway;
}

// Returns whether the press belonged to the talk.
bool Rules::step_talk(double dt, bool use) {
    if (!at_bench && jar.is_down && (cut.on() || dead > 0 || awake || (!talk.on() && length(hero.x - jar.at.x, hero.y - jar.at.y) > kFarthest + kStepAway))) jar = {}, hero.jar = !awake;
    if (!talk.on()) return false;
    if (cut.on() || dead > 0 || awake) return talk = {}, false;
    const Talk::Step& now = *talk.now();
    const bool runs = talk.runs();
    talk.t += dt;
    switch (now.kind) {
    case Talk::Step::kSays:
        // Her line stands until it is read, wherever she goes. The next one is not said.
        if (is_away()) return talked[talk.which] = static_cast<int8_t>(talk.step + 1), talk = {}, false;
        if ((runs || (opening == kRiver && talk.which == Talk::kHat)) && !use) {
            talk.t = std::min(talk.t, talk.lasts());
            saying.t = std::min(saying.t, saying.lasts - kBreath);
            break;
        }
        if (use) saying = {};
        if (use || talk.t >= talk.lasts()) end_step();
        break;
    case Talk::Step::kTiesBottle:  // He needs her bag within reach for the whole knot.
        if (is_away()) return talk = {}, false;
        break;
    case Talk::Step::kSilent:
        if (is_away()) {  // It begins again when she is back, unless nothing comes after it.
            if (talk.step + 1 == Talk::steps_of(talk.which)) talked[talk.which] = static_cast<int8_t>(talk.step + 1);
            return talk = {}, false;
        }
        break;
    case Talk::Step::kKnocks:
        for (const double at : {0.8, 1.05}) if (talk.t >= at && talk.t - dt < at) tell(Event::kTap, jar.at.x, jar.at.y);
        break;
    case Talk::Step::kPushes: stool = std::min(0.999, smooth(0, 1, talk.t / now.lasts)); break;
    case Talk::Step::kWalksRound: walk_round(); break;
    default: break;
    }
    if (now.kind != Talk::Step::kSays && talk.t >= now.lasts) end_step();
    return !runs;
}

// Once round the jar and round Taper, back to the place where the child came from. Closer on both sides, because the others sit there.
void Rules::walk_round() {
    constexpr double kBehind = 14;
    Person& person = people[static_cast<size_t>(talk.who)];
    const double far = length(talk.start.x - talk.round.x, talk.start.y - talk.round.y), dir = way(talk.round, talk.start);
    const double r = (far + kBehind) / 2, x = talk.round.x + (r - kBehind) * std::cos(dir), y = talk.round.y + (r - kBehind) * std::sin(dir);
    const double a = dir + kTau * smooth(0, 1, talk.t / talk.lasts());
    const double along = r * std::cos(a - dir), aside = 0.62 * r * std::sin(a - dir);
    const Point to{x + along * std::cos(dir) - aside * std::sin(dir), y + along * std::sin(dir) + aside * std::cos(dir)};
    if (length(to.x - person.x, to.y - person.y) > 0.01) person.dir = way(person, to);
    if (fits(to.x, to.y, 4, kOnFoot)) person.x = to.x, person.y = to.y;
}

}  // namespace reclaim
