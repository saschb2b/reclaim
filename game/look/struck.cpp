#include "game/look/struck.h"

#include <algorithm>
#include <cmath>

#include "game/rules/numbers.h"

namespace reclaim {

using namespace beyond;

namespace {

constexpr size_t kAround = 10, kRings = 4, kFirst = 1;  // the bones of its turf: ring above ring from its rim to its lip, and in each the first one is ahead (hollow.py)
constexpr double kSlides = 0.15, kComesBack = 0.30, kBreaks = 0.35, kFalls = 0.16, kLands = 0.25;

double way_of(size_t bone) { return static_cast<double>((bone - kFirst) % kAround) * kTau / static_cast<double>(kAround); }
size_t ring_of(size_t bone) { return (bone - kFirst) / kAround; }
size_t turf_of(const HeroPose& pose) { return std::min(pose.bones.size(), kFirst + kAround * kRings); }

// Starts quickly and ends slowly
double back_from(double part) { return std::pow(1 - clamp(part, 0, 1), 2.4); }

// How far its lip and what is loose are driven. They go on while the rest stands still, and come back too far.
double follows(const Blow& blow) {
    if (blow.after() < 0) return 0.6 + 0.6 * smooth(0, blow.still(), blow.since);
    const double part = clamp(blow.after() / (kSlides + kComesBack), 0, 1);
    return 1.2 * (1 - part) * std::cos(kTau * 0.75 * part);
}

// 1 while it lies flat after a fall
double flat(const Blow& blow) {
    if (blow.how != Blow::kLeaps || blow.after() < kFalls) return 0;
    const double part = (blow.after() - kFalls) / kLands;
    return part < 0.2 ? part / 0.2 : back_from((part - 0.2) / 0.8);
}

}  // namespace

double Blow::lasts() const { return how == kNone ? 0 : still() + (how == kLast ? kBreaks : how == kLeaps ? kFalls + kLands : kSlides + kComesBack); }

double Blow::leans() const { return how == kNone ? 0 : after() < 0 ? 1 : back_from(after() / (kSlides + kComesBack)); }

double Blow::high() const {
    const double part = clamp(after() / kFalls, 0, 1);
    return up * (1 - part * part);
}

Way in_body(const Way& land, double turned) {
    const double a = turned * kPi / 180;
    return {std::cos(a) * land.x - std::sin(a) * land.z, std::sin(a) * land.x + std::cos(a) * land.z};
}

void lean(const Blow& blow, double turned, HeroPose& pose) {
    constexpr double kMost = 0.46, kDents = 5.5, kNarrow = 0.3, kCarried = 0.035, kPivot = 0.62;
    constexpr double kGives[kRings] = {0.5, 1, 0.9, 0.4}, kLoose[kRings] = {0, 0.8, 2.4, 4.4};
    const double much = blow.leans(), loose = follows(blow), lies = flat(blow);
    const Way away = in_body(blow.away, turned), speed = in_body(blow.speed, turned);
    const size_t end = turf_of(pose);
    double middle = 0, far = 0;
    for (size_t i = kFirst; i < kFirst + kAround; i++) middle += (static_cast<double>(pose.bones[i].at[0]) * away.x + static_cast<double>(pose.bones[i].at[2]) * away.z) / static_cast<double>(kAround);
    for (size_t i = kFirst; i < kFirst + kAround; i++) far = std::max(far, static_cast<double>(pose.bones[i].at[0]) * away.x + static_cast<double>(pose.bones[i].at[2]) * away.z - middle);
    const double over = kMost * much, c = std::cos(over), s = std::sin(over), pivot = middle + kPivot * far;
    const Quaternion turn{static_cast<float>(away.z * std::sin(over / 2)), 0, static_cast<float>(-away.x * std::sin(over / 2)), static_cast<float>(std::cos(over / 2))};
    for (size_t i = kFirst; i < end; i++) {
        HeroPose::Bone& bone = pose.bones[i];
        const size_t ring = ring_of(i);
        const double side = -(std::sin(way_of(i)) * away.x + std::cos(way_of(i)) * away.z);  // 1 where the blade went in, -1 on the other side
        double x = static_cast<double>(bone.at[0]), y = static_cast<double>(bone.at[1]), z = static_cast<double>(bone.at[2]);
        // Pushed in there, and its lip thrown on
        const double in = kDents * kGives[ring] * std::exp((side - 1) / kNarrow) * much, on = kLoose[ring] * loose;
        x += away.x * (in + on) + speed.x * kCarried * loose * static_cast<double>(ring) / 3, z += away.z * (in + on) + speed.z * kCarried * loose * static_cast<double>(ring) / 3;
        y -= 0.3 * in;
        y *= 1 - 0.45 * lies, x += (x - away.x * middle) * 0.12 * lies, z += (z - away.z * middle) * 0.12 * lies;
        // And all of it over its far edge
        const double along = x * away.x + z * away.z - pivot, turned_along = along * c + y * s;
        y = y * c - along * s;
        x += away.x * (turned_along - along), z += away.z * (turned_along - along);
        bone.at[0] = static_cast<float>(x), bone.at[1] = static_cast<float>(y), bone.at[2] = static_cast<float>(z);
        bone.turn = turn * bone.turn;
    }
}

void come_apart(const Blow& blow, double turned, const HeroPose& heap, double spread, HeroPose& pose) {
    constexpr double kLate = 0.35, kShifts = 3.5, kLong = 0.16, kSinks = 0.25;
    if (heap.bones.size() != pose.bones.size()) return;
    const Way away = in_body(blow.away, turned);
    const double time = clamp(blow.after() / kBreaks, 0, 1);
    for (size_t i = kFirst; i < pose.bones.size(); i++) {
        HeroPose::Bone& bone = pose.bones[i];
        const HeroPose::Bone& to = heap.bones[i];
        const bool is_turf = i < turf_of(pose);
        const double side = is_turf ? -(std::sin(way_of(i)) * away.x + std::cos(way_of(i)) * away.z) : 0;
        // Its roof goes first where the blade went in, and all of it falls to the other side.
        const double part = clamp((time - kLate * (0.5 - 0.5 * side)) / (1 - kLate), 0, 1), falls = part * part, goes = part * (2 - part);
        const double along = static_cast<double>(to.at[0]) * away.x + static_cast<double>(to.at[2]) * away.z, more = spread * (kShifts + kLong * along);
        const double x = static_cast<double>(to.at[0]) + away.x * more, z = static_cast<double>(to.at[2]) + away.z * more;
        const double y = static_cast<double>(to.at[1]) * (1 - kSinks * spread * std::max(side, 0.0));
        const auto mix = [](float& from, double wish, double much) { from += static_cast<float>((wish - static_cast<double>(from)) * much); };
        mix(bone.at[0], x, goes), mix(bone.at[1], y, falls), mix(bone.at[2], z, goes);
        bone.turn = between(bone.turn, to.turn, static_cast<float>(goes));
    }
}

// --- What is missing ------------------------------------------------------------------------------------------------------------

namespace {

constexpr double kHigh = 1.45;  // in rings: a little below the middle between its rim and its lip

struct Between {
    size_t bone[4];
    double much[4];
};

Between place_of(double way) {
    const double at = std::remainder(way, kTau) / kTau * static_cast<double>(kAround) + static_cast<double>(kAround), part = at - std::floor(at), up = kHigh - 1;
    const size_t one = static_cast<size_t>(at) % kAround, two = (one + 1) % kAround, low = kFirst + kAround, high = low + kAround;
    return {{low + one, low + two, high + one, high + two}, {(1 - part) * (1 - up), part * (1 - up), (1 - part) * up, part * up}};
}

template <typename Bones>
Vector middle_of(const Bones& bones, double way) {
    const Between between = place_of(way);
    Vector at{0, 0, 0};
    for (size_t i = 0; i < 4; i++) {
        const float* const of = bones[between.bone[i]].at;
        at = at + Vector{static_cast<double>(of[0]), static_cast<double>(of[1]), static_cast<double>(of[2])} * between.much[i];
    }
    return at;
}

}  // namespace

Living::Gap gap_at(const HeroBody& body, const Way& from, const Way& eye, const std::vector<Living::Gap>& others) {
    constexpr double kWide = 3.4, kStep = 0.2, kFarthest = 1.4, kMouth = 0.85;
    const double way = std::atan2(from.x, from.z);
    Vector at = middle_of(body.bones, way);
    double best = -1, own = way;
    const double near_eye = std::remainder(std::atan2(eye.x, eye.z) - way, kTau) < 0 ? -1 : 1;
    // A second blow into the same side opens it further beside the first one. Below its mouth there is too little of it, so there it is the shoulder beside that.
    for (double aside = 0; aside <= kFarthest + 0.01 && best < kWide * 1.7; aside += kStep) {
        for (const double sign : {near_eye, -near_eye}) {
            if (std::fabs(std::remainder(way + sign * aside, kTau)) < kMouth) continue;
            const Vector there = middle_of(body.bones, way + sign * aside);
            double near = 1e9;
            for (const Living::Gap& other : others) near = std::min(near, std::hypot(std::hypot(there.x - static_cast<double>(other.at[0]), there.y - static_cast<double>(other.at[1])), there.z - static_cast<double>(other.at[2])));
            if (near > best) best = near, at = there, own = way + sign * aside;
        }
    }
    return {{static_cast<float>(at.x), static_cast<float>(at.y), static_cast<float>(at.z)}, static_cast<float>(kWide), static_cast<float>(own)};
}

Vector gap_in(const HeroBody& body, const HeroPose& pose, const Living::Gap& gap) {
    return pose.bones.size() == body.bones.size() ? middle_of(pose.bones, static_cast<double>(gap.way)) : Vector{0, 0, 0};
}

}  // namespace reclaim
