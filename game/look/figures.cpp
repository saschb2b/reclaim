#include "game/look/figures.h"
#include "game/look/heap.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace reclaim {

using namespace beyond;

namespace {

constexpr const char* kNames[] = {"wolf", "mud", "old", "dog", "sheep", "bed", "her", "okka", "fenna", "tjark", "jelle", "small", "young", "hats", "held"};
constexpr int kFirstNumber = 1000;  // of a stand. The hero has 1.

double degrees_of(double dir) { return 90 - dir * 180 / kPi; }

ThingType make_type(bool is_danger) {
    ThingType type;
    type.casts = type.sorted = true;
    type.stays = is_danger;  // The hero cannot help looking at those.
    return type;
}

// One pose on its way into another
void mix(const HeroPose& from, HeroPose& to, float part) {
    if (from.bones.size() != to.bones.size()) return;
    for (size_t i = 0; i < to.bones.size(); i++) {
        const HeroPose::Bone& a = from.bones[i];
        HeroPose::Bone& b = to.bones[i];
        b.turn = between(a.turn, b.turn, part);
        for (int k = 0; k < 3; k++) b.at[k] = a.at[k] + (b.at[k] - a.at[k]) * part;
        b.size = a.size + (b.size - a.size) * part;
    }
}

// One bone more, turned the way `over` says as its body sees it, wherever the bones before it have it
void turn_bone(const HeroBody& body, int bone, const Quaternion& more, HeroPose& pose) {
    if (bone < 0) return;
    Quaternion over;
    for (int i = body.bones[static_cast<size_t>(bone)].parent; i >= 0; i = body.bones[static_cast<size_t>(i)].parent) over = pose.bones[static_cast<size_t>(i)].turn * over;
    Quaternion& own = pose.bones[static_cast<size_t>(bone)].turn;
    own = back(over) * more * over * own;
}

// So many degrees around the axis that goes to its left (its tip goes down), up (to its left) or ahead (over to its left)
Quaternion turned_by(double down, double left = 0, double over = 0) {
    const double most = std::sqrt(down * down + left * left + over * over), half = most * kPi / 360, part = most > 1e-6 ? std::sin(half) / most : 0;
    return {static_cast<float>(down * part), static_cast<float>(left * part), static_cast<float>(over * part), static_cast<float>(std::cos(half))};
}

// Turned round to its left or down, and the chest goes a part of the way with it.
void turn_head(const HeroBody& body, double degrees, HeroPose& pose, bool down = false) {
    constexpr double kChest = 0.25;
    for (const auto& [name, share] : {std::pair{"chest", kChest}, std::pair{"head", 1 - kChest}}) {
        if (body.bone(name) < 0) return;
        turn_bone(body, body.bone(name), down ? turned_by(degrees * share) : turned_by(0, degrees * share), pose);
    }
}

constexpr double kLands = .7;  // seconds until the hand lies on the shoulder: touches in young_moves.py and yields in her_moves.py
constexpr size_t kAround = 10;  // bones of the pack in each of its rings

// No two pieces of the ground are alike. One is longer, one is higher, and each has its own edge. All of its bones hang on the first one, ring above ring (hollow.py).
void shape(int number, HeroPose& pose) {
    const float wide = static_cast<float>(0.90 + 0.18 * hash(number, 71)), high = static_cast<float>(0.88 + 0.22 * hash(number, 72)), along = static_cast<float>(0.90 + 0.18 * hash(number, 73));
    for (size_t i = 1; i < pose.bones.size(); i++) {
        const float own = static_cast<float>(0.92 + 0.16 * hash(number, static_cast<int>((i - 1) % kAround), 74));
        float* const at = pose.bones[i].at;
        at[0] *= wide * own, at[1] *= high, at[2] *= along * own;
    }
}

// On a slope its rim lies on the ground all the way round, and what is above that leans with it. `less`: so much less in each ring
void lay(const Land& land, double x, double y, double turned, HeroPose& pose, double less = 0.2) {
    constexpr size_t kRings = 4;
    constexpr double kMost = 9;
    const double a = turned * kPi / 180, own = land.height_at(x, y);
    for (size_t i = 1; i < pose.bones.size() && i <= kAround * kRings; i++) {
        float* const at = pose.bones[i].at;
        const double left = static_cast<double>(at[0]), ahead = static_cast<double>(at[2]), ring = static_cast<double>((i - 1) / kAround);
        const double there = land.height_at(x + std::sin(a) * ahead + std::cos(a) * left, y + std::cos(a) * ahead - std::sin(a) * left);
        at[1] += static_cast<float>(clamp(there - own, -kMost, kMost) * (1 - less * ring));
    }
}

struct Note {
    double from, to, loud;
};
struct Calling {
    Note notes[4];
    double opens, up, over, high;  // its beak, and its head: back and to one side, in degrees, and how far its neck stretches
    bool stays;                    // It holds its head like that until the end, or it nods with each note.
};
constexpr Calling kCallings[SmallOne::kCalls] = {
    {{{0, .10, .7}, {.15, .26, .9}, {.32, .64, 1}}, 32, 22, 0, .20, false},
    {{{0, .075, .6}, {.15, .40, 1}}, 26, 15, 16, .35, true},
    {{{0, .09, .9}, {.15, .48, 1}}, 38, 13, 0, 1.0, true},
    {{{0, .10, .8}, {.19, .29, 1}, {.37, .47, .7}, {.60, .73, .45}}, 12, 4, 0, .0, false},
    {{{0, .35, 1}}, 0, 7, 0, .10, true},  // It has somebody's grass in its beak.
};
constexpr bool end_with_its_voice() {
    for (int i = 0; i < SmallOne::kCalls; i++) {
        double last = 0;
        for (const Note& note : kCallings[i].notes) last = note.to > last ? note.to : last;
        if (last < SmallOne::kCallLasts[i] - 1e-6 || last > SmallOne::kCallLasts[i] + 1e-6) return false;
    }
    return true;
}
static_assert(end_with_its_voice(), "The beak and the voice need the same notes (sound/plover.cpp).");

// The small one calls. Its beak opens and its throat swells with each note, and its head says what kind of a call that is: up when something is wrong, low and busy when all is well.
// `since`: seconds since it began. The notes are those of its voice (sound/plover.cpp).
void calls(const HeroBody& body, SmallOne::Call call, double since, HeroPose& pose) {
    constexpr double kOpens = 0.035, kShuts = 0.07, kRises = 0.10, kSinks = 0.35, kSwells = 0.16;
    const double lasts = SmallOne::kCallLasts[call];
    if (since < 0 || since > lasts + kSinks) return;
    const Calling& way = kCallings[call];
    double loud = 0;
    for (const Note& note : way.notes)
        if (note.loud > 0) loud = std::max(loud, note.loud * smooth(note.from, note.from + kOpens, since) * (1 - smooth(note.to - kShuts, note.to + kShuts / 2, since)));
    const double held = smooth(0, kRises, since) * (1 - smooth(lasts, lasts + kSinks, since)), part = way.stays ? held : held * (0.35 + 0.65 * loud);
    const int head = body.bone("head"), jaw = body.bone("jaw"), throat = body.bone("throat");
    if (head < 0 || jaw < 0 || throat < 0) return;
    turn_bone(body, head, turned_by(-way.up * part, 0, way.over * held), pose);
    pose.bones[static_cast<size_t>(head)].at[1] += static_cast<float>(way.high * part);
    Quaternion& beak = pose.bones[static_cast<size_t>(jaw)].turn;
    beak = beak * turned_by(way.opens * loud);
    float* const at = pose.bones[static_cast<size_t>(throat)].at;
    at[1] -= static_cast<float>(0.4 * kSwells * loud), at[2] += static_cast<float>(kSwells * loud);
}

// How much water there is in it, how far its shoot hangs, and where the wind takes the loose ends of its down: its movements are all made with a full hollow and without wind (chick.py).
// `left`, `ahead`: how hard the wind blows that way of its own
// `turned`: where it faces, in degrees
void fill(const HeroBody& body, double water, double turned, double left, double ahead, HeroPose& pose) {
    constexpr float kDeep = 0.14f, kAheadOfIt = 0.17f;  // from the brim of the hollow to where the last drop is, for it is flat, and how far the hollow leans ahead
    constexpr double kDry = 0.05, kFresh = 0.4, kHangs = 50, kLeavesHang = 30;  // half of the degrees, as a quaternion wants them
    constexpr double kTakes = 0.75, kLiftsIt = 0.18;
    const auto bone = [&](const char* name) { return &pose.bones[static_cast<size_t>(std::max(body.bone(name), 0))]; };
    const auto less = static_cast<float>(1 - water);
    HeroPose::Bone* const in_it = bone("water");
    in_it->at[1] -= kDeep * less, in_it->at[2] -= kDeep * kAheadOfIt * less, in_it->size = water < 0.02 ? 0.0f : 1.0f;
    // The small waves lie level in the picture, so they go round in the hollow while the head turns. What goes up in the picture is this way from it, in its own.
    HeroPose::Bone* const sky = bone("sky");
    sky->size = in_it->size;
    constexpr double kUp = 0.559, kNorth = 0.829;
    Quaternion way{static_cast<float>(kNorth * std::sin(turned * kPi / 180)), static_cast<float>(kUp), static_cast<float>(-kNorth * std::cos(turned * kPi / 180)), 0}, all;
    for (int i = body.bone("water"); i >= 0; i = body.bones[static_cast<size_t>(i)].parent) all = pose.bones[static_cast<size_t>(i)].turn * all;
    way = back(all) * way * all;
    const double round = std::atan2(-way.x, -way.z) / 2;
    sky->turn = {0, static_cast<float>(std::sin(round)), 0, static_cast<float>(std::cos(round))};
    const double hangs = 1 - smooth(kDry, kFresh, water);
    for (const auto& [name, most] : {std::pair{"shoot", kHangs}, std::pair{"leaves", kLeavesHang}}) {
        const double a = -most * hangs * kPi / 180;
        Quaternion& own = bone(name)->turn;
        own = own * Quaternion{0, 0, static_cast<float>(std::sin(a)), static_cast<float>(std::cos(a))};
    }
    for (const char* const name : {"coat", "crest"}) {
        float* const at = bone(name)->at;
        at[0] += static_cast<float>(kTakes * left), at[1] += static_cast<float>(kLiftsIt * std::hypot(left, ahead)), at[2] += static_cast<float>(kTakes * ahead);
    }
}

}  // namespace

