#include "game/look/figures.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace reclaim {

using namespace beyond;

namespace {

constexpr const char* kNames[] = {"wolf", "mud", "old", "dog", "sheep", "her", "okka", "fenna", "tjark", "jelle"};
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

// Turned round to its left, wherever its body has it, and the chest goes a part of the way with it.
void turn_head(const HeroBody& body, double degrees, HeroPose& pose) {
    constexpr double kChest = 0.25;
    for (const auto& [name, share] : {std::pair{"chest", kChest}, std::pair{"head", 1 - kChest}}) {
        const int bone = body.bone(name);
        if (bone < 0) return;
        Quaternion over;
        for (int i = body.bones[static_cast<size_t>(bone)].parent; i >= 0; i = body.bones[static_cast<size_t>(i)].parent) over = pose.bones[static_cast<size_t>(i)].turn * over;
        const double half = degrees * share * kPi / 360;
        Quaternion& own = pose.bones[static_cast<size_t>(bone)].turn;
        own = back(over) * Quaternion{0, static_cast<float>(std::sin(half)), 0, static_cast<float>(std::cos(half))} * over * own;
    }
}

}  // namespace

void Figures::open(int rows) {
    static_assert(std::size(kNames) == kKinds);
    for (size_t i = 0; i < kKinds; i++) kinds_[i].open(graphics_, kNames[i], rows);
}

