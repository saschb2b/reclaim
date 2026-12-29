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

// Asleep it is a piece of the ground, and beaten it is pieces of it. Between that and everything else it has to get up, and only then it has its line.
Figures::Shown Figures::shown_of_pack(One& one, const Beast& beast, const Rules& state) const {
    constexpr double kFalls = 1.1, kSettles = 2.4, kRises = 1.5, kHurries = 0.9, kGathers = 2.6, kLifts = 0.55;
    Shown shown;
    shown.turned = degrees_of(beast.dir);
    shown.up = beast.z;
    shown.half = 8;
    const bool goes = one.pace > 4;
    const auto is = [&](const char* name, double over = 0.16) { shown.name = name, shown.over = over; };
    const auto once = [&](const char* name, double lasts, double part, double over = 0.05) { shown.name = name, shown.lasts = lasts, shown.part = std::clamp(part, 0.0, 1.0), shown.over = over; };
    if (beast.state == Beast::kBeaten || beast.under) {  // It stays where it fell.
        if (one.lies != One::kInPieces) one.lies = One::kInPieces, one.fell_x = beast.x, one.fell_y = beast.y, one.in_state = 0;
        if (one.in_state < kFalls) once("falls", kFalls, one.in_state / kFalls, 0.08);
        else is("lies", 0);
        shown.turned = one.is_known ? one.living.turned : shown.turned;
        shown.line = 1 - smooth(0.1, 0.8, one.in_state);
        shown.half = 11;
        return shown;
    }
    shown.is_danger = beast.state != Beast::kSleep;
    if (beast.state == Beast::kSleep) {
        if (one.lies != One::kAsleep && one.is_known && one.in_state < kSettles) {
            once("gets_up", kSettles, 1 - one.in_state / kSettles, 0.4);
            shown.line = 1 - smooth(0.5, 1, one.in_state / kSettles);
            return shown;
        }
        one.lies = One::kAsleep;
        is("sleeps", 0.3);
        shown.line = 0, shown.half = 11;
        return shown;
    }
    if (one.lies == One::kAsleep && beast.state == Beast::kAlert && !goes && one.in_state < kLifts) {  // First only its lid comes up out of the grass, and there is something dark below it.
        once("lifts", 3.2, one.in_state / 3.2, 0.1);
        shown.line = 0.5 * smooth(0, kLifts, one.in_state), shown.half = 11;
        return shown;
    }
    if (one.lies != One::kUp) one.rose = 0, one.hurries = one.lies == One::kAsleep && (goes || beast.hunts() || beast.state == Beast::kAlert);
    const bool gathers = one.lies == One::kInPieces || (one.rose > 0 && std::strcmp(one.shown.name, "gathers") == 0);
    one.lies = One::kUp;
    if (const double lasts = gathers ? kGathers : one.hurries ? kHurries : kRises; one.rose < lasts) {
        once(gathers ? "gathers" : "gets_up", lasts, one.rose / lasts, 0.1);
        shown.line = std::max(smooth(0.2, 0.8, shown.part), one.hurries ? 0.5 : 0.0);
        return shown;
    }
    switch (beast.state) {
    case Beast::kRest:
        if (goes) is("walks", 0.35);
        else is(beast.drinks && state.awake && state.clock > 0.4 && state.clock < 0.6 ? "drinks" : "rests", 0.6);
        break;
    case Beast::kGuard: is(goes ? "walks" : "stands", 0.35); break;
    case Beast::kAlert:  // What it has noticed: tall into the wind, stretched out after somebody, or bent down to the ground
        is(goes ? "stalks" : beast.sign == Beast::kSeen ? "watches" : beast.sign == Beast::kHeard ? "hears" : "listens", 0.3);
        break;
    case Beast::kListen: once("seeks", 3.75, beast.t / 3.75, 0.2); break;
    case Beast::kChase:
    case Beast::kBank: is(one.pace > 70 ? "runs" : goes ? "stalks" : "waits", 0.25); break;
    case Beast::kCrouch: once("crouches", 0.42, beast.t / 0.42, 0.1); break;
    case Beast::kLeap: once("leaps", 0.26, beast.t / 0.26, 0.03); break;
    case Beast::kPant: once("pants", 0.7, beast.t / 0.7); break;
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

Figures::Shown Figures::shown_of(One& one, const Person& person, const Rules& state) const {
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
    one.x = one.lies == One::kInPieces ? one.fell_x : body.x, one.y = one.lies == One::kInPieces ? one.fell_y : body.y;
    const HeroBody::Movement* const movement = kind.body.movement(what.name);
    if (!movement) return;
    if (what.lasts > 0) one.phase = std::min(what.part, 1.0);
    else if (movement->ahead > 0) one.phase = std::fmod(one.phase + one.pace * seconds / static_cast<double>(movement->ahead), 1);
    else one.phase = std::fmod(one.phase + seconds / static_cast<double>(movement->seconds) * (0.92 + 0.16 * hash(one.number, one.kind, 62)), 1);
    kind.body.pose(*movement, static_cast<float>(one.phase), one.now);
    if (!is_new && one.since < what.over) mix(one.before, one.now, static_cast<float>(smooth(0, what.over, one.since)));
    one.living = {&kind, one.now, turned, static_cast<float>(one.kind == kWolf ? 0.94 + 0.13 * hash(one.number, 63) : one.kind == kSheep ? 0.9 + 0.2 * hash(one.number, 64) : 1), static_cast<float>(what.line), one.kind == kWolf};
}

void Figures::step(const Rules& state, double seconds) {
    time_ += seconds;
    const auto go = [&](Kind kind, int number, const Body& body, const auto& who, const auto&... more) {
        One& one = find(kind, number);
        const double went = one.is_known ? std::hypot(body.x - one.x, body.y - one.y) / std::max(seconds, 1e-6) : 0;
        one.pace += (std::min(went, 400.0) - one.pace) * std::min(1.0, seconds * 16);
        show(one, body, shown_of(one, who, more...), seconds);
    };
    const auto go_beast = [&](Kind kind, int number, const Beast& beast) {
        One& one = find(kind, number);
        if (one.state != beast.state) one.state = beast.state, one.in_state = 0;
        go(kind, number, beast, beast, state);
        one.in_state += seconds, one.rose += seconds;
    };
    for (const Beast& wolf : state.wolves) go_beast(kWolf, wolf.k, wolf);
    for (const Beast& one : state.sleepers) go_beast(kMud, one.k, one);
    for (const Beast& one : state.old) go_beast(kOld, 0, one);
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
        stand.spot.z = one.shown.up + state.land.height_at(one.x, one.y);
        stand.touch.x = one.x, stand.touch.y = foot, stand.touch.half = one.shown.half, stand.touch.air = stand.touch.parted = one.shown.up;
        stand.casts = one.shown.sunk <= 0;
        const double deep = one.shown.sunk > 0 ? one.shown.sunk : one.shown.up > 0 ? 0 : std::min(state.depth_at(one.x, one.y) * 15, one.kind == kOld ? 9.0 : kDeepest);
        if (deep > 0.05) stand.wading = {deep, one.x, one.shown.half + 1, Liquid::kBlue};
        to.push_back(stand);
    }
}

}  // namespace reclaim
