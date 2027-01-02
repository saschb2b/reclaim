// Everything that the game knows about a moment. The rules (rules.h) change it, and the picture only reads it.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "game/rules/indoors.h"
#include "game/rules/yard.h"
#include "game/rules/land.h"
#include "game/rules/numbers.h"

namespace reclaim {

constexpr double kDay = 480;    // seconds from one morning to the next
constexpr double kDeep = 0.52;  // from here on nobody can stand in the water
constexpr int kHearts = 6;
constexpr int kDigger = 4;
constexpr int kSnorer = 5;  // Beast::k of the sixth hill, last to leave and last to come home

enum Skill : uint8_t { kSweep, kThrow, kEmber, kRoll, kSkills };
enum Piece : uint8_t { kWind, kRoot, kPieces };  // of the land, which one carries on a skill
constexpr int8_t kOnNothing = -1;

// Only movement, hold and run last beyond the press.
struct Input {
    double x = 0, y = 0;
    bool sweep = false, stone = false, ember = false, roll = false, act = false, hold = false;
    bool up = false, down = false, left = false, right = false, back = false;
    bool run = false;
    Point dodge_dir{};  // which way the stick pointed on the press, also for an early tap
    bool skip = false;            // hold the dodge button in the opening
    bool tapped_dodge = false;  // dismiss its sign even when the move must wait
};

// Whoever walks.
struct Body {
    double x = 0, y = 0, dir = 0;
    double stride = 0;           // so far it has walked, for the picture
    double held = 0;             // so long thorns hold it
    int side = 1;                // on which it circles
    Point bend, destination;     // the next bend and where the trail led when we chose it
    double hit_stop = 0;         // only the two who meet stand still
    double follow_until = 0;     // when to look for a better way
};

struct Sweep {
    struct Touch {
        int number;
        double left;
        bool asleep;
    };
    Point from;
    double pause = 0;
    std::vector<Touch> touches;
};

struct Hero : Body {
    Sweep blade;
    static constexpr double kCycle = 28.8;  // pixels from one left foot to the next at full pace
    double reach = 1;  // share of that step on this frame
    double run = 0;    // how far she has come up to speed on this hold, from 0 to 1
    static constexpr double kLeap = 1.5;  // A run is longer steps and not quicker ones.
    double leap() const { return lerp(1, kLeap, smooth(0, 1, run)); }
    int hp = kHearts;
    static constexpr double kTuck = 0.25, kRise = 0.35, kDodge = kTuck + kRise;
    double roll_phase = 1;
    static constexpr double roll_safe_until = 0.5;
    static constexpr double kTucked = 2;  // her radius between bodies
    double stumble = 0;
    Point shove;  // the short step away from a bite, once the pause is over
    double roll = 0, sweep = 0, throwing = 0, immune = 0;  // seconds left of each
    double walked = 0, wet = 0, hidden = 0, still = 0, laid = 0, puff = 0, sown = 0;
    double cool[kSkills] = {};
    bool flies = false, moves = false, sits = false, sails = false;
    bool braced = false;  // pressing against an edge this step
    bool young = false;
    bool jar = false;            // carries her ashes at the belt
    bool bare = false;           // has taken her hat off
    enum Care : int8_t { kNotNow, kKneels, kPours, kIsSeen } care = kNotNow;  // down beside somebody small, with her hat against the wind: waits, pours, and they have looked at her
    double along = 0;            // and where in the row before her she is at it: pixels from the middle, east is above 0. The next one lies 10 from it.
    Point safe{30, 620};         // where there was firm ground last
};

struct Noise {
    double x, y, r;
    bool knock = false;
};

// One step to listen. Two to know where. A stone holds the ear, never the nose or the eye.
struct Ear {
    enum Heard : uint8_t { kQuiet, kFirst, kFound, kKnock };
    static constexpr double kSpell = 1.55, kSleeping = 0.6;
    double left = 0;
    bool drawn = false, follows = false;
    Point at;
    Heard listen(const std::vector<Noise>& sounds, const Body& who, bool asleep, double dt);
};

struct Beast : Body {
    Ear ear;
    enum Kind : uint8_t { kWolf, kMud, kOld } kind = kWolf;
    enum State : uint8_t {
        kRest, kGuard, kSleep, kAlert, kChase, kCrouch, kLeap, kPant, kFlee, kWary, kReturn, kBeaten,  // of wolves
        kUnder, kRise, kStuck, kBack, kDigs, kGone,                                                      // of what sleeps in the mud, which leaps, too
        kBulge, kJump, kMouth, kHome, kTired, kRests,                                                    // and of the old one
        kListen, kBank,  // a wolf checks a lost trail or paces the water's edge
    } state = kRest;
    int number = 0;              // of all, for what hits each of them once
    int k = 0;                   // of its kind
    int hp = 0;
    double t = 0;                // in this state
    double cool = 0, hurt = 0, push_x = 0, push_y = 0;
    bool swept = false;
    bool under = false;          // no longer in reach
    bool bit = false, may = false, drinks = false;
    enum Trip : uint8_t { kBed, kOut, kRange, kIn, kToLake, kShore } trip = kBed;
    double boards = 0;  // distance left for the last feet to cross
    int next = 0;  // next bend on this leg, held through a fight
    double suspects = 0;         // from 0 to 1: then it is sure
    enum Why : uint8_t { kNothing, kSmelled, kSeen, kHeard } why = kNothing;
    Why sign = kNothing;         // first visible warning, held through kAlert
    double rising = 0;           // feet stay in place until the body is up
    double outside = 0;          // seconds beyond the edge of camp without a hit
    bool has_aim = false;
    Point aim, post, from, to;
    bool has_from = false;
    double wind = 0;             // for which the post was chosen
    double lost = 0, look = 0, near = 0;
    double fresh = 9;            // seconds since it felt something
    double speed = 0, z = 0;     // of a leap, and how high it is
    Point start;                 // of a jump
    static constexpr double kFallen = 1.1, kBreath = 5.2;
    double breath() const {
        if (state != kBeaten || t < kFallen) return 0;
        const double phase = std::fmod(t - kFallen, kBreath);
        return smooth(0, 1.3, phase) * (1 - smooth(1.7, 4.2, phase));
    }
    bool hunts() const { return state == kChase || state == kListen || state == kBank || state == kCrouch || state == kLeap || state == kPant; }
};

// The last pair on the first night. The little hollow is at the end of their way.
struct Bowl {
    enum State : uint8_t { kAway, kWaiting, kLooking, kSaved, kHalf, kAfter } state = kAway;
    uint8_t laps = 0;
    double seconds = 0;
    bool tonight() const { return state != kAway && state != kAfter; }
    bool waits() const { return state == kWaiting || state == kLooking; }
    bool holds(const Beast& w) const { return waits() && w.trip == Beast::kRange && (w.k == kDigger || w.k == kSnorer); }
};

struct Person : Body {
    enum Kind : uint8_t { kHer, kOkka, kFenna, kTjark, kJelle } kind = kHer;
    Point west, east;            // where this one stands in the lee
    bool is_east = true;         // and on which side that is now
    bool seat = false, small = false, walks = false, inside = false;
    double wait = 0, long_way = 0;
    int talks = 0, stage = -1;