void Figures::open(int rows) {
    static_assert(std::size(kNames) == kKinds);
    for (size_t i = 0; i < kKinds; i++) kinds_[i].open(graphics_, kNames[i], rows);
    if (const LivingKind& kind = kinds_[kBed]; kind.is_there()) {
        constexpr float kPresses = 12;
        bed_ = {&kind, {}, 0, 1, 0, kPresses, 0, 0, true};
    }
}

void Figures::close() {
    bed_ = {};
    all_.clear();
    for (LivingKind& kind : kinds_) kind.close(graphics_);
}

Figures::One& Figures::find(Kind kind, int number) {
    for (One& one : all_) {
        if (one.kind == kind && one.number == number) return one;
    }
    One& one = all_.emplace_back();
    one.kind = kind, one.number = number;
    return one;
}

// --- What the rules have them do -------------------------------------------------------------------------------------------

// Asleep it is a piece of the ground, and beaten it is pieces of it. Between that and everything else it has to get up, and only then it has its line.
Figures::Shown Figures::shown_of_pack(One& one, const Beast& beast, const Rules& state) const {
    constexpr double kFalls = 1.1, kSettles = 2.4, kRises = 1.5, kHurries = 0.9, kGathers = 2.6, kLifts = 0.55, kLeaps = 7, kBites = 0.75, kPresses = 16, kFallen = 9, kLongPresses = 19, kLongAhead = 6;
    constexpr double kLifted = 0.24;  // so far through getting up its lid is open already (hollow.py)
    Shown shown;
    shown.turned = degrees_of(beast.dir);
    shown.up = beast.z;
    shown.half = 15, shown.deep = 11, shown.presses = kPresses;  // All of its rim lies on the ground, and it is dark below that.
    const bool goes = one.pace > 4;
    const auto is = [&](const char* name, double over = 0.16) { shown.name = name, shown.over = over; };
    const auto once = [&](const char* name, double lasts, double part, double over = 0.05) { shown.name = name, shown.lasts = lasts, shown.part = std::clamp(part, 0.0, 1.0), shown.over = over; };
    // Its mouth comes to her and not its back over her, or one would not see her when it bites.
    const auto stays_off = [&] {
        constexpr double kMouth = 23, kMost = 12;
        const double x = state.hero.x - beast.x, y = state.hero.y - beast.y;
        return x * std::cos(beast.dir) + y * std::sin(beast.dir) < 0 ? 0 : clamp(kMouth - std::hypot(x, y), 0.0, kMost);
    };
    // There is no hollow any more: nothing is dark below it, and the meadow stands up again at its edge.
    const auto becomes_land = [&](double much) { shown.deep *= 1 - much, shown.presses = kPresses + (kFallen - kPresses) * much; };
    if (beast.state == Beast::kBeaten || beast.under) {  // It stays where it fell.
        if (one.lies != One::kInPieces) one.lies = One::kInPieces, one.fell_x = one.is_known ? one.x : beast.x, one.fell_y = one.is_known ? one.y : beast.y, one.in_state = 0;
        if (one.blow.how == Blow::kLast) {  // It comes apart in its own time (struck.h).
            is("lies", 0);
            shown.turned = one.held_turned, shown.half = 13;
            shown.line = 1 - smooth(0, 0.3, one.blow.after());
            becomes_land(smooth(0.1, 0.6, one.blow.after()));
            return shown;
        }
        if (one.in_state < kFalls) once("falls", kFalls, one.in_state / kFalls, 0.08);
        else is("lies", 0);
        shown.turned = one.is_known ? one.living.turned : shown.turned;
        shown.line = 1 - smooth(0.1, 0.8, one.in_state);
        shown.half = 13;
        becomes_land(smooth(0.5, 1, one.in_state));
        return shown;
    }
    shown.is_danger = beast.state != Beast::kSleep;
    if (beast.hunts()) shown.back = stays_off();
    if (beast.state == Beast::kSleep) {
        if (one.lies != One::kAsleep && one.is_known && one.in_state < kSettles) {
            once("gets_up", kSettles, 1 - one.in_state / kSettles, 0.4);
            shown.line = 1 - smooth(0.5, 1, one.in_state / kSettles), shown.presses = kPresses * shown.line;
            return shown;
        }
        one.lies = One::kAsleep;
        is("sleeps", 0.3);
        shown.line = 0, shown.half = 11, shown.deep = 0, shown.presses = 0;
        if (snorer && one.number == snorer->number) {  // One sees the breath that one hears, and the grass before it bows while it lets that go (hollow.py).
            constexpr double kReaches = 18;
            once("snores", Snorer::kLasts, snorer->part, 1.2);
            shown.blows = smooth(0.42, 0.47, shown.part) * (1 - smooth(0.6, 0.8, shown.part));
            shown.presses = 2 * shown.blows, shown.ahead = kReaches;
        }
        return shown;
    }
    if (one.lies == One::kAsleep && beast.state == Beast::kAlert && !goes && one.in_state < kLifts) {  // First only its lid comes up out of the grass, and there is something dark below it.
        once("lifts", 3.2, one.in_state / 3.2, 0.1);
        shown.line = 0.5 * smooth(0, kLifts, one.in_state), shown.half = 11, shown.deep = 0, shown.presses = 0;
        return shown;
    }
    if (one.lies != One::kUp) one.rose = 0, one.hurries = one.lies == One::kAsleep && (goes || beast.hunts() || beast.state == Beast::kAlert), one.begins = std::strcmp(one.shown.name, "lifts") == 0 ? kLifted : 0;
    const bool gathers = one.lies == One::kInPieces || (one.rose > 0 && std::strcmp(one.shown.name, "gathers") == 0);
    one.lies = One::kUp;
    if (const double lasts = gathers ? kGathers : one.hurries ? kHurries : kRises; one.rose < lasts) {
        once(gathers ? "gathers" : "gets_up", lasts, one.begins + (1 - one.begins) * one.rose / lasts, 0.1);
        shown.line = std::max(smooth(0.2, 0.8, shown.part), one.hurries ? 0.5 : 0.0);
        if (!gathers) shown.presses = kPresses * smooth(0, 0.6, shown.part);
        return shown;
    }
    switch (beast.state) {
    case Beast::kRest:
        if (goes) is("walks", 0.35);
        else is(beast.drinks ? "drinks" : "rests", 0.6);
        break;
    case Beast::kGuard: is(goes ? "walks" : standing(beast, state.bowl), 0.35); break;
    case Beast::kAlert:  // What it has noticed: tall into the wind, stretched out after somebody, or bent down to the ground
        is(goes ? "stalks" : beast.sign == Beast::kSeen ? "watches" : beast.sign == Beast::kHeard ? "hears" : "listens", 0.3);
        if (std::strcmp(shown.name, "listens") == 0) shown.presses = kLongPresses, shown.ahead = kLongAhead;
        break;
    case Beast::kListen: once("seeks", 3.75, beast.t / 3.75, 0.2); break;
    case Beast::kChase:
    case Beast::kBank: is(one.pace > 70 ? "runs" : goes ? "stalks" : "waits", 0.25); break;
    case Beast::kCrouch: once("crouches", 0.42, beast.t / 0.42, 0.1); break;
    case Beast::kLeap:
        once("leaps", 0.26, beast.t / 0.26, 0.03), shown.up = kLeaps * std::sin(3.14159 * shown.part);
        if (beast.bit) once("bites", kBites, one.bites / kBites, 0.02), shown.up = 0;
        break;
    case Beast::kPant:
        once("pants", 0.7, beast.t / 0.7);
        if (beast.bit) once("bites", kBites, one.bites / kBites, 0.02);
        break;
    case Beast::kFlee: is("flees", 0.15); break;
    case Beast::kWary: is(goes ? "walks" : "keeps_away", 0.4); break;
    default: is(goes ? "walks" : "stands", 0.35); break;
    }
    return shown;
}

