#include "game/sound/sounds.h"

#include <cmath>

#include "game/look/growing.h"
#include "game/rules/bench.h"
#include "game/rules/fallen.h"
#include "game/rules/small_one.h"
#include "game/sound/plover.h"
#include "game/sound/raft.h"
#include "game/sound/sleep.h"
#include "view/wind.h"

namespace reclaim {

namespace {

// So loud each is where it is loudest. The loops themselves lie 20 dB below the most.
namespace loud {
constexpr double kCalls[] = {0.145, 0.145, 0.135, 0.165, 0.14};  // in the order of SmallOne::Call
constexpr double kBubble = 0.32, kGulp = 0.45;
constexpr double kLakeWind = 0.85, kOutside = 0.12, kCrumb = 1.6, kPop = 0.5, kThread = 0.5, kDrop = 1.0;
constexpr double kCrowns = 1.1, kMeadow = 0.42, kTwig = 0.58, kEar = 0.50, kFlutter = 0.42, kHiss = 0.30, kCrackles = 0.34, kCatch = 0.60, kBreath = 0.55, kEarth = 0.60, kGrass = 0.50, kSand = 0.55, kStone = 0.75, kWade = 0.62, kLeaf = 0.6, kStraw = 0.49, kHeather = 0.55, kMiss = 0.36, kPeat = 0.62, kClink = 0.64, kLast = 0.70, kSnore = 0.62, kPlank = 0.50, kHill = 0.22, kBoard = 1.1, kCamp = 0.5, kGate = 0.85, kCup = 0.8, kCane = 0.9, kCreep = 0.55, kSoaked = 0.20, kCrust = 1.0, kWoods = 0.044, kOverhead = 1.0, kMudCracks = 0.42, kTrickle = 0.6;
}
enum Group { kOther, kWindGroup, kFireGroup, kStepGroup, kDeepGroup, kGroups };

// Loudness follows a power of the wind: 1.8 for leaves (measured), 3 for what sings round a twig, 2 for the ear itself.
constexpr double kOfLeaves = 1.8, kOfTwigs = 3, kOfAir = 2;

double louder(double was, double to, double seconds, double up, double down) { return was + (to - was) * (1 - std::exp(-seconds / (to > was ? up : down))); }

// How much of something at this side reaches each ear. Even from far on one side the other ear hears some of it.
void sides(double across, double& left, double& right) {
    const double to_right = clamp(across, -1, 1), angle = (to_right * 0.86 + 1) * kPi / 4;
    left = std::cos(angle), right = std::sin(angle);
}

// Wind at a place, from 0 to about 1. The rules say how strong it is there, and the gusts are those that one sees in the grass.
double wind_there(const Rules& state, double x, double y, float gusts) {
    const double seen = static_cast<double>(beyond::Wind::gust(static_cast<float>(x), static_cast<float>(y), gusts));
    return state.gust(x, y) * (0.40 + 1.28 * seen);
}

// The wind carries every noise. What lies in it is heard better than what lies behind her.
double carried(const Rules& state, double dx, double dy) {
    const double far = length(dx, dy);
    if (far < 1) return 1;
    const double against = -(dx * std::cos(state.wind.a) + dy * std::sin(state.wind.a)) / far;  // 1: it lies where the wind comes from
    return 1 + 0.40 * against * std::min(1.0, state.wind.strong * 1.6);
}

}  // namespace

Sounds::~Sounds() {
    if (maker_.joinable()) maker_.join();
}

void Sounds::make() {
    if (maker_.joinable() || made_) return;
    maker_ = std::thread([this] {
        std::vector<std::vector<uint8_t>> files;
        for (int which = 0; which < kSoundings; which++) files.push_back(wav(make_sound(which)));
        files_ = std::move(files);
        made_.store(true, std::memory_order_release);
    });
}

void Sounds::wait() {
    make();
    if (maker_.joinable()) maker_.join();
}

void Sounds::set_volume(int tenths) {
    const double part = clamp(tenths, 0, 10) / 8.0;  // at 8 it is as it is meant
    mixer.set_master_gain(part * part, 60);          // and half of the way sounds like half
}

// Both ears hear the same noise from another place of its ring, so for them it is not the same.
void Sounds::begin() {
    begun_ = true;
    const auto group = [](int which) {
        if (which == kFlames || which == kGlow || which == kCatches || (which >= kCracks && which < kCracksEnd)) return kFireGroup;
        if (which == kDeepLeft || which == kDeepRight) return kDeepGroup;
        return is_loop(which) ? kWindGroup : kStepGroup;
    };
    for (int which = 0; which < kSoundings; which++) {
        const auto& file = files_[static_cast<size_t>(which)];
        mixer.load(which, {file.data(), file.size()}, 1, group(which));
    }
    for (int which = 0; is_loop(which); which++) {
        for (const int side : {0, 1}) loops_[which][side] = mixer.play(which, 100, true, 0, kLoopSeconds[which] * (side ? 0.61 : 0.17), 1, side ? 1 : -1);
    }
    for (int one = kWindGroup; one < kGroups; one++) mixer.set_group_gain(one, 0);
}

int Sounds::one_of(int from, int to, int& last) {
    int which = from + static_cast<int>(rolls_.part() * (to - from));
    if (which == last) which = from + (which - from + 1) % (to - from);
    return last = which;
}

void Sounds::shot(int which, double loud, double x, double y, const Rules& state, double pitch) {
    const double dx = x - state.hero.x, dy = y - state.hero.y;
    const double near = 1 / (1 + length(dx, dy) / 85) * carried(state, dx, dy);
    mixer.play(which, 50, false, loud * near, 0, pitch, clamp(dx / 190, -0.8, 0.8));
}

void Sounds::listen(const Rules& state, float gusts, Ear (&to)[2]) const {
    const Hero& her = state.hero;
    Ear sum[2];
    double bright[2] = {}, all[2] = {};
    const auto add = [&](double Ear::*what, double loud, double across, double wind) {
        double part[2];
        sides(across, part[0], part[1]);
        for (const int side : {0, 1}) {
            const double much = loud * loud * part[side] * part[side];
            sum[side].*what += much;
            bright[side] += much * wind, all[side] += much;
        }
    };

    // The meadow around her. Two places at her sides are far enough apart that a gust is first at one and then at the other.
    constexpr struct { double x, y; } kPlaces[] = {{-84, 0}, {-34, 0}, {0, -62}, {0, 46}, {34, 0}, {84, 0}};
    for (const auto& place : kPlaces) {
        const double x = her.x + place.x, y = her.y + place.y;
        double grows = 0;
        for (const double dx : {-16, 0, 16}) {
            for (const double dy : {-12, 0, 12}) {
                const int cell = state.land.at(x + dx, y + dy);
                if (cell >= 0) grows += static_cast<double>(state.land.grass[static_cast<size_t>(cell)]) / 9;
            }
        }
        const double wind = wind_there(state, x, y, gusts);
        add(&Ear::blades, (state.autumn ? 0.2 : 0.52) * std::sqrt(grows) * std::pow(wind, kOfLeaves) * carried(state, place.x, place.y), place.x / 84, wind);
    }

    // Every crown that is not too far. If the far ones counted for more, all of them together would rush without a pause.
    for (const Thing& thing : state.land.things) {
        const bool thorn = thing.kind == Thing::kThorn;
        if (!thorn && thing.kind != Thing::kTree && thing.kind != Thing::kBush) continue;
        const double dx = thing.x - her.x, dy = thing.y - her.y, far = length(dx, dy);
        if (far > 620) continue;
        const double wind = wind_there(state, thing.x, thing.y - 20, gusts);
        const double size = thing.kind == Thing::kBush ? 0.3 : thing.r > 0 ? thing.r : 1, near = size * std::pow(1 + far / 130, -1.5) * carried(state, dx, dy);
        // On the heath a tree is dead until its water comes, and has few leaves where it still finds some. At home the leaves fall in the autumn.
        const double leaves = thorn ? 0 : state.is_home() ? (state.autumn ? 0.16 : 1) : state.is_green(state.land.at(thing.x, thing.y)) ? 0.55 : 0;
        if (leaves > 0) add(&Ear::leaves, leaves * near * std::pow(wind, kOfLeaves), dx / 170, wind);
        add(&Ear::twigs, (1 - 0.8 * leaves) * near * std::pow(wind, kOfTwigs), dx / 170, wind);
    }

    // The ear that stands in the wind has it for itself.
    const double here = wind_there(state, her.x, her.y, gusts), from_west = std::cos(state.wind.a);  // of a still morning little is left
    for (const int side : {0, 1}) {
        const double in_wind = 0.58 + (side ? -0.42 : 0.42) * from_west;
        to[side].air = (state.autumn ? 0.5 : 1) * in_wind * std::pow(here, kOfAir);
        to[side].leaves = std::sqrt(sum[side].leaves), to[side].blades = std::sqrt(sum[side].blades), to[side].twigs = std::sqrt(sum[side].twigs);
        to[side].bright = all[side] > 1e-9 ? bright[side] / all[side] : 0;
    }
}

void Sounds::blow(double seconds, const Rules& state, float gusts) {
    Ear now[2];
    listen(state, gusts, now);
    hard_ = louder(hard_, lake.hard, seconds, 1.0, 1.0), hat_ = louder(hat_, lake.hat, seconds, 0.16, 0.10);
    const double open = 1 - 0.94 * hat_;  // Behind the hat all that is high stays outside.
    constexpr double kUp = 0.22, kDown = 0.70;  // leaves go on for a moment
    for (const int side : {0, 1}) {
        Ear& ear = ears_[side];
        for (double Ear::*what : {&Ear::leaves, &Ear::blades, &Ear::twigs, &Ear::air, &Ear::bright}) ear.*what = louder(ear.*what, now[side].*what, seconds, kUp, kDown);
        const double hard = smooth(0.30, 0.95, ear.bright), easy = std::sqrt(1 - hard * hard);
        const auto set = [&](int which, double gain) { mixer.set_gain(loops_[which][side], gain * open, 1000 * seconds); };
        set(kLeavesSoft, loud::kCrowns * ear.leaves * easy), set(kLeavesHard, loud::kCrowns * ear.leaves * hard);
        set(kBladesSoft, loud::kMeadow * ear.blades * easy), set(kBladesHard, loud::kMeadow * ear.blades * hard);
        set(kTwigs, loud::kTwig * ear.twigs), set(kAir, loud::kEar * ear.air);
        // It never gets nothing. When it falls asleep here one hears that it goes on far away, and more where the new one will come from.
        const double comes = std::cos(state.wind.to), hither = state.wind.phase == Wind::kLull ? (side ? -comes : comes) : 0;
        far_[side] = louder(far_[side], (state.autumn ? 0.6 : 1) * (state.is_home() ? 1 : 0.6) * (1 + 0.22 * hither), seconds, 1.2, 1.6);
        set(kFar, loud::kWoods * far_[side]);
        const double in_wind = 1 + (side ? -0.22 : 0.22) * std::cos(state.wind.a);
        set(kHardWind, loud::kLakeWind * hard_ * in_wind), mixer.set_gain(loops_[kBehindHat][side], loud::kOutside * hard_ * hat_, 1000 * seconds);
        mixer.set_pitch(loops_[kTwigs][side], 0.45 + 0.65 * ear.bright);
        mixer.set_pitch(loops_[kLeavesHard][side], 0.92 + 0.14 * ear.bright);
    }
}

// It takes hold within a few seconds, tears most while the wood is new, and flutters in the wind.
void Sounds::burn(double seconds, const Rules& state) {
    const bool home = state.is_home();
    if (home != at_home_) at_home_ = home, fire_ = 0;
    const Point at = home ? kHouse.hearth : kFire;
    for (const Event& event : state.events) {
        if (event.kind == Event::kKindle && home && length(event.x - at.x, event.y - at.y) < 4) shot(kCatches, loud::kCatch, at.x, at.y, state), crack_in_ = 0.35;
    }
    // The camp makes its fire in the evening, unless it rains, and late in the night it is embers (look/hearths.cpp).
    const bool lit = home ? state.hearth_lit : state.night() > 0.25 && state.rain < 0.5;
    const double high = home ? 1 : lerp(1, 0.14, smooth(0.62, 0.77, state.clock)), much = home ? 1 : loud::kCamp;  // One sits closer to this one, and behind it there is something to hear.
    fire_ = lit ? std::min(1.0, fire_ + seconds / 5) : 0;
    const double dx = at.x - state.hero.x, dy = at.y - state.hero.y, near = 1 / (1 + length(dx, dy) / 85) * carried(state, dx, dy);
    double part[2];
    sides(dx / 190, part[0], part[1]);
    const double wind = lit ? state.gust(at.x, at.y) : 0;
    for (const int side : {0, 1}) {
        mixer.set_gain(loops_[kFlames][side], loud::kFlutter * much * high * smooth(0, 1, fire_) * near * part[side] * (0.75 + 0.6 * wind), 1000 * seconds);
        mixer.set_gain(loops_[kGlow][side], loud::kHiss * much * std::sqrt(high) * smooth(0, 0.35, fire_) * near * part[side], 1000 * seconds);
        mixer.set_pitch(loops_[kFlames][side], 0.92 + 0.22 * wind);
    }
    if (!lit || (crack_in_ -= seconds) > 0) return;
    const double often = (11 - 6.5 * fire_ + 3 * wind) * high;
    crack_in_ = -std::log(std::max(rolls_.part(), 0.001)) / often;
    const double strong = std::pow(std::max(rolls_.part(), 0.012), -0.62) / 15.5;  // many ticks, and now and then one that makes you look
    const int which = strong > 0.35 ? one_of(kCracks + 5, kCracksEnd, last_crack_) : one_of(kCracks, kCracks + 7, last_crack_);
    shot(which, much * loud::kCrackles * strong * 2.2, at.x, at.y, state, rolls_.between(0.85, 1.2));
}

// What the pack can hear is heard by whoever plays, too. But steps go on for hours, so none is ever as loud as a blow (tests/sound_balance.cpp). Twice as far is only 3.6 dB more.
// Ground that carries far is dry: one knows it by its sharp cracks, and by the wind, which steps back as long as she walks on it.
// The rules also say what lies under the foot, so nobody hears straw where the pack hears earth.
void Sounds::walk(const Rules& state) {
    constexpr double kCarries = 38, kBelowBlows = 0.28, kOfWay = 0.6, kDry = 55;  // so far carries a step at her usual pace on what is quiet
    for (const Event& event : state.events) {
        const bool wades = event.kind == Event::kWade;
        if (event.kind != Event::kFoot && !wades) continue;
        const Footing under = wades ? Footing::kWater : state.underfoot(event.x, event.y);
        double far = kCarries, dry = 0;
        if (!wades) for (const Noise& one : state.heard) if (length(one.x - event.x, one.y - event.y) < 0.01) far = one.r, dry = one.r / (1 - 0.55 * state.rain);
        const bool runs = dry > 1.4 * carries(under) || state.hero.run > 0.5;
        const int cell = state.land.at(event.x, event.y);
        const double blades = cell >= 0 ? static_cast<double>(state.land.grass[static_cast<size_t>(cell)]) : 0;
        struct Kind { int walks, end, runs; double much; };
        const auto kind = [&]() -> Kind {
            switch (under) {
            case Footing::kWater: return {kWadeSteps, kWadeEnd, -1, 0.93 * loud::kWade};
            case Footing::kGrass: return {kGrassSteps, kGrassEnd, kRuns + kRunsOfEach, 0.83 * loud::kGrass * (0.7 + 0.5 * std::min(blades, 1.0))};
            case Footing::kSand: return {kSandSteps, kSandEnd, kRuns + 2 * kRunsOfEach, 0.84 * loud::kSand};
            case Footing::kStone: return {kStoneSteps, kStoneEnd, kRuns + 3 * kRunsOfEach, 1.14 * loud::kStone};
            case Footing::kStraw: return {kStrawSteps, kStrawEnd, kStrawRuns, 0.72 * loud::kStraw};
            case Footing::kBoards: return {kPlankSteps, kPlankEnd, kPlankRuns, 0.83 * loud::kPlank};
            case Footing::kHeather: return {kHeatherSteps, kHeatherEnd, kHeatherRuns, 0.71 * loud::kHeather};
            default: return {kEarthSteps, kEarthEnd, kRuns, loud::kEarth};
            }
        }();
        const bool hurries = runs && kind.runs >= 0;
        const int from = hurries ? kind.runs : kind.walks, to = hurries ? from + kRunsOfEach : kind.end;

        // Whoever goes slowly rolls the foot down: it takes longer and is a little darker. She was a child on the last evening.
        const double pace = since_foot_ > 0 ? length(event.x - foot_x_, event.y - foot_y_) / since_foot_ : 98;
        const double loud = kBelowBlows * std::pow(far / kCarries, kOfWay) * (state.hero.young ? 0.8 : 1) * rolls_.between(0.85, 1.06);
        const double pitch = rolls_.between(0.94, 1.06) * (state.hero.young ? 1.10 : 1) * lerp(0.88, 1, clamp(pace / 98, 0, 1));
        left_foot_ = !left_foot_;
        if (!wades && carries(under) * (1 - 0.55 * state.rain) > kDry) hushed_ = 0.5;
        // In the autumn nobody has swept, and there are the heaps that she sweeps herself. Leaves lie between the foot and the ground.
        const double lie = wades ? 0 : std::sqrt(fallen_at(state, event.x, event.y));
        mixer.play(one_of(from, to, last_foot_), 60, false, loud * (1 - 0.65 * lie) * kind.much, 0, pitch, left_foot_ ? -0.09 : 0.09);
        if (lie > 0.1) mixer.play(one_of(kLeafSteps, kLeafEnd, last_leaf_), 60, false, 0.84 * loud * lie * loud::kLeaf, 0, pitch * (runs ? 1.12 : 1), left_foot_ ? -0.09 : 0.09);
        // Dried mud breaks under the foot: two dry cracks, one after the other
        if (!wades && lie <= 0.1 && state.underfoot(event.x, event.y) == Footing::kFallen)
            for (const double bright : {0.52, 0.74}) mixer.play(one_of(kCracks, kCracksEnd, last_crack_), 60, false, loud * loud::kMudCracks, 0, bright * rolls_.between(0.92, 1.08), left_foot_ ? -0.12 : 0.12);
        if (!wades && state.is_home() && under == Footing::kEarth && state.wet > 0.3) mixer.play(one_of(kWadeSteps, kWadeEnd, last_leaf_), 55, false, loud * state.wet * loud::kSoaked, 0, 1.25 * pitch, left_foot_ ? -0.09 : 0.09);  // soaked earth
        foot_x_ = event.x, foot_y_ = event.y, since_foot_ = 0;
    }
}

// A blow begins in the very step in which the blade touches, and it goes on while the two bodies stand still for a moment. That may be the step in which she
// swings or one soon after. A blade that has hit does not go on through the air. One stroke through several bodies is one blow with a little more in it.
void Sounds::fight(const Rules& state) {
    constexpr double kCarries = 38;
    const Hero& her = state.hero;
    bool sweeps = false, soft = false, stone = false, ends = false;
    int bodies = 0;
    double side = 0;
    for (const Event& event : state.events) if (event.kind == Event::kSweeps) sweeps = true, landed_ = false, swish_ = -1;
    for (const Event& event : state.events) {
        const bool hits = event.kind == Event::kHit;
        if (event.kind == Event::kKnock || event.kind == Event::kPlop) {  // the stone that she threw comes down, and the pack goes to look
            double carries = kCarries;
            for (const Noise& one : state.heard) if (length(one.x - event.x, one.y - event.y) < 0.01) carries = one.r;
            const bool wet = event.kind == Event::kPlop;
            shot(wet ? one_of(kWadeSteps, kWadeEnd, last_blow_) : one_of(kStoneSteps, kStoneEnd, last_blow_), (wet ? loud::kWade : loud::kStone) * std::sqrt(carries / kCarries), event.x, event.y, state, rolls_.between(1.10, 1.25));
        }
        if (event.kind == Event::kTap) shot(one_of(kClinks, kClinkEnd, last_blow_), 0.4 * loud::kStone, event.x, event.y, state, 1.5);  // one knuckle on a lid
        if (event.kind == Event::kSplash) shot(one_of(kWadeSteps, kWadeEnd, last_blow_), 1.5 * loud::kWade, event.x, event.y, state, 0.78);
        if (!hits && event.kind != Event::kDull) continue;
        if (!event.blade) {  // a stone or a gust has hit it, somewhere
            shot(hits ? one_of(kPeats, kPeatEnd, last_blow_) : one_of(kClinks, kClinkEnd, last_blow_), 0.6 * loud::kPeat, event.x, event.y, state, 1.2);
            continue;
        }
        bodies++, side += (event.x - her.x) / 190;
        (hits ? soft : stone) = true;
        ends = ends || event.last_hit;
    }
    if (bodies) {
        if (swish_ >= 0) mixer.set_gain(swish_, 0, 10);
        const bool first = !landed_;
        landed_ = true, swish_ = -1;
        if (!first && !ends) return;
        const double much = std::min(1.15, 0.95 + 0.05 * bodies), pitch = rolls_.between(0.95, 1.06);
        if (soft) mixer.play(ends ? one_of(kLasts, kLastEnd, last_blow_) : one_of(kPeats, kPeatEnd, last_blow_), 80, false, much * (ends ? loud::kLast : loud::kPeat), 0, pitch, clamp(side / bodies, -0.3, 0.3));
        else if (stone) mixer.play(one_of(kClinks, kClinkEnd, last_blow_), 80, false, much * loud::kClink, 0, pitch, clamp(side / bodies, -0.3, 0.3));
    } else if (sweeps) {
        const double x = her.x + std::cos(her.dir) * 22, y = her.y + std::sin(her.dir) * 22, across = 0.2 * std::cos(her.dir), much = her.young ? 0.5 : 1;
        swish_ = mixer.play(one_of(kMisses, kMissEnd, last_blow_), 70, false, much * loud::kMiss, 0, rolls_.between(0.94, 1.07), across);
        // On its way it brushes through what stands or lies there.
        const int cell = state.land.at(x, y);
        const double blades = cell >= 0 ? static_cast<double>(state.land.grass[static_cast<size_t>(cell)]) : 0, lie = fallen_at(state, x, y);
        if (blades > 0.25) mixer.play(one_of(kGrassSteps, kGrassEnd, last_foot_), 60, false, much * 0.45 * std::min(blades, 1.0), 0, rolls_.between(0.80, 0.90), across);
        if (lie > 0.1) mixer.play(one_of(kLeafSteps, kLeafEnd, last_leaf_), 60, false, much * std::sqrt(lie), 0, rolls_.between(0.85, 0.95), across);
    }
}

// Whoever stands in the bed hears a hill walk on the bridge: each step comes down through the stones, dull and heavy. On the road nobody hears it.
void Sounds::overhead(const Rules& state) {
    constexpr double kStrides = 17;
    for (const Beast& hill : state.wolves) {
        if (hill.k < 0 || hill.k >= 6) continue;
        Tread& tread = treads_[hill.k];
        const double gone = length(hill.x - tread.x, hill.y - tread.y);
        tread.x = hill.x, tread.y = hill.y;
        if (state.land.bridge_at(hill.x, hill.y) != kPassage || state.is_low(hill) || !state.is_low(state.hero) || gone > 20) {
            tread.left = 0;  // The first step on the bridge is heard at once.
            continue;
        }
        if (gone <= 0 || (tread.left -= gone) > 0) continue;
        tread.left += kStrides * rolls_.between(0.9, 1.1);
        shot(one_of(kStoneSteps, kStoneEnd, last_foot_), loud::kOverhead, hill.x, hill.y, state, rolls_.between(0.50, 0.56));
        shot(one_of(kPeats, kPeatEnd, last_blow_), 0.5 * loud::kOverhead, hill.x, hill.y, state, rolls_.between(0.42, 0.48));
    }
    for (const Event& event : state.events) {
        if (event.kind == Event::kTrickles) shot(one_of(kSandSteps, kSandEnd, last_leaf_), loud::kTrickle, event.x, event.y, state, rolls_.between(1.5, 1.8));
        if (event.kind == Event::kThud && state.land.channel.at(event.x, event.y).low()) shot(one_of(kLasts, kLastEnd, last_blow_), 0.75 * loud::kLast, event.x, event.y, state, 0.62);
    }
}

// The pack walks to the mud at dusk. Its steps are soft, and the boards beside the camp are loud, so that one can count it with closed eyes (docs/research/counting.md).
void Sounds::pass(double seconds, const Rules& state) {
    bool goes_by = false;
    for (const Beast& hill : state.wolves) {
        if (hill.k < 0 || hill.k >= 6) continue;
        Way& way = ways_[hill.k];
        const bool walks = hill.trip == Beast::kOut && hill.state == Beast::kGuard && !hill.under && !state.cut.on(), late = hill.k == kSnorer;
        goes_by = goes_by || walks;
        const double far = length(hill.x - way.x, hill.y - way.y);
        way.x = hill.x, way.y = hill.y;
        if (!walks || !way.walks || far > 20) {  // after a night slept through it is somewhere else
            way.walks = walks, way.left = 20 + 6 * hill.k;
            continue;
        }
        if ((way.left -= far) > 0) continue;
        way.left += late ? 34 * rolls_.between(0.70, 1.25) : 52 + 3 * hill.k;  // the late one takes short, uneven steps
        if (state.is_low(state.hero) && state.land.bridge_at(hill.x, hill.y) == kPassage) continue;  // that is `overhead`
        if (length(hill.x - state.hero.x, hill.y - state.hero.y) < 620) shot(late ? one_of(kHurries, kHurriesEnd, last_hill_) : one_of(kHillSteps, kHillEnd, last_hill_), loud::kHill, hill.x, hill.y, state);
    }
    for (const Event& event : state.events) {
        if ((event.kind != Event::kPasses && event.kind != Event::kLeavesBoards) || event.k < 0 || event.k >= 6) continue;
        // Hollow wood carries far, in any wind. Beside it, it may not be louder than what fits.
        const double dx = event.x - state.hero.x, far = length(dx, event.y - state.hero.y);
        mixer.play((event.kind == Event::kPasses ? kBoards : kOffBoards) + event.k, 85, false, loud::kBoard / (1 + far * far / 160000), 0, 1, clamp(dx / 190, -0.8, 0.8));
    }
    // At the fire everybody is quiet and counts. Then the wind steps back, as it does for an ear on the ground.
    counts_ = louder(counts_, goes_by && length(state.hero.x - kFire.x, state.hero.y - kFire.y) < 130 ? 1 : 0, seconds, 2.5, 2.5);
}

// With her ear on the step the wind steps back, and what is below comes up. When she gets up it is gone, although it breathes on.
void Sounds::lay_ear(double seconds, const Rules& state) {
    const bool lies = (state.hold > 0 && state.near.act == Act::kListen) || state.hero.laid > 0;
    for (const Event& event : state.events) {
        if (event.kind != Event::kBreath) continue;
        for (const int side : {0, 1}) breath_[side] = mixer.play(side ? kDeepRight : kDeepLeft, 90, false, loud::kBreath, 0, 1, side ? 1 : -1);
        breathes_ = 7.4, laid_at_ = {state.hero.x, state.hero.y};
    }
    if (breathes_ > 0) {
        breathes_ -= seconds;
        if (length(state.hero.x - laid_at_.x, state.hero.y - laid_at_.y) > 9) {
            for (const int voice : breath_) mixer.set_gain(voice, 0, 700);
            breathes_ = 0;
        }
    }
    lays_ = louder(lays_, lies || breathes_ > 0.8 ? 1 : 0, seconds, 0.45, 1.1);
}

// One of the pack snores. The wind bends sound: to whoever stands where it blows it carries far, and the other way it goes up over their head. So who comes against the
// wind hears a hill breathe long before it could smell them, and who comes with it does not. When something disturbs it the next breath does not come.
void Sounds::sleep(double seconds, const Rules& state) {
    if (!seen) own_.step(state, seconds);
    const Snorer& snorer = seen ? *seen : own_;
    const Beast* one = nullptr;
    for (const Beast& beast : state.wolves) if (beast.k == snorer.number) one = &beast;
    if (!one || snored_ != snorer.number) for (int& voice : snores_) if (voice >= 0) mixer.set_gain(voice, 0, 90), voice = -1;  // awake
    snored_ = snorer.number;
    if (!one) return;
    if (snorer.begins) {
        const int which = one_of(kSnores, kSnoreEnd, last_snore_);
        const double pitch = rolls_.between(0.97, 1.03);
        for (const int side : {0, 1}) snores_[side] = mixer.play(which, 85, false, 0, 0, pitch, side ? 1 : -1);
    }
    const double dx = one->x - state.hero.x, dy = one->y - state.hero.y, far = length(dx, dy);
    const double wind = carried(state, dx, dy), near = std::pow(wind, 1 + (wind < 1 ? 8 : 2) * std::min(1.0, far / 350)) / (1 + far / 110);
    double part[2];
    sides(dx / 260, part[0], part[1]);
    for (const int side : {0, 1}) if (snores_[side] >= 0) mixer.set_gain(snores_[side], loud::kSnore * near * part[side], 1000 * seconds);
}

// The one that fell breathes as the one that snores, and quieter. The rest is rough until the mud has its own voice.
void Sounds::heap(const Rules& state) {
    for (const Event& event : state.events) {
        if (event.kind == Event::kScrape) shot(one_of(kEarthSteps, kEarthEnd, last_blow_), loud::kEarth, event.x, event.y, state, 0.64);
        if (event.kind == Event::kLap) shot(one_of(kWadeSteps, kWadeEnd, last_blow_), 0.55 * loud::kWade, event.x, event.y, state, 1.45);
        if (event.kind == Event::kHeapBreath) shot(one_of(kSnores, kSnoreEnd, last_heap_), 0.35 * loud::kSnore, event.x, event.y, state, 1.0);
    }
}

// The opening, in the yard. The gate cries while it moves and not when it has arrived, so this begins as soon as it leaves its place. The blow comes when it is shut.
void Sounds::yard(double seconds, const Rules& state) {
    under_brim_ = louder(under_brim_, state.opening == State::kSwapped && !state.hat.lifted ? 1 : 0, seconds, 0.8, 0.5);
    const double gate = state.gate;
    if (gate_ >= 1 && gate < 1 && gate > 0.5) shot(kGateShuts, loud::kGate, Bench::kGate.x, Bench::kGate.y, state);
    if (gate_ <= 0 && gate > 0 && gate < 0.5) shot(kGateOpens, loud::kGate, Bench::kGate.x, Bench::kGate.y, state, 1.15);
    gate_ = gate;
    for (const Event& event : state.events) {
        if (event.kind == Event::kCup) shot(kCupBreaks, loud::kCup, event.x, event.y, state);
        if (event.kind == Event::kGranStep) shot(one_of(kEarthSteps, kEarthEnd, last_foot_), loud::kCreep, event.x, event.y, state, 0.88);
        if (event.kind == Event::kStick) shot(one_of(kSticks, kSticksEnd, last_stick_), loud::kCane, event.x, event.y, state);
    }
}

// The small one wakes: the earth on it cracks, a piece falls, one eye looks at her, and nothing is heard. Then it shakes itself, and the rest goes.
void Sounds::crack(const Rules& state) {
    constexpr double kCracks = 0.158 * SmallOne::kWaking, kShakes = 0.604 * SmallOne::kWaking, kBreathes = 0.80 * SmallOne::kWaking;  // as the picture shows them (look/figures.cpp, chick.py)
    const SmallOne* const small = crust.on;
    const double loud = loud::kCrust * (1 - 0.45 * hat_);  // It was made for the wind of the day.
    const bool is_waking = small && crust.left && small->is_there && small->does == SmallOne::kWakes;
    const auto begins = [&](double at) { return is_waking && wakes_ < at && small->t >= at && small->t < at + 0.1; };
    if (begins(kCracks)) shot(kCrustCracks, loud, small->x, small->y, state);
    if (begins(kShakes)) shot(kCrustShakes, loud, small->x, small->y, state);
    if (begins(kBreathes)) shot(kFirstBreath, loud, small->x, small->y, state);
    int on_it = 0;
    for (int i = 0; i < 3 && small && crust.left; i++) {
        if (small->is_there && crust.left(*small, i) > 0.5) on_it |= 1 << i;
        else if (earth_ >> i & 1 && is_waking) shot(kCrustFalls + i, loud, small->x, small->y, state);
    }
    earth_ = on_it, wakes_ = is_waking ? small->t : -1;
}

// What the small one says, as soon as the rules let it speak.
void Sounds::speak(const Rules& state) {
    const SmallOne* const small = crust.on;
    if (!small || !small->is_there) return;
    if (calls_ >= 0 && small->calls != calls_) {
        const int from = kPlover + small->call * kCallsOfEach;
        const double louder = 1 + 0.5 * smooth(20, 70, length(small->x - state.hero.x, small->y - state.hero.y));  // Whoever is further away calls louder.
        shot(one_of(from, from + kCallsOfEach, last_call_), loud::kCalls[small->call] * louder, small->x, small->y, state);
    }
    calls_ = small->calls;
}

// The raft under her will go. The picture shows it from the same second on (look/growing.h). As long as another one carries her there, nothing is heard.
void Sounds::sink(double seconds, const Rules& state) {
    const Growth* raft = nullptr;
    for (const Growth& one : state.growth) {
        if (one.kind == Growth::kRaft && length(one.x - state.hero.x, (one.y - state.hero.y) * 1.15) < one.r && (!raft || one.t > raft->t)) raft = &one;
    }
    const double left = raft ? raft->t : 0, before = raft_;
    raft_ = left;
    sinks_ = louder(sinks_, raft ? smooth(RaftEnd::kWilts, RaftEnd::kWilts - kWindTakes, left) : 0, seconds, 0.1, 0.8);  // The wind steps back, as it does on dry ground, or the bubbles would drown in it.
    if (!raft || left >= RaftEnd::kWilts) return void(bubble_in_ = 0.15);
    if (before >= RaftEnd::kSinks && left < RaftEnd::kSinks) return shot(one_of(kRaftGulps, kRaftGulpsEnd, last_gulp_), loud::kGulp, raft->x, raft->y, state);
    if (left < RaftEnd::kSinks || (bubble_in_ -= seconds) > 0) return;
    const double part = 1 - (left - RaftEnd::kSinks) / (RaftEnd::kWilts - RaftEnd::kSinks);
    const double way = rolls_.between(0, kTau), far = raft->r * rolls_.between(0.3, 1);
    shot(one_of(kRaftBubbles, kRaftBubblesEnd, last_bubble_), loud::kBubble * rolls_.between(0.8, 1), raft->x + std::cos(way) * far, raft->y + std::sin(way) * far * 0.7, state);
    bubble_in_ = rolls_.between(0.6, 1.4) / (1.8 + 7 * part * part);  // single ones at first, and then more
}

void Sounds::hear(Small what, double x, double y, const Rules& state) {
    if (!begun_) return;
    const int which = what == Small::kCrumb ? one_of(kCrumbs, kCrumbsEnd, last_crumb_) : what == Small::kCork ? kCork : what == Small::kSip ? kSip : kLastDrops + static_cast<int>(what) - static_cast<int>(Small::kDrop1);
    // A crumb that rolls in the storm has to come through it, and behind the hat the same one would be a stone.
    const double much = what == Small::kCrumb ? loud::kCrumb * (1 - 0.40 * hat_) : what == Small::kCork ? loud::kPop : what == Small::kSip ? loud::kThread : loud::kDrop;
    shot(which, much, x, y, state, what == Small::kCrumb ? rolls_.between(0.85, 1.2) : 1);
}

void Sounds::step(const Rules& state, double seconds, float gusts) {
    if (!made_.load(std::memory_order_acquire)) return;
    if (!begun_) begin();
    since_foot_ += seconds;
    hushed_ -= seconds;
    hush_ = louder(hush_, hushed_ > 0 ? 1 : 0, seconds, 0.05, 0.7);
    blow(seconds, state, gusts);
    burn(seconds, state);
    walk(state);
    fight(state);
    overhead(state);
    pass(seconds, state);
    lay_ear(seconds, state);
    sleep(seconds, state);
    heap(state);
    yard(seconds, state);
    crack(state);
    speak(state);
    sink(seconds, state);

    // The world goes with the picture. When the words say that she has died, there is nothing at all, and then the morning comes up slowly.
    double dark = 0;
    if (state.cut.kind == Cut::kFade) dark = clamp(std::min(state.cut.t, state.cut.hold + 1.2 - state.cut.t) / 0.6, 0, 1);
    const double least = state.story.at >= 8 ? 0 : 0.30;
    shown_ = louder(shown_, lerp(1, least, dark), seconds, state.autumn && state.cut.on() ? 0.9 : 0.45, 0.16);
    mixer.set_group_gain(kWindGroup, shown_ * (1 - 0.74 * lays_) * (1 - 0.5 * counts_) * (1 - 0.7 * hush_) * (1 - kWindLeaves * sinks_) * (1 - 0.65 * under_brim_), 1000 * seconds);
    mixer.set_group_gain(kFireGroup, shown_ * (1 - 0.74 * lays_), 1000 * seconds);
    mixer.set_group_gain(kStepGroup, shown_, 1000 * seconds);
    mixer.set_group_gain(kDeepGroup, shown_, 1000 * seconds);
}

void Sounds::rest(double seconds) {
    if (!begun_) return;
    shown_ = louder(shown_, 0.35, seconds, 0.2, 0.2);  // still there behind the page, so one hears what one sets in the options
    for (int one = kWindGroup; one < kGroups; one++) mixer.set_group_gain(one, shown_, 1000 * seconds);
}

}  // namespace reclaim
