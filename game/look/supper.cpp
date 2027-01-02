// The evening when Taper is six: what Gran and she do at the table and at the bed, and whatever anybody has in their hands.
#include <algorithm>
#include <cmath>
#include <cstring>

#include "game/look/figures.h"

namespace reclaim {

using namespace beyond;

namespace {

using Supper = State::Supper;

double degrees_of(double dir) { return 90 - dir * 180 / kPi; }

// How a thing lies in a hand, from the bone of that hand (held_fit.py)
struct Grip {
    const char *thing, *hand;
    Quaternion turn;
    float at[3];
};
constexpr Grip kOpenPod{"pod", "hand_l", {-0.168f, 0.325f, 0.914f, -0.178f}, {-1.778f, -0.877f, 0.743f}};
constexpr Grip kFullPod{"full pod", "hand_r", {-0.361f, 0.878f, 0.060f, -0.308f}, {1.068f, -1.152f, 1.977f}};
constexpr Grip kPot{"pot", "hand_r", {0.465f, -0.056f, -0.271f, 0.841f}, {0.125f, -1.474f, 0.509f}};
constexpr Grip kLog{"log", "hand_l", {-0.328f, -0.266f, 0.769f, -0.480f}, {-1.410f, 0.863f, 2.984f}};
constexpr Grip kCup{"cup", "hand_l", {0.454f, -0.111f, 0.375f, 0.800f}, {-0.899f, -1.381f, -0.281f}};

// Where a bone is and how it is turned, in the frame of whoever it belongs to
struct Hand {
    Quaternion turn;
    Vector at;
};
Hand hand_of(const HeroBody& body, const HeroPose& pose, const char* name) {
    std::vector<float> rows;
    body.bend(pose, rows, {});
    const auto bone = static_cast<size_t>(std::max(body.bone(name), 0));
    const float *const row = &rows[12 * bone], *const at = body.bones[bone].at;
    const auto part = [&](size_t k) { return static_cast<double>(row[4 * k] * at[0] + row[4 * k + 1] * at[1] + row[4 * k + 2] * at[2] + row[4 * k + 3]); };
    Hand hand{{}, {part(0), part(1), part(2)}};
    for (int i = static_cast<int>(bone); i >= 0; i = body.bones[static_cast<size_t>(i)].parent) hand.turn = pose.bones[static_cast<size_t>(i)].turn * hand.turn;
    return hand;
}

Living::Holds held(const LivingKind& things, const Living& living, const Grip& grip) {
    const Hand hand = hand_of(living.kind->body, living.pose, grip.hand);
    const Quaternion way = hand.turn * Quaternion{grip.at[0], grip.at[1], grip.at[2], 0} * back(hand.turn);
    Living::Holds holds{&things, things.body.bone(grip.thing), hand.turn * grip.turn, {}};
    const double at[3] = {hand.at.x + static_cast<double>(way.x), hand.at.y + static_cast<double>(way.y), hand.at.z + static_cast<double>(way.z)};
    for (size_t k = 0; k < 3; k++) holds.at[k] = static_cast<float>(at[k]);
    return holds;
}

}  // namespace

// Table_moves.py and bed_moves.py have these movements, and how long each of them lasts.
Figures::Shown Figures::shown_at_supper(double dir, Supper::Gran does, double since) {
    Shown shown;
    shown.turned = degrees_of(dir), shown.half = 5, shown.over = 0.3;
    const auto once = [&](const char* name, double lasts) { shown.name = name, shown.lasts = lasts, shown.part = std::min(since / lasts, 1.0); };
    switch (does) {
    case Supper::kNothing:
    case Supper::kShells: shown.name = "shells"; break;
    case Supper::kStops: once("stops", Supper::kStopsFor), shown.over = 0.12; break;  // at once
    case Supper::kSetsDown: once("sets_down", Supper::kSetsDownFor); break;
    case Supper::kLaughs: shown.name = "amused"; break;
    case Supper::kTucks: once("tucks", Supper::kTucksFor); break;
    case Supper::kRests: shown.name = "rests"; break;
    case Supper::kLog: {  // The wood lies in the west and the fire in the north-east, and she turns while she carries.
        constexpr double kFromWood = 270, kToFire = 135, kFrom = 1.7, kTill = 2.7;
        once("log", Supper::kLogFor), shown.turned = lerp(kFromWood, kToFire, smooth(kFrom, kTill, since));
        break;
    }
    case Supper::kGazes: shown.name = "gazes", shown.over = 0.6; break;
    }
    return shown;
}

Figures::Shown Figures::shown_at_supper(double dir, Supper::Taper does, double since) {
    Shown shown;
    shown.turned = degrees_of(dir), shown.half = 0, shown.over = 0.35;
    const auto once = [&](const char* name, double lasts) { shown.name = name, shown.lasts = lasts, shown.part = std::min(since / lasts, 1.0); };
    switch (does) {
    case Supper::kIsUp:
    case Supper::kKneels: shown.name = "at_table"; break;
    case Supper::kSips: once("sips", Supper::kSipsFor); break;
    case Supper::kAsks: shown.name = "asks"; break;
    case Supper::kSnores: shown.name = "snores"; break;
    case Supper::kInBed: shown.name = "in_bed"; break;
    case Supper::kNods: once("nods", Supper::kNodsFor); break;
    case Supper::kSleeps: shown.name = "sleeps"; break;
    }
    return shown;
}

// What somebody holds goes where the hands are now, so it comes with them from one movement to the next (held.py has where a hand has it).
void Figures::hold(One& one, const Rules& state) const {
    Living& living = one.living;
    living.holds = {};
    const LivingKind& things = kinds_[kHeld];
    if (!living.kind || !things.is_there()) return;
    const Supper& supper = state.supper;
    if (one.kind == kYoung && supper.taper != Supper::kIsUp) {
        if (supper.taper <= Supper::kAsks && !state.tea.has_cup) living.holds[0] = held(things, living, kCup);
    } else if (one.kind == kYoung && state.basket) {
        const Vector middle = (hand_of(living.kind->body, living.pose, "hand_l").at + hand_of(living.kind->body, living.pose, "hand_r").at) * 0.5 + Vector{0, 0.33, 1.81};  // from her wrists to the middle of the rim
        living.holds[0] = {&things, things.body.bone("basket"), {}, {static_cast<float>(middle.x), static_cast<float>(middle.y), static_cast<float>(middle.z)}};
    } else if (one.kind == kHer) {
        const double since = supper.gran_for;
        switch (supper.gran) {
        case Supper::kShells: {  // The thumb opens it, the empty one flies to the others, and the next one is there.
            constexpr double kTossed = 0.40, kTaken = 0.66, kComes = 0.86;
            if (one.phase < kTossed || one.phase > kComes) living.holds[0] = held(things, living, kOpenPod);
            else if (one.phase > kTaken) living.holds[0] = held(things, living, kFullPod);
            break;
        }
        case Supper::kStops:  // The pod with its two beans stays in her left hand all the time.
            living.holds[0] = held(things, living, kOpenPod);
            if (since >= Supper::kTakesPot) living.holds[1] = held(things, living, kPot);
            break;
        case Supper::kSetsDown:
            living.holds[0] = held(things, living, kOpenPod);
            if (since < Supper::kPotStands) living.holds[1] = held(things, living, kPot);
            break;
        case Supper::kLaughs: living.holds[0] = held(things, living, kOpenPod); break;
        case Supper::kLog:
            if (since >= Supper::kLogTaken && since < Supper::kLogLies) living.holds[0] = held(things, living, kLog);
            break;
        default: break;
        }
    }
}

}  // namespace reclaim