Figures::Shown Figures::shown_of(One& one, const Beast& beast, const Rules& state) const {
    Shown shown;
    shown.turned = degrees_of(beast.dir);
    shown.up = beast.z;
    shown.is_there = !beast.under;
    shown.is_danger = beast.state != Beast::kSleep;
    const auto is = [&](const char* name, double over = 0.16) { shown.name = name, shown.over = over; };
    const auto once = [&](const char* name, double lasts, double over = 0.05) { shown.name = name, shown.lasts = lasts, shown.part = beast.t / lasts, shown.over = over; };
    if (beast.kind == Beast::kWolf) return shown_of_pack(one, beast, state);
    const bool is_old = beast.kind == Beast::kOld;
    constexpr double kMudSunk = 5.2, kOldSunk = 26;  // So deep they lie in the water while only a back is seen.
    shown.half = is_old ? 30 : 8;
    const double water = state.depth_at(beast.x, beast.y);
    switch (beast.state) {
    case Beast::kUnder:
        is("swims");
        shown.is_there = beast.has_aim && beast.fresh < (is_old ? 4 : 2.6) && water > 0.1;  // A bulge that comes closer
        shown.sunk = is_old ? kOldSunk : kMudSunk;
        break;
    case Beast::kRise: once("rises", 0.55), shown.is_there = true, shown.sunk = 4; break;
    case Beast::kBulge: is("swims"), shown.is_there = true, shown.sunk = kOldSunk - 12 * std::min(beast.t / 0.7, 1.0); break;
    case Beast::kLeap: once("leaps", 0.36); break;
    case Beast::kJump: once("jumps", 0.6); break;
    case Beast::kStuck: is(is_old ? "lies" : "stuck", 0.1); break;
    case Beast::kBack: is("crawls"); break;
    case Beast::kDigs: once("digs", 1.2, 0.1); break;
    case Beast::kMouth: once("gapes", 1, 0.1); break;
    case Beast::kHome: is(beast.z > 0 ? "jumps" : "lies", 0.1); break;
    case Beast::kTired: is(beast.z > 0 ? "jumps" : "tired", 0.2); break;
    default: shown.is_there = false; break;  // The old one at rest is a part of the land.
    }
    return shown;
}