    // What the hands are doing. A question can stop them in the middle of a pour.
    enum Work : uint8_t { kIdle, kToTub, kWashes, kCarries, kHolds, kWaters, kBackToFire, kToBook, kTeaches, kReads } work = kIdle;
    double worked = 0, finger = 0;  // seconds on the job, and how far along the line she points
    bool by_book() const { return work == kToBook || work == kTeaches || work == kReads; }
    bool paused = false;
    Work hands() const {
        if (!paused) return work;
        return work == kCarries || work == kWaters ? kHolds : kIdle;
    }
};

struct Dog : Body {
    Point home;
    enum State : uint8_t { kLies, kComes, kGoes } state = kLies;
    double t = 0;
    int knows = 0;
    bool nose = false, there = false;
};

struct Sheep : Body {
    Point home, to;
    bool goes = false;
    double bolt = 0;             // seconds left at a run
    double t = 0;
    int look = 0;
};

struct Wind {
    double a = 0, to = 0, strong = 0.85, t = 0, next = 44;
    enum Phase : uint8_t { kBlows, kLull, kComes } phase = kBlows;
    bool lee_is_east = true;
};

struct Puff {  // of the hero's scent
    double x, y, from_x, from_y, t = 0, r = 6, strong = 1;
};
struct Shot {
    Skill kind;
    double x, y, across, down, t = 0, lasts = 0;
    bool wind = false, root = false, over = false;
    double sown = 0;
    uint32_t hit = 0;            // a bit for each beast
};
struct Gust {  // of a sweep that leaves the blade
    double x, y, across, down, r = 14, t = 0;
    bool root = false, over = false;
    double sown = 12;
    uint32_t hit = 0;
};
struct Spark {
    double x, y, t = 2.6, next = 0;
    uint8_t tag = 0;
};
constexpr uint8_t kSmoking = 4;  // State::tag
constexpr double kFireWarning = 0.5;
struct Smoke {
    int cell;
    double left = kFireWarning;
};
struct Ember {
    Point from, to;
    double radius = 0;  // zero for one cell, more for the wind piece
    uint8_t tag = 0;
    double left = kFireWarning;
    Point at() const {
        const double t = 1 - left / kFireWarning;
        return {lerp(from.x, to.x, t), lerp(from.y, to.y, t)};
    }
};
struct Growth {
    enum Kind : uint8_t { kHedge, kThorn, kLily, kRaft } kind;  // hides and slows, holds, heals, carries
    double x, y, r, t, lasts;
    uint32_t held = 0;
    double look = 0;
};
struct Leaf {  // of the lake, which the wind drives
    double x, y, across = 0, down = 0, r = 16;
    int look = 0;
};
struct Ring {
    double x, y, t, lasts, r;
    bool hard = false;
};
struct Swept {  // a leaf on the path at home
    double x, y, gone = 0, dir = 0;
};

// For picture and sound: what has just happened.
struct Event {
    enum Kind : uint8_t {
        kLull, kFoot, kWade, kSplash, kSweeps, kThrows, kKnock, kPlop, kHiss, kKindle, kEmberFalls, kSparks, kRolls, kGlides, kHurt, kHeal, kHit, kDull, kYelp, kHowl, kGrowl, kRises, kFlop,
        kDigsIn, kRumble, kBulges, kThud, kTires, kCalm, kLift, kGain, kTick, kBark, kLeaves, kBreath, kPasses, kLeavesBoards, kLap, kHeapBreath, kScrape, kTap, kGate, kCup, kStick, kGranStep,
    } kind;
    double x = 0, y = 0, to_x = 0, to_y = 0;
    int k = -1;             // kPasses gives the hill that passed the camp
    bool blade = false;     // a sweep reached this place, even if a thrown stone arrived in the same step
    bool last_hit = false;  // kHit and kDull give the direction of the blow in to_x and to_y
};

enum class Act : uint8_t { kNone, kOpen, kListen, kTake, kTalk, kRest, kLift, kReach, kRead };
struct Near {  // what lies within reach
    Act act = Act::kNone;
    int which = 0;
    double x = 0, y = 0, far = 0;
    const char* word = "";
    double hold = 0;             // so long it takes. 0: at once
};

struct Place {  // where one can rest
    double x, y;                 // the middle
    Point seat;
    enum Kind : uint8_t { kAtFire, kAtShelter, kAtGarden } kind;
};

struct Panel {
    enum Kind : uint8_t { kNone, kBind, kResting } kind = kNone;
    enum Row : uint8_t { kUntilMorning, kUntilNight, kWindRow, kRootRow, kStay, kUp };
    Place::Kind place = Place::kAtFire;
    int row = 0;
    std::vector<Row> rows;
    bool open() const { return kind != kNone; }
};

struct Text {
    std::string text;
    double t = 0, lasts = 0;
    int who = -1;                // -1: the hero, else one of the people
    Point at;                    // where that one stood
    bool there() const { return !text.empty(); }
    static double needs(size_t letters) { return 1.6 + static_cast<double>(letters) * 0.055; }  // seconds to read them
};

// Two who speak in turn. The rows are in talks.cpp. The picture draws what this says and needs nothing else.
struct Talk {
    static constexpr int8_t kTaper = -1, kThem = -2;  // Taper, and whoever the talk is with
    enum Which : int8_t { kNothing = -1, kHat, kStone, kBarn, kRike, kMonday, kAll, kGotYou, kTooBig, kButter, kUncle, kCup, kMyTurn, kTree, kMoved, kPant, kShoulder, kAtGate,
                           kAtTheGate, kDidYouLook, kLooked, kBroom, kCatchIt, kBasket, kMany };
    struct Step {
        enum Kind : uint8_t { kSays, kSilent, kPutsDown, kKnocks, kPushes, kWalksRound, kLooksRound, kBeats, kLooksAtHat } kind;
        int8_t by;               // who does it: kTaper, kThem, or a Person::Kind when more than two speak
        double lasts;            // A line lasts as long as it is.
        const char* text;
    };
    int8_t which = kNothing;
    int who = -1, step = 0;      // one of the people, and how far they have come
    double t = 0;                // since this step began
    Point from;                  // where Taper stood when they began to speak
    Point start, round;          // where the child began her walk, and what she walks round
    bool on() const { return which != kNothing; }
    const Step* now() const;     // or nullptr
    double lasts() const;        // of this step, with the breath after a line
    Step::Kind looks() const;    // kLooksAtHat, also in the silence after it. Else kSays, and they look at each other.
    static int steps_of(int which);
    bool across() const;        // from one side of the yard to the other, with the stick free
    bool runs() const;           // in the yard the stick stays free and Use brings the next line
};

struct Jar {  // while it is not at her belt
    bool is_down = false;
    Point at;
};

// Taper after days without her (away.cpp). She sits until the first press and says one sentence.
struct Away {
    enum Place : uint8_t { kToTheFire, kFirstNight, kToTheStone, kAtTheStone, kWaterComes, kWaterThere, kOldAwake, kOldRests, kPlaces } place = kToTheFire;
    static constexpr double kLong = 2;  // days of ours
    bool sits = false, said = false;
    double t = 0;
    Point to;                           // where she wants to go, and looks
    std::string words;
    static const char* words_at(Place place);
};

struct Cut {  // while nobody plays
    enum Kind : uint8_t { kNone, kFade, kAwake } kind = kNone;
    enum Then : uint8_t { kNothing, kEvening, kAutumn, kToHeath, kUntil } then = kNothing;
    double t = 0, hold = 0, end = 0, x = 0, y = 0;
    double until = 0;            // which time of the day, for kUntil
    std::string text;
    bool on() const { return kind != kNone; }
};

struct Notes {
    int smelled = 0, seen = 0, heard = 0, fires = 0, rests = 0, fell = 0;
    double dry = 0, green = 0;
};

// One last sip. Left to right, the flat, the long and the round one.
struct LastSip {
    enum Phase : uint8_t { kAway, kWaiting, kKneel, kChoose, kLeave, kWake, kSeen, kPour } phase = kAway;
    static constexpr Point middle{830, 820}, knees{middle.x, middle.y - 9};
    static constexpr double place(int i) { return middle.x + 10 * (i - 1); }
    static constexpr int stream = 24, runs = 144, drops[] = {198, 231, 285}, wakes = 384;
    static constexpr int first_look = 288;  // the same 4.8 s for all three
    static constexpr int together(int who) { return who == 1 ? 336 : 120; }  // Tussock stands tall before its grass settles.
    static constexpr int gets_up(int who) { return first_look + together(who); }
    int8_t at = -1;  // nobody until the first tilt
    int ticks = 0, held = 0;
    double hand = middle.x;
    bool busy() const { return phase == kKneel || phase == kChoose || phase == kPour || phase == kWake; }
    bool given() const { return phase == kPour || phase == kWake || phase == kSeen; }
    void pose(Hero& hero) const;
};

struct State {
    LastSip sip;
    Land land;
    std::vector<uint8_t> seen;  // once per cell, even when water comes back
    bool kneels() const { return hero.sits || after_days.sits; }
    bool has_seen(double x, double y) const {
        const int i = land.at(x, y);
        return i >= 0 && static_cast<size_t>(i) < seen.size() && seen[static_cast<size_t>(i)] != 0;
    }
    double time = 0, clock = 0.12;
    int64_t steps() const { return std::llround(time * 60); }  // one clock for the feet and the grass
    Wind wind;
    Hero hero;
    bool waits_for_okka = false;  // only on first coming through the gap
    bool arrives = false;         // and until it is late there
    Bowl bowl;
    int passed = 0;  // how many the four have heard this evening
    double quiet = 0;  // seconds since the last one passed
    std::vector<Beast> wolves, sleepers;
    std::vector<Beast> old;      // none or one
    std::vector<Person> people;
    Dog dog;
    std::vector<Sheep> sheep;
    std::vector<Puff> puffs;
    std::vector<Shot> shots;
    std::vector<Gust> gusts;
    std::vector<Spark> sparks;
    std::vector<Growth> growth;
    std::vector<Leaf> leaves;
    std::vector<Ring> rings;
    enum Part : uint8_t { kJourney, kSix, kAgain, kTable, kTwelve, kGrown, kSwapped, kAutumn, kRiver } opening = kJourney;
    bool under_brim() const {
        return at_bench && ((opening == kAgain && hat.wearer == Hat::kTaper) || (hero.sits && (opening == kSwapped || autumn)));
    }
    struct Print {
        double when;
        Point foot;
        bool left;
    };
    std::vector<Print> prints;  // the steps Gran held when Taper looked
    bool broom = false, knife = false;
    bool at_bench = false;
    double skip = 0;  // how far the hold to skip has come
    bool has_stone = false, cup_broken = false;
    double together = 0;  // seconds with the wrap round both
    struct Gran {
        enum Pose { kAsleep, kSmells, kHears, kPeeks, kBare, kChases, kCreeps, kTree, kTogether } pose = kAsleep;
        double since = 0, dir = kPi;  // seconds in this pose, and where she turns
        double touch = -1;           // seconds since Taper began to lay her hand on her shoulder, or -1
        double let_go = -1;          // seconds since she took it away, or -1
        double phase = 0, frozen = 0;  // left foot touches at 0, right at 0.5. Seconds since she stopped.
        bool looks_back = false;     // Taper looks over her shoulder
    } gran;
    struct Hat {
        enum Wearer { kGran, kTaper, kNobody } wearer = kGran;
        Point at;
        bool lifted = false;  // Taper looks back under the brim
        double height = 0, rolled = 0;  // pixels above the ground and along it
    } hat;
    std::vector<Noise> heard, ripples;  // in this step
    std::vector<Event> events;
    std::vector<Smoke> smoke;
    std::vector<Ember> embers;
    std::vector<int> burning;
    std::vector<float> fire, ash;       // of every cell
    std::vector<uint8_t> tag;           // 1: the wind was put on that fire, 2: the root, 4: still smoking
    double spread = 0;
    size_t sweep_at = 0;
    bool awake = false;          // the heath
    double wake = 0;             // and the days since then, up to kLongAgo (coming.h)
    double clouds = 0.3, rain = 0, wet = 0;  // from 0 to 1: how much of the sky they cover, how hard it rains, and how wet all is by now
    double pours = 0;            // seconds that the first rain goes on after the water has come
    int garden = 0;              // how much grows around the stone
    bool have[kPieces] = {};
    int8_t on[kPieces] = {kOnNothing, kOnNothing};  // the skill that has it
    Near near;
    double hold = 0;
    Panel panel;
    Cut cut;
    Text saying, caption;
    Talk talk;
    int8_t talked[Talk::kMany] = {};  // so many steps of each are over
    Jar jar;
    Away after_days;
    double stool = 0;            // how far Okka has pushed it, from 0 to 1,
    Point stool_at;              // and where it stands after that (Rules::stool_place)
    int hint = kOnNothing;       // the skill whose button is shown
    double hint_t = 0;
    struct FirstSigns {
        // Waiting below zero, seconds left above zero, finished at zero.
        static constexpr double kLasts = 4;
        double run = -1, dodge = -1;
    } signs;
    double dead = 0, dark = 0;
    double hour = 0;             // at home, from 0 to 24. 0: `dark` says how late it is
    static constexpr double kGetsUp = 2.2;  // the length of her movement at the step
    Indoors indoors;             // how far she is in her house
    double gate = 1;             // of the yard, from 0, shut, to 1
    Tea tea;                     // what stands on her table
    bool in_bed = false;         // Taper lies in her own one, with her head at its left end
    Bucket bucket;               // on the path in the yard
    bool basket = false;         // Taper carries that for the beans in front of her, in both arms.
    bool basket_stands = false;  // Or else it stands on the ground at `basket_at`, if it is there at all.
    Point basket_at;
    double wrap = 0;             // how far she has opened her arms
    int at_hand = 0;             // Her hand lies on Taper's arm: 1 with Taper to her right, -1 to her left.
    struct Story {
        enum Phase : uint8_t { kComes, kAround, kAgain, kLeaves, kAfter } phase = kComes;
        double held = 0;        // seconds fully open
        int at = 0;
        double t = 0;
        uint32_t told = 0;       // a bit for each line that comes once
    } story;
    std::vector<std::string> told;
    bool autumn = false, hearth_lit = false, over = false;
    double over_t = 0;
    std::vector<Swept> swept;
    std::vector<Place> places;
    Point rest{60, 620};
    double wakes_old = 0;
    Notes notes;
};

}  // namespace reclaim