void Figures::close() {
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

Figures::Shown Figures::shown_of(One& one, const Beast& beast, const Rules& state) const {
    Shown shown;
    shown.turned = degrees_of(beast.dir);
    shown.up = beast.z;
    shown.is_there = !beast.under;
    shown.is_danger = beast.state != Beast::kSleep;
    const bool goes = one.pace > 4;
    const auto is = [&](const char* name, double over = 0.16) { shown.name = name, shown.over = over; };
    const auto once = [&](const char* name, double lasts, double over = 0.05) { shown.name = name, shown.lasts = lasts, shown.part = beast.t / lasts, shown.over = over; };
    if (beast.kind == Beast::kWolf) {
        const bool lay = one.lay;
        one.lay = false;
        switch (beast.state) {
        case Beast::kRest:
            if (goes) is("walks", 0.3);
            else if (beast.drinks && state.awake && state.clock > 0.4 && state.clock < 0.6) is("drinks", 0.3);
            else is("rests", 0.5), one.lay = true;
            break;
        case Beast::kGuard: is(goes ? "walks" : "stands", 0.3); break;
        case Beast::kSleep: is("sleeps", 0.8), one.lay = true; break;
        case Beast::kAlert:  // First its head comes up. It gets on its feet only to go and look.
            if (goes) is("stalks", 0.3);
            else if (lay) is("lifts", 0.14), one.lay = true;
            else is("listens", 0.14);
            break;
        case Beast::kChase: is(one.pace > 70 ? "runs" : goes ? "stalks" : "listens"); break;
        case Beast::kCrouch: once("crouches", 0.42); break;
        case Beast::kLeap: once("leaps", 0.26, 0.03); break;
        case Beast::kPant: is("pants"); break;
        case Beast::kFlee:
        case Beast::kBeaten: is("flees", 0.1); break;
        case Beast::kWary: is("keeps_away", 0.3); break;
        default: is(goes ? "walks" : "stands", 0.3); break;
        }
        shown.half = one.lay ? 9 : 6;
        return shown;
    }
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

// Her eyes belong to Taper as soon as Taper is near, and to the smoke when nobody is. Whoever stands still beside her gets a hand on the shoulder, and at the fire a place under her wrap.
Figures::Shown Figures::shown_of_her(One& one, const Person& her, const Rules& state) const {
    constexpr double kNear = 95, kBeside = 15, kWaits = 0.7, kOpens = 1.3;  // pixels, and seconds
    constexpr double kUnder = 61, kAtHand = -84;                            // Where Taper is then: so many degrees to her left (her_moves.py)
    constexpr double kNeck = 52;
    Shown shown;
    shown.is_there = !her.inside;
    shown.half = 6;
    shown.turned = degrees_of(her.dir), shown.over = 0.35;
    const double across = state.hero.x - her.x, down = state.hero.y - her.y, far = std::hypot(across, down), there = degrees_of(std::atan2(down, across));
    const bool at_step = std::hypot(kHouse.step.x - her.x, kHouse.step.y - her.y) < 26;
    if (one.pace > 4 || her.inside) {
        one.began = -1;
        shown.name = "walks", shown.over = 0.2;
        return shown;
    }
    if (at_step && (state.story.at == 4 || state.story.at == 5)) {
        shown.name = "listens", shown.over = 0.9;
        shown.turned = -90;  // The step is to the west of her.
        return shown;
    }
    const bool is_beside = far < kBeside && state.hero.still > kWaits;
    if (is_beside && one.began < 0) one.began = time_;
    if (far > kBeside + 3) one.began = -1;
    if (one.began >= 0) {
        const double t = time_ - one.began;
        // One looks into the wrap only if Taper is before her or to the east of her. From the west it would show nothing but her back.
        const bool is_seen = std::fabs(std::remainder(there - kUnder, 360.0)) < 78, opens = state.hearth_lit && is_seen;
        shown.turned = there - (opens ? kUnder : kAtHand);
        shown.is_around = opens;
        if (!opens) shown.name = "shoulder", shown.over = 0.6;
        else if (t < kOpens) shown.name = "opens", shown.lasts = kOpens, shown.part = t / kOpens, shown.over = 0.25;
        else shown.name = "holds", shown.over = 0.3;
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

Figures::Shown Figures::shown_of(One& one, const Person& person, const Rules& state) const {
    if (person.kind == Person::kHer) return shown_of_her(one, person, state);
    Shown shown;
    shown.turned = degrees_of(person.dir);
    shown.is_there = !person.inside;
    shown.half = 6;
    const bool sits = person.seat || (person.kind == Person::kJelle && !state.awake);  // He sits at a wheel that does not turn.
    shown.name = one.pace > 4 ? "walks" : sits ? "sits" : "stands", shown.over = sits ? 0.35 : 0.2;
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

// --- And how that looks ----------------------------------------------------------------------------------------------------

void Figures::show(One& one, const Body& body, const Shown& what, double seconds) {
    constexpr double kTurns = 620, kQuick = 1100;  // degrees in a second at most
    const LivingKind& kind = kinds_[one.kind];
    if (!kind.is_there()) return;
    const bool is_new = !one.is_known || (what.is_there && !one.shown.is_there), changes = is_new || std::strcmp(what.name, one.shown.name) != 0;
    if (changes) {
        one.before = one.now, one.since = 0;
        one.phase = is_new && what.lasts <= 0 ? hash(one.number, one.kind, 61) : 0;  // Nobody breathes at the same time as the others.
    }
    double turned = what.turned;
    if (!is_new) {
        const double way = std::remainder(what.turned - one.living.turned, 360.0), most = (what.lasts > 0 ? kQuick : kTurns) * seconds, wish = way * std::min(1.0, seconds * 14);
        turned = one.living.turned + clamp(wish, -most, most);
    }
    one.since += seconds;
    one.shown = what, one.is_known = true;
    one.x = body.x, one.y = body.y;
    const HeroBody::Movement* const movement = kind.body.movement(what.name);
    if (!movement) return;
    if (what.lasts > 0) one.phase = std::min(what.part, 1.0);
    else if (movement->ahead > 0) one.phase = std::fmod(one.phase + one.pace * seconds / static_cast<double>(movement->ahead), 1);
    else one.phase = std::fmod(one.phase + seconds / static_cast<double>(movement->seconds) * (0.92 + 0.16 * hash(one.number, one.kind, 62)), 1);
    kind.body.pose(*movement, static_cast<float>(one.phase), one.now);
    one.looks += (what.looks - one.looks) * (is_new ? 1 : std::min(1.0, seconds * 5));
    if (std::fabs(one.looks) > 0.5) turn_head(kind.body, one.looks, one.now);
    if (!is_new && one.since < what.over) mix(one.before, one.now, static_cast<float>(smooth(0, what.over, one.since)));
    one.living = {&kind, one.now, turned, static_cast<float>(one.kind == kWolf ? 0.94 + 0.13 * hash(one.number, 63) : one.kind == kSheep ? 0.9 + 0.2 * hash(one.number, 64) : 1)};
}

void Figures::step(const Rules& state, double seconds) {
    time_ += seconds;
    const auto go = [&](Kind kind, int number, const Body& body, const auto& who, const auto&... more) {
        One& one = find(kind, number);
        const double went = one.is_known ? std::hypot(body.x - one.x, body.y - one.y) / std::max(seconds, 1e-6) : 0;
        one.pace += (std::min(went, 400.0) - one.pace) * std::min(1.0, seconds * 16);
        show(one, body, shown_of(one, who, more...), seconds);
    };
    for (const Beast& wolf : state.wolves) go(kWolf, wolf.k, wolf, wolf, state);
    for (const Beast& one : state.sleepers) go(kMud, one.k, one, one, state);
    for (const Beast& one : state.old) go(kOld, 0, one, one, state);
    for (const Person& one : state.people) go(static_cast<Kind>(kHer + one.kind), 0, one, one, state);
    go(kDog, 0, state.dog, state.dog);
    for (size_t i = 0; i < state.sheep.size(); i++) go(kSheep, static_cast<int>(i), state.sheep[i], state.sheep[i], state);
}

void Figures::add(const Rules& state, std::vector<Stand>& to) const {
    static const ThingType kCalm = make_type(false), kDanger = make_type(true);
    constexpr double kFeet = 2, kDeepest = 12;  // as Taper's (taper.cpp)
    for (const One& one : all_) {
        if (!one.shown.is_there || !one.living.kind) continue;
        if ((one.kind >= kHer && state.people.empty()) || (one.kind == kSheep && state.sheep.empty())) continue;
        Stand stand;
        stand.type = one.shown.is_danger ? &kDanger : &kCalm;
        stand.living = &one.living;
        stand.instance = kFirstNumber + 100 * one.kind + one.number;
        stand.x = stand.start.x = stand.middle = one.x, stand.y = stand.start.y = one.y;
        stand.level = kLevelUpper;
        const double foot = one.y + kFeet;
        stand.spot.y = stand.spot.foot = stand.spot.order = foot;
        if (one.shown.is_around) stand.spot.order = std::min(foot, state.hero.y + kFeet - 1);  // A figure is drawn as a whole, and Taper is before the cloth.
        stand.spot.z = one.shown.up;
        stand.touch.x = one.x, stand.touch.y = foot, stand.touch.half = one.shown.half, stand.touch.air = stand.touch.parted = one.shown.up;
        stand.casts = one.shown.sunk <= 0;
        const double deep = one.shown.sunk > 0 ? one.shown.sunk : one.shown.up > 0 ? 0 : std::min(state.depth_at(one.x, one.y) * 15, one.kind == kOld ? 9.0 : kDeepest);
        if (deep > 0.05) stand.wading = {deep, one.x, one.shown.half + 1, Liquid::kBlue};
        to.push_back(stand);
    }
}

}  // namespace reclaim