// Her eyes belong to Taper as soon as Taper is near, and to the smoke when nobody is. Whoever stands still beside her gets a hand on the arm, and at the fire a place under her wrap.
Figures::Shown Figures::shown_of_her(One& one, const Person& her, const Rules& state) const {
    constexpr double kNear = 95, kWaits = 0.7, kOpens = 1.3;  // pixels, and seconds
    constexpr double kNeck = 52;
    Shown shown;
    shown.is_there = !her.inside || state.indoors.much > 0;
    shown.half = 6;
    shown.turned = degrees_of(her.dir), shown.over = 0.35;
    const double across = state.hero.x - her.x, down = state.hero.y - her.y, far = std::hypot(across, down), there = degrees_of(std::atan2(down, across));
    const bool at_step = std::hypot(kHouse.step.x - her.x, kHouse.step.y - her.y) < 26;
    if (one.pace > 4) {
        shown.name = "walks", shown.over = 0.2;
        return shown;
    }
    if (at_step && (state.story.at >= 4 && state.story.at <= 6)) {
        shown.name = "listens", shown.over = 0.9;
        shown.turned = -90;  // The step is to the west of her.
        return shown;
    }
    if (state.story.at == 7 && state.story.phase == State::Story::kComes && state.story.t < State::kGetsUp) {
        shown.name = "gets_up", shown.lasts = State::kGetsUp, shown.part = state.story.t / State::kGetsUp;
        shown.turned = -90, shown.over = 0.25;
        return shown;
    }
    if (state.hearth_lit) {
        if (state.wrap > 0) {
            // Keep the last turn as she closes. Taper can already be on the way out.
            shown.is_around = true;
            if (state.wrap < 1) shown.name = "opens", shown.lasts = kOpens, shown.part = state.wrap, shown.over = 0.25;
            else shown.name = "holds", shown.over = 0.3;
        } else if (state.hero.still < kWaits) {
            shown.name = "watches", shown.turned = degrees_of(state.wind.a), shown.over = 0.6;
        } else shown.name = "stands";
        return shown;
    }
    if (state.at_hand) {  // Both ways one sees her face.
        shown.name = state.at_hand > 0 ? "at_right" : "at_left", shown.over = 0.6;
        shown.turned = state.at_hand > 0 ? -4 : 18;
        return shown;
    }
    if (far > kNear) {
        shown.name = "watches", shown.turned = degrees_of(state.wind.a), shown.over = 0.6;
        return shown;
    }
    shown.name = "stands";
    const double aside = std::remainder(there - shown.turned, 360.0);
    if (std::fabs(aside) > kNeck) shown.turned = there - std::copysign(kNeck * 0.6, aside);  // Her neck is old. She turns all of herself.
    shown.looks = std::remainder(there - shown.turned, 360.0);
    return shown;
}

// She has her back to the gate and the hat over her eyes. What she knows of Taper one sees by that hat.
Figures::Shown Figures::shown_of_gran(One& one, const Person& her, const Rules& state) const {
    using Gran = State::Gran;
    constexpr double kDrops = 1.1, kSmells = 1.8, kLaughs = 1.6;  // seconds, as her_moves.py has them
    constexpr double kTurned = 34, kPeeks = 110, kNeck = 70;       // degrees: as far as she turns in these movements, and as far as she can
    const Gran& gran = state.gran;
    const auto was = [&](const char* name) { return std::strcmp(one.shown.name, name) == 0; };
    const auto once = [](Shown& shown, const char* name, double lasts, double t) { shown.name = name, shown.lasts = lasts, shown.part = std::min(t / lasts, 1.0); };
    Shown shown;
    shown.turned = degrees_of(her.dir), shown.half = 6, shown.over = 0.3;
    const double aside = std::remainder(degrees_of(gran.dir) - shown.turned, 360.0);  // to her left
    if (!her.seat) {
        const bool has_hat = state.hat.wearer == State::Hat::kGran;
        shown.name = one.pace > 4 ? (has_hat ? "walks_in_hat" : "chases") : has_hat ? "stands_in_hat" : "stands", shown.over = 0.2;
        const double to_her = std::remainder(degrees_of(std::atan2(state.hero.y - her.y, state.hero.x - her.x)) - shown.turned, 360.0);
        if (one.pace <= 4) shown.looks = clamp(to_her, -kNeck, kNeck);
        return shown;
    }
    if (gran.let_go >= 0 && gran.let_go < kLaughs) return once(shown, "touched", kLaughs, gran.let_go), shown;
    if (gran.touch >= 0 && gran.let_go < 0) {  // both of them by the same clock, or the hand misses the shoulder
        if (gran.touch < kLands) once(shown, "yields", kLands, gran.touch), shown.over = 0.1;
        else shown.name = "yielded", shown.over = 0.1;
        return shown;
    }
    switch (gran.pose) {
    case Gran::kAsleep:
        if (gran.since < kDrops && (was("peeks") || was("drops"))) once(shown, "drops", kDrops, gran.since), shown.over = 0.1;
        else shown.name = "dozes", shown.over = 0.6;
        break;
    case Gran::kSmells: once(shown, "smells", kSmells, gran.since); break;
    case Gran::kHears:
        shown.name = aside > 0 ? "hears_left" : "hears_right", shown.over = 0.22;
        shown.looks = clamp(aside, -kNeck, kNeck) - std::copysign(kTurned, aside);
        break;
    case Gran::kPeeks: {  // over her left shoulder, always: so one sees her face
        const double left = aside < -90 ? aside + 360 : aside;
        shown.name = "peeks", shown.over = 0.35, shown.looks = clamp(left - kPeeks, -60, 30);
        break;
    }
    case Gran::kBare: {
        const double there = std::remainder(degrees_of(std::atan2(state.hat.at.y - her.y, state.hat.at.x - her.x)) - shown.turned, 360.0);
        shown.name = "bare", shown.over = 0.25, shown.looks = clamp(there, -kNeck, kNeck);
        break;
    }
    case Gran::kChases:
    case Gran::kCreeps:
    case Gran::kTree:
    case Gran::kTogether: shown.name = "stands"; break;  // Nobody does that on a bench.
    }
    return shown;
}

// Her legs are short: she hops when she creeps, and what is a walk for Taper is half a run for her.
Figures::Shown Figures::shown_of(One& one, const Hero& young, const Rules& state) const {
    constexpr double kCreeps = 64, kWalks = 120, kLetsGo = .9;  // pixels in a second: up to half a push she creeps
    Shown shown;
    shown.is_there = young.young;
    shown.turned = degrees_of(young.dir), shown.half = 4, shown.over = 0.12;
    const bool goes = young.moves && one.pace > 3, is_under = state.at_bench && state.hat.wearer == State::Hat::kTaper;
    if (is_under) shown.name = goes ? "hat_walks" : "hat_stands", shown.over = 0.25;
    else if (state.gran.touch >= 0) {
        const double let_go = state.gran.let_go;
        if (let_go >= kLetsGo) shown.name = "cheers";
        else if (let_go >= 0) shown.name = "lets_go", shown.lasts = kLetsGo, shown.part = let_go / kLetsGo;
        else if (state.gran.touch < kLands) shown.name = "touches", shown.lasts = kLands, shown.part = state.gran.touch / kLands;
        else shown.name = "rests";
    } else if (state.basket) shown.name = goes ? "carries" : "holds", shown.over = 0.3;
    else if (!goes) shown.name = "stands", shown.over = 0.25;
    else if (state.gran.looks_back) shown.name = "looks_back", shown.over = 0.18;
    else shown.name = one.pace < kCreeps ? "creeps" : one.pace < kWalks ? "walks" : "runs";
    return shown;
}

Figures::Shown Figures::shown_of(One&, const State::Hat& hat) const {
    Shown shown;
    shown.is_there = hat.wearer == State::Hat::kNobody;
    shown.half = 5, shown.up = hat.height;
    shown.name = hat.height > 1 || hat.rolled > 0 ? "flies" : "lies";
    return shown;
}

Figures::Shown Figures::shown_of(One& one, const Person& person, const Rules& state) const {
    if (person.kind == Person::kHer) return state.at_bench ? shown_of_gran(one, person, state) : shown_of_her(one, person, state);
    Shown shown;
    shown.turned = degrees_of(person.dir);
    shown.is_there = !person.inside;
    shown.half = 6;
    const bool sits = (person.seat && (state.is_home() || Rules::to_wood({person.x, person.y}) < 6)) || (person.kind == Person::kJelle && (!state.awake || (state.wake < 0.3 && person.long_way <= 0)));  // He sits at a wheel that does not turn, until he hears the water.
    shown.name = one.pace > 4 ? "walks" : sits ? "sits" : "stands", shown.over = sits ? 0.35 : 0.2;
    if (person.seat && one.pace <= 4 && !state.is_home()) {  // On a log one turns the head to somebody, and not oneself. It has two sides.
        if (sits && person.kind != Person::kOkka) shown.up = 3.6;  // The others are still made to sit on the ground.
        double sits_to = person.by_book() ? 0 : degrees_of(std::atan2(kFire.y - person.y, kFire.x - person.x));
        if (std::fabs(std::remainder(shown.turned - sits_to, 360.0)) > 110) sits_to += 180;
        shown.looks = clamp(std::remainder(shown.turned - sits_to, 360.0), -50, 50), shown.turned = sits_to;
    }
    // What they do in a talk (Talk::Step). Movements of their own for the knuckle on the lid, the foot at the stool and the hand on the sleeve can go here.
    if (state.talk.on() && &person == &state.people[static_cast<size_t>(state.talk.who)]) {
        using Step = Talk::Step;
        const auto now = state.talk.now()->kind;
        if (now == Step::kKnocks || now == Step::kPushes) shown.nods = 26;
        if (now == Step::kBeats) shown.nods = 22, shown.looks = 34;  // at the sleeve
        if (state.talk.looks() == Step::kLooksAtHat) shown.nods = -10;
        if (now == Step::kKnocks && state.jar.is_down) shown.looks = clamp(std::remainder(degrees_of(std::atan2(state.jar.at.y - person.y, state.jar.at.x - person.x)) - shown.turned, 360.0), -52, 52);
    }
    return shown;
}

Figures::Shown Figures::shown_of(One& one, const Dog& dog) const {
    Shown shown;
    shown.turned = degrees_of(dog.dir);
    shown.is_there = dog.there;
    shown.half = 5;
    if (one.pace > 4) shown.name = one.pace > 70 ? "runs" : "walks";
    else if (dog.state == Dog::kLies) shown.name = std::fmod(dog.t, 11) > 8.6 ? "lifts" : "sleeps", shown.over = 0.4;
    return shown;
}

Figures::Shown Figures::shown_of(One& one, const Sheep& sheep, const Rules& state) const {
    Shown shown;
    const bool goes = one.pace > 2;
    shown.turned = degrees_of(goes ? sheep.dir : state.wind.a + 0.5 * (hash(sheep.look, 3) - 0.5));  // All of them stand with their backs to the wind.
    shown.half = 6;
    shown.name = goes ? "walks" : std::fmod(time_ / 9 + hash(sheep.look, 5), 1) < 0.6 ? "grazes" : "stands", shown.over = 0.4;
    return shown;
}

double Figures::earth_on(const SmallOne& small, int third) {
    constexpr double kFalls[] = {0.655, 0.32, 0.69}, kTakes = 0.015;  // as it moves (chick.py)
    if (small.does == SmallOne::kLies) return 1;
    const double part = small.t / SmallOne::kWaking, falls = kFalls[third];
    return small.does == SmallOne::kWakes ? 1 - smooth(falls, falls + kTakes, part) : 0;
}

// What it says is where it stands, where it looks, and what it does with its water.
Figures::Shown Figures::shown_of(One& one, const SmallOne& small, const Rules& state) const {
    constexpr double kHigh = 9;
    Shown shown;
    shown.is_there = small.is_there && small.up > 0;
    shown.turned = degrees_of(small.dir);
    shown.half = 4;
    shown.water = small.water;
    shown.call = small.call, shown.since_call = small.since_call;
    shown.buried = kHigh * (1 - smooth(0, 1, small.up));  // It comes up out of the ground.
    shown.line = smooth(0.4, 1, small.up);
    shown.presses = 8 * smooth(0, 0.3, small.up);  // It is so low that a tuft right before it hides half of it.
    constexpr double kHurries = 120, kCalms = 95, kHalts = 1.1;
    constexpr double kLump = 0.4;  // Its shadow is as dark as its line is wide, so a lump has a little of both.
    shown.over = 0.2;
    const auto was = [&](const char* name) { return std::strcmp(one.shown.name, name) == 0; };
    const auto is = [&](const char* name, double over = 0.2) { shown.name = name, shown.over = over; };
    const auto once = [&](const char* name, double lasts, double at, double over = 0.12) { shown.name = name, shown.lasts = lasts, shown.part = std::clamp(at / lasts, 0.0, 1.0), shown.over = over; };
    for (int i = 0; i < 3; i++) shown.earth[i] = earth_on(small, i);
    const double wind = small.blown(state);
    const double blows = smooth(0.05, 0.9, wind) * (0.8 + 0.2 * std::sin(time_ * 9.1) * std::sin(time_ * 5.3));
    shown.wind_x = blows * std::cos(state.wind.a), shown.wind_y = blows * std::sin(state.wind.a);
    const bool is_out = wind > (was("braces") ? 0.3 : 0.4);
    if (small.walks) is(is_out || one.pace > (was("runs") ? kCalms : kHurries) ? "runs" : "walks", 0.12);
    else if (small.does == SmallOne::kLies) is("lies", 0.8), shown.line = kLump;
    else if (small.does == SmallOne::kPulls && small.pulling() > 0) once("pulls", SmallOne::kPulling, std::fmod(small.pulling(), SmallOne::kPulling));
    else if (small.does == SmallOne::kWakes) {
        once("wakes", SmallOne::kWaking, small.t, 0);
        shown.line = kLump + (1 - kLump) * smooth(0.22, 0.31, shown.part), shown.cracks = smooth(0.16, 0.30, shown.part);
    } else if (small.does == SmallOne::kGives && small.giving() > 0) once("gives", SmallOne::kGiving, small.giving());
    else if (small.does == SmallOne::kWarns) is(small.t < SmallOne::kStares ? "stares" : "hides");
    else if (small.does == SmallOne::kShows) is("shows", 1.2);
    else if (small.does == SmallOne::kSleeps) is("sleeps", 1.2);
    else if (is_out) is("braces");
    else if (((was("walks") || was("runs")) && one.pace > 60) || (was("halts") && one.since < kHalts)) once("halts", kHalts, was("halts") ? one.since : 0, 0.08);
    else is(state.hero.still > 2 && state.hero.still < 7.5 ? "gazes" : "stands", 0.3);
    return shown;
}

// --- And how that looks ----------------------------------------------------------------------------------------------------

void Figures::show(One& one, const Body& body, const Shown& what, const Land& land, double seconds) {
    constexpr double kTurns = 620, kQuick = 1100;  // degrees in a second at most
    const LivingKind& kind = kinds_[one.kind];
    if (!kind.is_there()) return;
    const bool is_new = !one.is_known || (what.is_there && !one.shown.is_there), changes = is_new || std::strcmp(what.name, one.shown.name) != 0;
    if (changes) {
        one.before = one.now, one.since = 0;
        one.phase = is_new && what.lasts <= 0 ? hash(one.number, one.kind, 61) : 0;  // Nobody breathes at the same time as the others.
    }
    const bool is_struck = one.kind == kWolf && one.blow.is_on();
    double turned = is_struck ? one.held_turned : what.turned;  // One has to see from where it was hit, so it does not turn round.
    if (!is_new) {
        const double way = std::remainder(turned - one.living.turned, 360.0), most = (what.lasts > 0 ? kQuick : kTurns) * seconds, wish = way * std::min(1.0, seconds * 14);
        turned = one.living.turned + clamp(wish, -most, most);
    }
    one.since += seconds;
    one.shown = what, one.is_known = true;
    if (is_struck && one.blow.how == Blow::kLeaps) one.shown.up = one.blow.high();
    one.was_x = body.x, one.was_y = body.y;
    one.back += (what.back - one.back) * (is_new ? 1 : std::min(1.0, seconds * 30));
    const double facing = what.turned * kPi / 180;
    one.x = one.lies == One::kInPieces ? one.fell_x : body.x - one.back * std::sin(facing), one.y = one.lies == One::kInPieces ? one.fell_y : body.y - one.back * std::cos(facing);
    const HeroBody::Movement* const movement = kind.body.movement(what.name);
    if (!movement) return;
    if (what.lasts > 0) one.phase = std::min(what.part, 1.0);
    else if (movement->ahead > 0) one.phase = std::fmod(one.phase + one.pace * seconds / static_cast<double>(movement->ahead), 1);
    else one.phase = std::fmod(one.phase + seconds / static_cast<double>(movement->seconds) * (0.92 + 0.16 * hash(one.number, one.kind, 62)), 1);
    kind.body.pose(*movement, static_cast<float>(one.phase), one.now);
    one.looks += (what.looks - one.looks) * (is_new ? 1 : std::min(1.0, seconds * 5));
    one.nods += (what.nods - one.nods) * (is_new ? 1 : std::min(1.0, seconds * 5));
    if (std::fabs(one.looks) > 0.5) turn_head(kind.body, one.looks, one.now);
    if (std::fabs(one.nods) > 0.5) turn_head(kind.body, one.nods, one.now, true);
    if (one.kind == kWolf) shape(one.number, one.now), lay(land, one.x, one.y, turned, one.now);
    if (one.kind == kSmall) {
        calls(kind.body, what.call, what.since_call, one.now);
        const double a = turned * kPi / 180;
        fill(kind.body, what.water, turned, std::cos(a) * what.wind_x - std::sin(a) * what.wind_y, std::sin(a) * what.wind_x + std::cos(a) * what.wind_y, one.now);
    }
    if (!is_new && one.since < what.over) mix(one.before, one.now, static_cast<float>(smooth(0, what.over, one.since)));
    // The grass does not jump.
    const auto near = [&](float was, double wish) { return is_new ? static_cast<float>(wish) : was + static_cast<float>((wish - static_cast<double>(was)) * std::min(1.0, seconds * 12)); };
    const float presses = near(one.living.presses, what.presses), ahead = near(one.living.ahead, what.ahead);
    one.living = {&kind, one.now, turned, static_cast<float>(one.kind == kWolf ? 0.94 + 0.13 * hash(one.number, 63) : one.kind == kSheep ? 0.9 + 0.2 * hash(one.number, 64) : 1), static_cast<float>(what.line), presses < 0.05f ? 0 : presses, ahead, one.kind == kWolf ? one.number : 0, one.kind == kWolf || (one.kind == kSmall && what.line < 1)};  // Once it is out it is somebody, and has the light of Taper and not that of the ground.
    if (one.kind == kWolf && one.number == kSnorer) one.living.lain = one.living.line;  // It oversleeps, and one sees on which side.
    std::copy_n(what.earth, 3, one.living.earth), one.living.cracks = static_cast<float>(what.cracks);
    one.living.combs[0] = static_cast<float>(what.blows * std::sin(turned * kPi / 180)), one.living.combs[1] = static_cast<float>(what.blows * std::cos(turned * kPi / 180));
}

// What somebody holds goes where the hands are now, so it comes with them from one movement to the next (held.py has where a hand has it).
void Figures::hold(One& one, const Rules& state) const {
    one.living.holds = {};
    if (one.kind != kYoung || !state.basket || !one.living.kind) return;
    const HeroBody& body = one.living.kind->body;
    std::vector<float> rows;
    body.bend(one.living.pose, rows, {});
    const auto place = [&](const char* name) {
        const auto bone = static_cast<size_t>(std::max(body.bone(name), 0));
        const float *const row = &rows[12 * bone], *const at = body.bones[bone].at;
        const auto part = [&](size_t k) { return static_cast<double>(row[4 * k] * at[0] + row[4 * k + 1] * at[1] + row[4 * k + 2] * at[2] + row[4 * k + 3]); };
        return Vector{part(0), part(1), part(2)};
    };
    const Vector middle = (place("hand_l") + place("hand_r")) * 0.5 + Vector{0, 0.33, 1.81};  // from her wrists to the middle of the rim
    Living::Holds& holds = one.living.holds[0];
    holds.kind = &kinds_[kHeld], holds.part = kinds_[kHeld].body.bone("basket");
    holds.at[0] = static_cast<float>(middle.x), holds.at[1] = static_cast<float>(middle.y), holds.at[2] = static_cast<float>(middle.z);
}

// --- Struck ----------------------------------------------------------------------------------------------------------------

// Whether something has hit it in this step, and from where. What burns or sticks in a thorn has no side, and nothing is missing on it.
void Figures::feel(One& one, const Beast& beast, const Rules& state, double seconds) {
    constexpr double kSame = 3;
    one.blow.since = beast.hit_stop > 0 ? std::max(one.blow.holds - beast.hit_stop, 0.0) : std::max(one.blow.since, one.blow.holds) + seconds;
    if (beast.hp > one.hp && one.hp >= 0) one.gaps.clear(), one.blow = {};  // It has got up as a whole one.
    const auto hit = std::find_if(state.events.begin(), state.events.end(), [&](const Event& event) { return event.kind == Event::kHit && std::hypot(event.x - beast.x, event.y - beast.y) < kSame && std::hypot(event.to_x, event.to_y) > 0.5; });
    if (one.is_known && beast.hp < one.hp && hit != state.events.end()) {
        const Living& was = one.living;
        const Way away{hit->to_x, hit->to_y}, from = in_body({-away.x, -away.z}, was.turned);
        one.blow = {beast.hp <= 0 ? Blow::kLast : one.shown.up > 1 ? Blow::kLeaps : Blow::kStands, 0, beast.hit_stop, away, {one.speed_x, one.speed_y}, one.shown.up};
        one.held = one.now, one.held_turned = was.turned;
        if (one.gaps.size() < Living::kGaps) one.gaps.push_back(gap_at(was.kind->body, from, in_body({0, 1}, was.turned), one.gaps));
    }
    one.hp = beast.hp;
}

// What the blow makes of how it stands. In the first picture that is the strongest pose, and nothing goes over into it.
void Figures::answer(One& one, double seconds) {
    constexpr double kGoesOver = 0.3, kSettles = 0.6;
    const Blow& blow = one.blow;
    Living& living = one.living;
    living.gaps = one.gaps;
    const bool in_pieces = one.lies == One::kInPieces;
    if (in_pieces) {  // What fell in has filled them.
        const double open = 1 - (blow.how == Blow::kLast ? smooth(0.05, 0.35, blow.after()) : smooth(0.3, 0.9, one.in_state));
        for (Living::Gap& gap : living.gaps) gap.wide *= static_cast<float>(open);
    }
    if (blow.how == Blow::kLast && in_pieces) {
        HeroPose heap = living.pose;
        living.pose = one.held, one.heap = 1;
        const double stands = 1 - smooth(0, 0.6, blow.after() / 0.35);
        if (stands > 0) {
            Blow first = blow;
            first.since = std::min(blow.since, blow.holds);
            lean(first, living.turned, living.pose);
        }
        come_apart(blow, living.turned, heap, one.heap, living.pose);
    } else if (one.heap > 0) {
        HeroPose heap = living.pose;
        Blow whole = blow;
        whole.since = 9;
        one.heap = std::max(one.heap - seconds / kSettles, 0.0);
        come_apart(whole, living.turned, heap, one.heap, living.pose);
    } else if (blow.is_on()) {
        HeroPose goes_on = living.pose;
        living.pose = one.held;
        if (blow.after() > 0) mix(one.held, goes_on, static_cast<float>(smooth(0, kGoesOver, blow.after()))), living.pose = std::move(goes_on);
        lean(blow, living.turned, living.pose);
    } else return;
    const double much = 1 - smooth(0, blow.how == Blow::kLast ? 0.6 : 0.45, blow.after());
    living.combs[0] = static_cast<float>(blow.away.x * much), living.combs[1] = static_cast<float>(blow.away.z * much);
}

bool Figures::last_gap(int number, Vector& at) const {
    for (const One& one : all_) {
        if (one.kind != kWolf || one.number != number || one.gaps.empty() || !one.living.kind) continue;
        const Vector here = gap_in(one.living.kind->body, one.living.pose, one.gaps.back()) * static_cast<double>(one.living.size);
        const double a = one.living.turned * kPi / 180;
        at = {one.x + std::cos(a) * here.x + std::sin(a) * here.z, one.y - std::sin(a) * here.x + std::cos(a) * here.z, here.y + one.shown.up};
        return true;
    }
    return false;
}

// The ground around one that sleeps. When it wakes that cracks, and stays torn until it lies down again.
void Figures::lay_bed(One& one, const Beast& beast, const Land& land, double seconds) {
    constexpr double kOpens = 1.2, kCloses = 2, kGrows = 1.5, kCovers = 14, kCracked = 0.3;
    if (!bed_.kind || !one.is_known) return;
    if (beast.state == Beast::kSleep) {
        const bool is_new = !one.has_bed;
        if (is_new || std::hypot(one.x - one.bed_x, one.y - one.bed_y) > kCovers) {
            one.has_bed = true, one.torn = 0, one.bed = bed_;
            one.bed.size = is_new && one.lies == One::kAsleep ? 1.0f : 0.0f;
        }
        one.bed_x = one.x, one.bed_y = one.y, one.bed.turned = one.living.turned, one.bed.number = one.number;
        one.torn = std::max(one.torn - seconds / kCloses, 0.0), one.bed.size = std::min(one.bed.size + static_cast<float>(seconds / kGrows), 1.0f);
    } else if (!one.has_bed && beast.trip != Beast::kBed && !beast.under) {  // It has got up before anybody looked.
        const Point& slept = land.pack.beds[static_cast<size_t>(beast.k)];
        one.has_bed = true, one.torn = 1, one.bed = bed_, one.bed.size = 1;
        one.bed_x = slept.x, one.bed_y = slept.y, one.bed.turned = 360 * hash(one.number, 65), one.bed.number = one.number;
    } else one.torn = std::min(one.torn + seconds / kOpens, 1.0);
    if (!one.has_bed) return;
    const HeroBody::Movement* const opens = bed_.kind->body.movement("opens");
    if (!opens) return;
    bed_.kind->body.pose(*opens, static_cast<float>(one.torn), one.bed.pose);
    shape(one.number, one.bed.pose), lay(land, one.bed_x, one.bed_y, one.bed.turned, one.bed.pose, 0);  // All its rings lie on the ground.
    one.bed.presses = bed_.presses * static_cast<float>(smooth(0, kCracked, one.torn));
    // Its breath goes through the grass on the mound as well.
    const bool is_blown = one.lies == One::kAsleep && one.torn <= 0;
    one.bed.ahead = is_blown ? one.living.ahead : bed_.ahead;
    std::copy_n(is_blown ? one.living.combs : bed_.combs, 2, one.bed.combs);
    // The mound hides what of the sleeper is below its top, until it sinks.
    one.living.buried = 0;
    if (std::hypot(one.x - one.bed_x, one.y - one.bed_y) > kCovers) return;
    float high = 0;
    for (size_t i = 1; i <= kAround; i++) high += one.bed.pose.bones[i].at[1] / static_cast<float>(kAround);
    one.living.buried = std::max(high, 0.0f) * one.bed.size * static_cast<float>(1 - smooth(kCracked, 0.6, one.torn));
}

void Figures::step(const Rules& state, double seconds) {
    time_ += seconds;
    const auto go = [&](Kind kind, int number, const Body& body, const auto& who, const auto&... more) {
        One& one = find(kind, number);
        const double went = one.is_known ? std::hypot(body.x - one.was_x, body.y - one.was_y) / std::max(seconds, 1e-6) : 0;
        if (kind == kWolf) one.speed_x = one.is_known ? (body.x - one.was_x) / std::max(seconds, 1e-6) : 0, one.speed_y = one.is_known ? (body.y - one.was_y) / std::max(seconds, 1e-6) : 0;
        one.pace += (std::min(went, 400.0) - one.pace) * std::min(1.0, seconds * 16);
        show(one, body, shown_of(one, who, more...), state.land, seconds);
        hold(one, state);
    };
    const auto go_beast = [&](Kind kind, int number, const Beast& beast) {
        One& one = find(kind, number);
        if (one.state != beast.state) one.state = beast.state, one.in_state = 0;
        if (kind == kWolf) one.bites = !beast.bit || (beast.state != Beast::kLeap && beast.state != Beast::kPant) ? 0 : one.bites + (beast.hit_stop > 0 ? 0 : seconds), feel(one, beast, state, seconds);
        go(kind, number, beast, beast, state);
        if (kind == kWolf) answer(one, seconds), breathe(beast, one.living.pose);
        one.in_state += seconds, one.rose += seconds;
        if (kind == kWolf) lay_bed(one, beast, state.land, seconds);
    };
    for (const Beast& wolf : state.wolves) go_beast(kWolf, wolf.k, wolf);
    for (const Beast& one : state.sleepers) go_beast(kMud, one.k, one);
    for (const Beast& one : state.old) go_beast(kOld, 0, one);
    for (const Person& one : state.people) go(static_cast<Kind>(kHer + one.kind), 0, one, one, state);
    go(kDog, 0, state.dog, state.dog);
    for (size_t i = 0; i < state.sheep.size(); i++) go(kSheep, static_cast<int>(i), state.sheep[i], state.sheep[i], state);
    if (state.hero.young) go(kYoung, 0, state.hero, state.hero, state);
    if (state.at_bench) {
        Body hat;
        hat.x = state.hat.at.x, hat.y = state.hat.at.y;
        go(kHat, 0, hat, state.hat);
    }
    if (small_one) go(kSmall, 0, *small_one, *small_one, state);
    if (other_one) go(kSmall, 1, *other_one, *other_one, state);
}

void Figures::add(const Rules& state, std::vector<Stand>& to) const {
    static const ThingType kCalm = make_type(false), kDanger = make_type(true);
    static const ThingType kFlat = [] {
        ThingType type = make_type(false);
        type.casts = false;
        return type;
    }();
    constexpr double kFeet = 2, kDeepest = 12;  // as Taper's (taper.cpp)
    for (const One& one : all_) {
        if (!one.has_bed || !one.bed.kind) continue;
        constexpr double kReaches = 15;  // Everybody who stands on it comes after it.
        Stand stand;
        stand.type = &kFlat;
        stand.living = &one.bed;
        stand.instance = kFirstNumber + 100 * kBed + one.number;
        stand.x = stand.start.x = stand.middle = one.bed_x, stand.y = stand.start.y = one.bed_y;
        stand.level = kLevelUpper;
        stand.spot.y = stand.spot.foot = one.bed_y + kFeet, stand.spot.order = one.bed_y - kReaches;
        stand.spot.z = state.land.height_at(one.bed_x, one.bed_y);
        stand.touch.x = one.bed_x, stand.touch.y = one.bed_y + kFeet, stand.touch.half = 0;
        to.push_back(stand);
    }
    for (const One& one : all_) {
        if (!one.shown.is_there || !one.living.kind) continue;
        if ((one.kind == kYoung && !state.hero.young) || (one.kind == kHat && !state.at_bench)) continue;
        // The yard stays, but not everybody in it does. In autumn only Harm is there.
        if (one.kind >= kHer && one.kind <= kJelle &&
            std::none_of(state.people.begin(), state.people.end(), [&](const Person& person) { return one.kind == kHer + person.kind; })) continue;
        if (one.kind == kSheep && state.sheep.empty()) continue;
        Stand stand;
        stand.type = one.shown.is_danger ? &kDanger : &kCalm;
        stand.living = &one.living;
        stand.instance = kFirstNumber + 100 * one.kind + one.number;
        stand.x = stand.start.x = stand.middle = one.x, stand.y = stand.start.y = one.y;
        stand.level = kLevelUpper;
        const double foot = one.y + kFeet;
        stand.spot.y = stand.spot.foot = stand.spot.order = foot;
        stand.spot.z = one.shown.up - one.shown.buried + state.land.height_at(one.x, one.y);
        stand.touch.x = one.x, stand.touch.y = one.kind == kSmall ? one.y - 1.5 : foot, stand.touch.half = one.shown.half, stand.touch.deep = one.shown.deep, stand.touch.air = stand.touch.parted = one.shown.up;
        if (one.kind == kWolf && one.blow.is_on()) {  // Its rim is off the ground on the side of the blade.
            constexpr double kAside = 5;
            const double leans = one.blow.leans();
            stand.touch.x += kAside * leans * one.blow.away.x, stand.touch.y += kAside * leans * one.blow.away.z, stand.touch.half -= kAside * leans;
        }
        stand.casts = one.shown.sunk <= 0;
        if (one.shown.is_around) stand.spot.order = std::min(foot, state.hero.y + kFeet - 1);  // A figure is drawn as a whole, and Taper is before the cloth.
        const double deep = one.shown.sunk > 0 ? one.shown.sunk : one.shown.up != 0 ? 0 : std::min(state.depth_at(one.x, one.y) * 15, one.kind == kOld ? 9.0 : kDeepest);
        if (one.shown.buried > 0.05 && one.kind != kSmall) stand.wading = {one.shown.buried, one.x, one.shown.half + 1, Liquid::kNone};
        else if (deep > 0.05) stand.wading = {deep, one.x, one.shown.half + 1, Liquid::kBlue};
        to.push_back(stand);
    }
}

}  // namespace reclaim
