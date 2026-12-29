// A film of a small one that could go with her, from the camera of the game, to look at and to throw away: small_one OUT.mp4 who=lee|few|heap|moods key=value ...
//   clock= (the hour, 0-1)  land=awake  walk= aside= (degrees: which way she goes, and where from there something lies)
//   wide= high=  x= y= (where she begins)  from= to= (seconds of the play)  still=2,6.5 (pictures of these seconds as OUT-2.png, and no film)
// RECLAIM_FILES is a copy of game/ with the bodies that engine/tools/models/living/small_kinds.py has made, and ffmpeg has to be there.
// The rules know nothing of the small one yet. What it does is written down here second by second, and only the wind, her walk and the land are the game's.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

#include "core/png.h"
#include "game/look/land_view.h"
#include "game/play/engine.h"
#include "system/window.h"
#include "view/hero_body.h"

using namespace beyond;
using reclaim::kPi;
using reclaim::Point;

namespace {

bool read_model(const std::string& path, std::vector<uint8_t>& to) {
    const char* const folder = std::getenv("RECLAIM_FILES");
    FILE* const file = std::fopen((std::string(folder ? folder : "game") + "/" + path).c_str(), "rb");
    if (!file) return false;
    std::fseek(file, 0, SEEK_END);
    to.resize(static_cast<size_t>(std::ftell(file)));
    std::rewind(file);
    const bool is_read = std::fread(to.data(), 1, to.size(), file) == to.size();
    std::fclose(file);
    return is_read;
}

double ease(double from, double to, double at) {
    const double t = std::clamp((at - from) / (to - from), 0.0, 1.0);
    return t * t * (3 - 2 * t);
}
double far(const Point& a, const Point& b) { return std::hypot(a.x - b.x, a.y - b.y); }
Point on(const Point& a, double dir, double much) { return {a.x + std::cos(dir) * much, a.y + std::sin(dir) * much}; }
double way(const Point& a, const Point& b) { return std::atan2(b.y - a.y, b.x - a.x); }
double nearer(double at, double to, double part) { return at + std::remainder(to - at, 2 * kPi) * part; }
double noise(int a, int b) { const double s = std::sin(a * 127.1 + b * 311.7) * 43758.5453; return s - std::floor(s); }
Quaternion about_y(double degrees) { const double h = degrees * kPi / 360; return {0, static_cast<float>(std::sin(h)), 0, static_cast<float>(std::cos(h))}; }
Quaternion about_x(double degrees) { const double h = degrees * kPi / 360; return {static_cast<float>(std::sin(h)), 0, 0, static_cast<float>(std::cos(h))}; }

// What both films share: what she does, what the wind does, and what lies on the way.
struct Play {
    double t = 0;
    Point her, thing;
    double wind = 0, strong = 0, dir = 0;  // dir: which way she goes
    bool walks = false;
    std::vector<Point> steps;  // where she has gone, the newest last
};
constexpr double kLull = 3.6, kComes = 8.4, kFinds = 10.4, kFright = 13.6, kStands = 13.95, kCalm = 16;

class Stands {
public:
    Stands(Graphics& graphics, int rows) : graphics_(graphics), rows_(rows) { type_.casts = type_.sorted = true, all_.reserve(400); }
    void begin() { all_.clear(), stands.clear(); }
    Living& put(const std::string& name, const Point& at, double up = 0, bool casts = true, double order = 0) {
        LivingKind& kind = kinds_[name];
        if (!kind.is_there() && !kind.open(graphics_, name, rows_)) printf("no body for %s\n", name.c_str()), std::exit(1);
        all_.push_back({});
        Living& living = all_.back();
        living.kind = &kind;
        living.pose.bones.resize(kind.body.bones.size());
        for (size_t i = 0; i < living.pose.bones.size(); i++) std::copy(std::begin(kind.body.bones[i].from), std::end(kind.body.bones[i].from), std::begin(living.pose.bones[i].at));
        Stand stand;
        stand.type = &type_, stand.living = &living;
        stand.instance = 9000 + static_cast<int>(all_.size());
        stand.x = stand.start.x = stand.middle = at.x, stand.y = stand.start.y = at.y;
        stand.level = kLevelUpper;
        stand.spot.y = stand.spot.foot = at.y + 2, stand.spot.order = at.y + 2 + order;
        stand.spot.z = up;
        stand.touch.x = at.x, stand.touch.y = at.y + 2, stand.touch.half = 4, stand.touch.air = stand.touch.parted = up;
        stand.casts = casts;
        stands.push_back(stand);
        return living;
    }
    std::vector<Stand> stands;

private:
    Graphics& graphics_;
    int rows_;
    ThingType type_;
    std::map<std::string, LivingKind> kinds_;
    std::vector<Living> all_;
};

// --- A small heap of sand -------------------------------------------------------------------------------------------------

// All that one can see of it. Angles are those of the land, 0 is east and a quarter of a turn is south.
struct HeapPose {
    double look = kPi / 2, eyes = kPi / 2, tail = 0;
    double tall = 0.85, flat = 0, reach = 0, pulls = 0, calm = 0, worn = 0, hop = 0, runs = 0, size = 1, clock = 0;
    double wide = 1, low = 0;                             // how large its eyes are, and so many degrees lower they look
    enum Eyes { kOpen, kGlad, kClosed } eye = kOpen;
    double droops = 0;                                    // of its arms
    bool carries = false, cheers = false;
    double line = 0.85;                                   // Lying low it is the land, and has none.
    Point lags;                                           // so far its foot is behind the rest of it
    struct Slide {
        double dir = 0, part = 2;                         // from 0 at its top to 1 at its foot
    } slides[3];
};

void put_heap(Stands& bodies, const Point& at, const HeapPose& how) {
    const bool is_low = how.flat > 0.25 || how.reach > 0.4;  // Then it hides nothing of it that one wants to see.
    for (const bool is_front : {false, true}) {
        Living& foot = bodies.put("heap_foot", {at.x + how.lags.x, at.y + how.lags.y}, 0, false, is_front && !is_low ? 0.6 : -0.6);
        foot.turned = is_front ? 0 : 180, foot.line = 0, foot.in_ground = true;
        foot.size = static_cast<float>(how.size * (1 + 0.28 * how.flat));
    }
    Living& one = bodies.put("heap", at);
    one.size = static_cast<float>(how.size), one.in_ground = true, one.line = static_cast<float>(how.line * (1 - std::min(1.0, how.flat * 1.2)));
    const auto set = [&](size_t bone, double x, double up, double z) {
        HeroPose::Bone& to = one.pose.bones[bone];
        to.at[0] = static_cast<float>(x), to.at[1] = static_cast<float>(up), to.at[2] = static_cast<float>(z);
    };
    const auto put = [&](size_t bone, double dir, double out, double up) { set(bone, std::cos(dir) * out, up, std::sin(dir) * out); };
    // Where it wants to go it leans, and what it cannot move it pulls with its whole back.
    const double tall = 0.62 + 0.42 * how.tall, effort = how.carries ? std::sin(how.clock * 19) * 0.1 : 0;
    const double lean = 0.4 + 2.2 * how.reach - 3.4 * how.pulls * how.reach + 0.9 * how.runs, top_out = lean + 0.8 * how.flat;
    const double breath = 0.16 * std::sin(how.clock * 2.6), top_up = (5.6 + how.hop * 0.8) * tall + how.hop * 2.2 - how.flat * 5.6 + breath * (1 - how.flat);
    put(1, how.look + kPi, 1.6 * how.flat, 2.1 + how.hop * 2 - how.flat * 3.7);
    put(2, how.look + effort, top_out, top_up);
    for (size_t i = 0; i < 3; i++) {
        const double back = static_cast<double>(i), sway = 0.2 * back * std::sin(how.clock * 7 - back * 1.1);
        put(3 + i, how.tail + sway * (1 - how.calm * 0.6), (3.3 + 4.1 * back) * (1 - 0.6 * how.calm) * (1 + 0.3 * how.worn), 2.1 - 0.5 * back + how.hop * 1.6 - how.flat * 1.4);
    }
    const double blown = how.tail + 0.25 * std::sin(how.clock * 6), bends = 3.9 * (1 - 0.75 * how.calm) + 1.2 * how.worn;  // The wind bends its crest.
    set(12, std::cos(how.look + effort) * top_out + std::cos(blown) * bends, top_up + 5.6 - 0.45 * bends - 2.8 * how.flat, std::sin(how.look + effort) * top_out + std::sin(blown) * bends);
    for (size_t i = 0; i < 3; i++) {
        const double part = how.slides[i].part;
        if (part >= 1) set(13 + i, 0, 1, 0);
        else put(13 + i, how.slides[i].dir, 2.2 + 2.6 * part, (top_up + 0.8) * (1 - part * part) + 0.4);
    }
    const double top_x = std::cos(how.look + effort) * top_out, top_z = std::sin(how.look + effort) * top_out;
    for (size_t side = 0; side < 2; side++) {
        const double s = side ? -1 : 1;
        // Its hands: at its sides, out to what it wants, or up under what it carries
        const bool is_near = std::cos(how.look) > 0 ? side == 1 : side == 0;  // the hand that we see
        const double reach = how.pulls > 0 || is_near ? how.reach : 0;  // It points with one of them, and pulls with both.
        const double wide = how.carries ? 1.2 : 1.45 - 0.75 * reach, out = how.carries ? 3.2 : 5.4 + 2.2 * reach + 0.8 * how.flat;
        const double up = how.carries ? top_up + 4.6 : how.cheers ? top_up + 1.6 + 1.2 * std::sin(how.clock * 9 + 1.6 * s) : std::max(3.2, top_up - 2) + 0.2 * reach - 2.6 * how.flat - 1.4 * how.droops;
        set(6 + side, top_x * 0.8 + std::cos(how.look - s * wide) * out, std::max(up, 0.6), top_z * 0.8 + std::sin(how.look - s * wide) * out);
        // An eye goes higher on it when it looks away from us, so one always sees where it looks.
        const double away = std::max(0.0, -std::sin(how.eyes)), high = (32 + 26 * away + 30 * how.flat - how.low + (how.eye == HeapPose::kGlad ? 6 : 0)) * kPi / 180, dir = how.eyes - s * (31 + 14 * away + 14 * how.flat) * kPi / 180;
        const Vector out_{std::cos(dir) * std::cos(high), std::sin(high), std::sin(dir) * std::cos(high)};
        const Quaternion faces = about_y(90 - dir * 180 / kPi) * about_x(-high * 180 / kPi);
        const auto over = [&](size_t bone, double from) {
            set(bone, top_x + out_.x * from, top_up + out_.y * from, top_z + out_.z * from);
            one.pose.bones[bone].turn = faces;
        };
        over(8 + side, how.eye == HeapPose::kOpen ? 2.85 + 0.45 * how.wide : 1);
        over(10 + side, how.eye == HeapPose::kOpen ? 1 : how.eye == HeapPose::kGlad ? 3.7 : 3.5);
        if (how.eye == HeapPose::kClosed) one.pose.bones[10 + side].turn = faces * Quaternion{0, 0, 1, 0};
    }
}

// --- The one in the lee ----------------------------------------------------------------------------------------------------

// It is a drift of sand. The wind draws its tail out of it and wears it down, so it stays where she stops the wind. Its wet side is where it looks.
class Lee {
public:
    explicit Lee(bool is_heap) : is_heap_(is_heap) {}  // the same one as a small heap with two pebbles for eyes, that can take hold of something
    bool holds() const { return carries_; }
    void step(const Play& play, double dt) {
        const double t = play.t;
        const double calm = 1 - std::clamp(play.strong * 1.6, 0.0, 1.0);
        const Point lee = on(play.her, play.wind, 14);
        Point to = lee;
        double look = play.walks ? play.dir : way(at_, play.her), swift = 9, tall = 0.85, flat = 0, most = 150;
        if (!is_there_) at_ = lee, is_there_ = true, look_ = look;
        if (t > kLull + 0.9 && t < kComes - 1.5) {  // Nobody blows. It goes where it never could: once around her, and far ahead.
            const double part = (t - kLull - 0.9) / (kComes - 2.4 - kLull), round = part * 2 * kPi * 1.25;
            to = {play.her.x + std::cos(round) * (24 + 10 * std::sin(round)), play.her.y + 8 + std::sin(round) * 30};
            tall = 1.25, look = way(at_, to), most = 130;
        } else if (t >= kComes - 1.5 && t < kComes) {  // It feels it before she does, and goes to where the lee will be.
            const double coming = 0;
            const bool feels = t < kComes - 0.95;
            to = feels ? at_ : Point{play.her.x + 14 * std::cos(coming + kPi), play.her.y};
            look = feels ? coming : coming, tall = feels ? 1.45 : 0.7, most = 190;
        } else if (t > kFinds && t < kFright) {  // Out, against the wind, and it makes itself long
            const double out = ease(kFinds + 0.5, kFinds + 1.6, t);
            const Point before = on(play.thing, way(play.thing, play.her), 15);
            to = {lee.x + (before.x - lee.x) * out, lee.y + (before.y - lee.y) * out};
            const bool asks = t > kFinds + 1.75 && t < kFinds + 2.35;
            look = asks ? way(at_, play.her) : way(at_, play.thing);
            tall = asks ? 1.2 : out > 0.8 ? 0.55 : 0.9;
            points_ += ((asks ? 0.0 : out > 0.5 ? 1.0 : 0.3) - points_) * std::min(1.0, dt * 10);
        } else if (t >= kFright && t < kCalm) {  // It is only ground, and lets the wind take it away.
            flat = 1, look = way(at_, play.thing), to = on(at_, play.wind, 30), most = t < kFright + 0.8 ? 95 : 0;
            if (is_heap_) to = at_, look = t < kFright + 1 ? way(at_, play.thing) + 0.5 : way(at_, play.her);  // It keeps hold of what it has found, and peeps.
        } else if (t >= kCalm) {  // She stands between it and the wind. So it comes.
            const bool waits = t < kCalm + 0.7 || (t > kCalm + 1.5 && t < kCalm + 2.0);
            flat = 1 - 0.3 * ease(kCalm, kCalm + 0.5, t) - 0.7 * ease(kCalm + 2.2, kCalm + 3.0, t);
            carries_ = is_heap_ && t < kCalm + 3.4;
            to = waits ? at_ : on(play.her, play.wind, is_heap_ ? 13 : 11), look = way(at_, play.her), most = is_heap_ ? 40 : 52, tall = t > kCalm + 2.6 ? 1.15 : 0.6;
        }
        if (is_heap_) {
            // What it wants for itself is a lee of its own. Wherever she stops it begins to build one, out of pebbles, against the wind that is there now.
            const double build = kLull + 1.1;
            const Point site{play.her.x + 30, play.her.y + 12};
            if (t > build && t < kComes - 1.5) {
                const int trip = std::min(static_cast<int>((t - build) / 0.92), 2);
                const double part = (t - build) / 0.92 - trip;
                if (trip == 0 && part < 0.05) site_ = site;
                const Point place{site_.x, site_.y - 4 + 4.2 * trip}, stock{site_.x - 6 + 15 * noise(trip, 5), site_.y + 25};
                stone_ = part > 0.45 && part < 0.93;
                to = part < 0.45 ? stock : on(place, 0, 6.5), most = 125, tall = 0.95, look = part > 0.8 ? way(at_, place) : way(at_, to);
                if (part >= 0.93 && static_cast<int>(wall_.size()) <= trip) wall_.push_back(place);
            } else {
                stone_ = false;
            }
            if (t >= kComes - 0.95 && t < kComes - 0.5) look = way(at_, play.her);
            if (t > kComes + 0.5 && t < kComes + 1.3) look = way(at_, site_);  // On the wrong side now
            double wide = 1;
            eye_ = HeapPose::kOpen;
            if ((t >= kComes - 1.5 && t < kComes - 0.95) || (t >= kFright && t < kCalm + 0.7)) wide = 1.6;
            if (t >= kFright && t < kFright + 0.7) eye_ = HeapPose::kClosed;
            if (t > kCalm + 3.4 || (t > kLull + 0.2 && t < kLull + 1)) eye_ = HeapPose::kGlad;
            wide_ += (wide - wide_) * std::min(1.0, dt * 14);
        }
        if (t <= kFinds || t >= kFright) points_ += -points_ * std::min(1.0, dt * 12);
        const double distance = far(at_, to), goes = std::min(distance * swift, most) * dt;
        if (is_heap_ && t > kCalm + 0.9 && t < kCalm + 3.4) look = way(at_, to);
        if (distance > 0.3) at_ = on(at_, way(at_, to), std::min(goes, distance));
        pace_ += (goes / dt - pace_) * std::min(1.0, dt * 8);
        const double shelter = std::clamp(1 - far(at_, lee) / 26, 0.0, 1.0), worn = play.strong * (1 - shelter);
        much_ = std::clamp(much_ + (shelter * 0.16 - worn * 0.15) * dt, 0.62, 1.0);
        worn_ = worn;
        look_ = nearer(look_, look, std::min(1.0, dt * (is_heap_ ? 6 : 9))), eyes_ = nearer(eyes_, look, std::min(1.0, dt * 18));  // First the eyes and then the rest
        // Its foot comes a little later than the rest of it, and what lies steep slides when it turns quickly or comes down hard.
        foot_ = been_.empty() ? at_ : Point{foot_.x + (at_.x - foot_.x) * std::min(1.0, dt * 14), foot_.y + (at_.y - foot_.y) * std::min(1.0, dt * 14)};
        been_.push_back(at_);
        for (HeapPose::Slide& one : slides_) one.part += dt / 0.42;
        steep_ += std::fabs(std::remainder(look_ - before_, 2 * kPi)) + pace_ * dt / 26, before_ = look_;
        if (steep_ > 0.7) {
            steep_ = 0;
            for (HeapPose::Slide& one : slides_) {
                if (one.part < 1) continue;
                one = {look_ + (noise(++count_, 21) < 0.5 ? 1 : -1) * (1.5 + 0.5 * noise(count_, 22)), 0};  // beside its face
                break;
            }
        }
        flat_ += (flat - flat_) * std::min(1.0, dt * 9), tall_ += (tall - tall_) * std::min(1.0, dt * 8);
        calm_ += (calm - calm_) * std::min(1.0, dt * 3);
        tail_ = nearer(tail_, play.wind, std::min(1.0, dt * 7));
        round_ += pace_ * dt / 15;
        // What it loses goes with the wind.
        due_ += (worn * 26 + 3 * play.strong) * dt;
        for (; due_ > 1; due_--) grains_.push_back({on(at_, tail_ + (noise(++count_, 1) - 0.5) * 1.5, 5), 1 + 5 * noise(count_, 2) * (1 - flat_), 0});
        for (Grain& one : grains_) one.at = on(one.at, play.wind + 0.4 * (noise(static_cast<int>(one.up * 1000), 3) - 0.5), 100 * play.strong * dt), one.t += dt, one.up = std::max(0.1, one.up - dt * 5);
        grains_.erase(std::remove_if(grains_.begin(), grains_.end(), [](const Grain& one) { return one.t > 0.75; }), grains_.end());
    }
    void show(Stands& bodies) const {
        if (is_heap_) return show_heap(bodies);
        Living& one = bodies.put("lee", at_);
        one.size = static_cast<float>(0.55 + 0.5 * much_);
        const double hop = std::fabs(std::sin(round_ * kPi)) * std::min(1.0, pace_ / 60) * (1 - flat_), squash = 1 + 0.16 * hop, tall = tall_ * squash;
        const auto put = [&](size_t bone, double dir, double out, double up) {
            HeroPose::Bone& to = one.pose.bones[bone];
            to.at[0] = static_cast<float>(std::cos(dir) * out), to.at[1] = static_cast<float>(up), to.at[2] = static_cast<float>(std::sin(dir) * out);
        };
        // Towards what it wants it leans, and flat it runs out to all sides.
        const double lean = 0.8 + 4.5 * points_ + 1.5 * std::min(1.0, pace_ / 90), down = flat_ * 5.6;
        const double top_out = lean * 1.3 + 4.2 * flat_, top_up = 9.4 * tall + hop * 2.6 - down * 1.5 - points_ * 3;
        put(1, look_, 1.5 * points_, 3 + hop * 2.4 - flat_ * 3.6);
        put(2, look_, lean * 0.55 + 1.8 * flat_, 6.4 * tall + hop * 2.4 - down - points_ * 1.6);
        put(3, look_, top_out, top_up);
        // How far the point is bent towards what it looks at, from the upright
        const double bent = (38 - 26 * calm_ * (1 - points_) * std::min(1.0, tall_) + 46 * points_ + 42 * flat_) * kPi / 180, long_ = 3.8 + 1.8 * points_;
        put(8, look_, top_out + std::sin(bent) * long_, top_up + std::cos(bent) * long_);
        // The tail lies downwind, and without a wind it is drawn in and follows.
        const double drawn = 1 - 0.55 * calm_, behind = calm_ > 0.5 && pace_ > 20 ? look_ + kPi : tail_;
        for (size_t i = 0; i < 4; i++) {
            const double out = (3.6 + 4.1 * static_cast<double>(i)) * drawn * (1 + 0.25 * points_ + 0.2 * worn_), sway = 0.16 * static_cast<double>(i) * std::sin(clock_() * 7 - static_cast<double>(i) * 1.1);
            put(4 + i, behind + sway * (1 - calm_ * 0.6), out, 2.5 - 0.55 * static_cast<double>(i) + hop - flat_ * 2);
        }
        for (const Grain& grain : grains_) bodies.put("grain", grain.at, grain.up, false).size = static_cast<float>(1.05 * (1 - grain.t / 0.9));
        ticks_++;
    }

    // Where the thing is while it carries it
    Point at() const { return at_; }
    double lifted() const { return 10 * std::min(1.0, tall_) + std::fabs(std::sin(round_ * kPi)) * 1.2; }

private:
    void show_heap(Stands& bodies) const {
        HeapPose pose;
        pose.look = look_, pose.eyes = eyes_, pose.tail = calm_ > 0.5 && pace_ > 20 ? look_ + kPi : tail_;
        pose.tall = tall_, pose.flat = flat_, pose.reach = points_, pose.pulls = points_ > 0.6 ? 0.5 + 0.5 * std::sin(clock_() * 8) : 0;
        pose.calm = calm_, pose.worn = worn_, pose.size = 0.72 + 0.34 * much_, pose.carries = carries_ || stone_, pose.runs = std::min(1.0, pace_ / 90);
        pose.hop = std::fabs(std::sin(round_ * kPi)) * std::min(1.0, pace_ / 60) * (1 - flat_);
        pose.wide = wide_, pose.eye = eye_;
        if (std::fmod(clock_() + 0.8, 2.7) < 0.12 && flat_ < 0.3) pose.eye = HeapPose::kClosed;
        pose.clock = clock_();
        pose.lags = {foot_.x - at_.x, foot_.y - at_.y};
        for (size_t i = 0; i < 3; i++) pose.slides[i] = slides_[i];
        put_heap(bodies, at_, pose);
        // Some of its sand stays behind and comes after it.
        for (int i = 1; i <= 14; i++) {
            const size_t ago = static_cast<size_t>(3 * i + static_cast<int>(6 * noise(i, 11)));
            if (ago >= been_.size()) break;
            const Point& from = been_[been_.size() - 1 - ago];
            if (far(from, at_) < 5.5) continue;
            Living& grain = bodies.put("grain", {from.x + 5 * (noise(i, 12) - 0.5), from.y + 4 * (noise(i, 13) - 0.5)}, 0, false, -0.5);
            grain.size = static_cast<float>(2.1 - 0.09 * i), grain.line = 0, grain.in_ground = true;
        }
        for (const Point& one : wall_) bodies.put("pebble", one, 0, false);
        if (stone_) bodies.put("pebble", at_, lifted() + 0.6, false);
        for (const Grain& grain : grains_) {
            Living& one = bodies.put("grain", grain.at, grain.up, false);
            one.size = static_cast<float>(1.4 * (1 - grain.t / 0.9)), one.line = 0, one.in_ground = true;
        }
        ticks_++;
    }
    struct Grain {
        Point at;
        double up, t;
    };
    double clock_() const { return static_cast<double>(ticks_) / 60; }
    Point at_;
    bool is_heap_, is_there_ = false, carries_ = false, stone_ = false;
    double wide_ = 1;
    HeapPose::Eyes eye_ = HeapPose::kOpen;
    std::vector<Point> wall_, been_;
    Point foot_;
    HeapPose::Slide slides_[3];
    double steep_ = 0, before_ = kPi / 2;
    Point site_;
    double eyes_ = kPi / 2, look_ = 0, tail_ = 0, flat_ = 0, tall_ = 0.85, points_ = 0, calm_ = 0, pace_ = 0, much_ = 1, worn_ = 0, round_ = 0, due_ = 0;
    int count_ = 0;
    mutable int ticks_ = 0;
    std::vector<Grain> grains_;
};

// --- The few ---------------------------------------------------------------------------------------------------------------

// Five pieces of one stone. Each looks with the side on which it broke, for that is where the others belong. When something frightens them they are a stone again.
class Few {
public:
    static constexpr int kAll = 5;
    void step(const Play& play, double dt) {
        const double t = play.t;
        const int least = 4;  // the smallest
        if (!is_there_) {
            for (int i = 0; i < kAll; i++) at_[i] = print(play, i), look_[i] = play.dir;
            is_there_ = true;
        }
        const Point heap = on(play.thing, way(play.thing, play.her), 22);
        for (int i = 0; i < kAll; i++) {
            const Point before = at_[i];
            Point to = print(play, i);
            double look = way(at_[i], i ? at_[i - 1] : play.her), most = 105, whole = 0;
            if (t > kLull + 0.6 && t < kComes) {  // No wind: the row comes apart. Each goes and looks at something else.
                const double own = 0.4 + 1.26 * i + 0.5 * std::sin(t * 0.8 + i), out = 20 + 9 * noise(i, 7);
                to = {play.her.x + std::cos(own) * out * 1.3, play.her.y + 7 + std::sin(own) * out};
                look = own + 0.7 * std::sin(t * 2.2 + i * 2), most = 60 + 25 * noise(i, 9);
            } else if (t >= kComes && t < kComes + 1.5) {  // The first gust throws the smallest over, and the others get into the wind before it.
                if (i == least) to = on(at_[i], play.wind, 20), most = t < kComes + 0.55 ? 70 : 0, look = play.wind;
                else to = on(at_[least], play.wind + kPi + 0.5 * (i - 1.5), 10), look = way(at_[i], at_[least]);
            } else if (t > kFinds && t < kFright) {  // One of them finds it and stays there. The others are the way to it.
                const double part = i == 2 ? 1 : i == 0 ? 0.24 : i == 1 ? 0.43 : i == 3 ? 0.62 : 0.81;
                const double begins = kFinds + (i == 2 ? 0.2 : 0.8 + 0.16 * i);
                if (t > begins) {
                    const Point end = on(play.thing, way(play.thing, play.her), 9);
                    to = {play.her.x + (end.x - play.her.x) * part, play.her.y + (end.y - play.her.y) * part}, look = way(at_[i], play.thing), most = 125;
                }
            } else if (t >= kFright && t < kCalm + 1.9) {  // A stone lies there. One was too far away, and the stone has a gap.
                whole = 1, to = heap, look = kPi / 2, most = 170;
                if (i == least) {
                    const bool lost = t < kCalm + 0.5;
                    whole = lost ? 0 : 1, most = lost ? (t < kFright + 0.7 ? 80 : 0) : 62;
                    if (lost) to = {heap.x - 46, heap.y + 22}, look = way(at_[i], heap);
                }
            } else if (t >= kCalm + 1.9) {  // And comes to her, all five around her feet.
                const double own = kPi * (0.12 + 0.19 * i);
                to = {play.her.x + std::cos(own) * 15, play.her.y + 3 + std::sin(own) * 12}, look = way(at_[i], play.her), most = t < kCalm + 2 + 0.12 * i ? 0 : 88;
            }
            const double distance = far(at_[i], to);
            const double goes = std::min({distance * 9, most}) * dt;
            if (distance > 0.4) at_[i] = on(at_[i], way(at_[i], to), std::min(goes, distance));
            pace_[i] += (far(before, at_[i]) / dt - pace_[i]) * std::min(1.0, dt * 12);
            if (whole > 0 || distance > 6) round_[i] += pace_[i] * dt / 9;
            else round_[i] += (std::round(round_[i]) - round_[i]) * std::min(1.0, dt * 8);
            if (t > kFinds + 0.9 && t < kFright && i == 2) round_[i] += dt * 2.2;  // It jumps where it is.
            // They keep out of each other's way, unless they are one.
            for (int j = 0; j < kAll; j++) {
                const double room = far(at_[i], at_[j]);
                if (j != i && whole <= 0 && room < 7.4 && room > 0.01) at_[i] = on(at_[i], way(at_[j], at_[i]), (7.4 - room) * 0.25);
            }
            look_[i] = nearer(look_[i], look, std::min(1.0, dt * 9));
            whole_[i] += ((whole > 0 && far(at_[i], heap) < 9 ? 1.0 : 0.0) - whole_[i]) * std::min(1.0, dt * 13);
            const bool fell = i == least && t > kComes + 0.1 && t < kComes + 1.15;
            fell_[i] += ((fell ? 1.0 : 0.0) - fell_[i]) * std::min(1.0, dt * 9);
        }
    }
    void show(Stands& bodies) const {
        // Where each lies in the stone, and which way its broken side looks there (0 is ahead, which is south), as in small_kinds.py
        constexpr double kSeeds[kAll][3] = {{-3.6, 4.4, 2.6}, {3.4, 5.2, 2.4}, {0.4, 4.4, -3.6}, {-4.2, 3.6, -2.2}, {4.6, 3, -1.8}};
        for (int i = 0; i < kAll; i++) {
            const double* const seed = kSeeds[i];
            const double hop = std::fabs(std::sin(round_[i] * kPi)) * (1 - whole_[i]), whole = whole_[i];
            Living& one = bodies.put("few" + std::to_string(i), at_[i], 0);
            one.size = 1.12f;
            HeroPose::Bone& piece = one.pose.bones[1];
            const double inward = std::atan2(-seed[2], -seed[0]);  // in the plane of the land
            const double turned = std::remainder(look_[i] - inward, 2 * kPi) * (1 - whole) * 180 / kPi;
            const double rocks = 13 * std::sin(round_[i] * 2 * kPi) * (1 - whole) - 95 * fell_[i];
            const double ahead = 90 - look_[i] * 180 / kPi;
            // First it is turned about the upright, then tipped over the way it looks.
            piece.turn = about_y(ahead) * about_x(rocks - 16 * (1 - whole)) * about_y(-ahead) * about_y(-turned);
            piece.at[0] = static_cast<float>(seed[0] * whole), piece.at[1] = static_cast<float>(seed[1] * whole + (3.4 + 3.6 * hop) * (1 - whole)), piece.at[2] = static_cast<float>(seed[2] * whole);
        }
    }

private:
    // In her prints, one behind the other
    static Point print(const Play& play, int i) {
        double left = 15 + 9.5 * i;
        for (size_t k = play.steps.size(); k-- > 1;) {
            const double long_ = far(play.steps[k], play.steps[k - 1]);
            if (long_ >= left) return on(play.steps[k], way(play.steps[k], play.steps[k - 1]), left);
            left -= long_;
        }
        return play.steps.front();
    }
    Point at_[kAll];
    bool is_there_ = false;
    double look_[kAll] = {}, pace_[kAll] = {}, round_[kAll] = {}, whole_[kAll] = {}, fell_[kAll] = {};
};

// At rest, curious, afraid, glad, "there", and asleep
HeapPose mood(int which, double clock) {
    HeapPose pose;
    pose.clock = clock + which;
    if (which == 1) pose.eyes = pose.look = 0.6, pose.tall = 1.4, pose.wide = 1.5;
    if (which == 2) pose.flat = 0.9, pose.wide = 1.6, pose.eyes = 2.2;
    if (which == 3) pose.eye = HeapPose::kGlad, pose.cheers = true, pose.tall = 1.2;
    if (which == 4) pose.eyes = pose.look = 0.8 * kPi, pose.tall = 1.1, pose.reach = 1, pose.worn = 1;
    if (which < 2) pose.slides[0] = {pose.look + 1.6, 0.5};
    if (which == 5) pose.flat = 0.75, pose.eye = HeapPose::kClosed, pose.droops = 1, pose.low = 8;
    return pose;
}

FILE* open_film(const std::string& path, const Size& size) {
    const std::string command = "ffmpeg -loglevel error -y -f rawvideo -pix_fmt rgba -s " + std::to_string(size.width) + "x" + std::to_string(size.height) + " -r 30 -i - -c:v libx264 -crf 18 -pix_fmt yuv420p -movflags +faststart \"" + path + "\"";
#ifdef _WIN32
    return _popen(command.c_str(), "wb");
#else
    return popen(command.c_str(), "w");
#endif
}

void close_film(FILE* film) {
#ifdef _WIN32
    _pclose(film);
#else
    pclose(film);
#endif
}

}  // namespace

int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0);
    if (argc < 2) return printf("small_one OUT.mp4 who=lee|few|heap key=value ...\n"), 1;
    std::map<std::string, std::string> given;
    for (int i = 2; i < argc; i++) {
        const std::string one = argv[i];
        const size_t at = one.find('=');
        if (at != std::string::npos) given[one.substr(0, at)] = one.substr(at + 1);
    }
    const auto number = [&](const char* key, double usual) { return given.count(key) ? std::atof(given[key].c_str()) : usual; };
    const std::string out = argv[1];
    const bool is_lee = given["who"] != "few";
    const Size size{static_cast<int>(number("wide", 1280)), static_cast<int>(number("high", 960))};
    std::vector<int> stills;
    for (std::string left = given["still"]; !left.empty();) {
        const size_t end = left.find(',');
        stills.push_back(static_cast<int>(std::lround(std::atof(left.c_str()) * 60)));
        left = end == std::string::npos ? "" : left.substr(end + 1);
    }
    Window window;
    Drawing drawing;
    WindowSettings settings;
    settings.title = "Reclaim", settings.full_screen = false, settings.width = size.width, settings.height = size.height, settings.hidden = true;
    std::string error;
    if (!window.open(settings, error)) return printf("window: %s\n", error.c_str()), 1;
    Engine engine(make_game(), drawing);
    if (!drawing.start(engine.game, Window::find_function, error, true)) return printf("drawing: %s\n", error.c_str()), 1;
    Graphics& graphics = drawing.graphics;
    HeroBody::set_files(read_model);

    const double walk = number("walk", 90) * kPi / 180, aside = walk + number("aside", -90) * kPi / 180;  // Which way she goes, and on which side of it something lies
    reclaim::Rules rules;
    rules.start_heath(given["land"] == "awake");
    rules.cut = {};
    rules.hero.x = number("x", 700), rules.hero.y = number("y", 420), rules.hero.dir = walk;
    rules.wind.a = rules.wind.to = 0, rules.wind.next = 1e9;
    const reclaim::Beast wolf = rules.wolves.empty() ? reclaim::Beast{} : rules.wolves.front();
    rules.wolves.clear(), rules.sleepers.clear(), rules.people.clear(), rules.sheep.clear(), rules.dog.there = false;

    ShaderSet shaders(graphics);
    reclaim::LandView view(engine.world, drawing, shaders);
    view.open(size, Quality::kFull);
    view.begin(rules);
    while (view.prepare(rules)) {}
    const int canvas = graphics.add_surface(size.width, size.height);
    Stands bodies(graphics, size.height);
    Play play;
    Lee lee(given["who"] == "heap");
    Few few;
    // She has already come some way, so there are prints behind her.
    for (int i = 40; i >= 0; i--) play.steps.push_back(on({rules.hero.x, rules.hero.y}, walk, -2.0 * i));
    FILE* const film = stills.empty() ? open_film(out, size) : nullptr;
    Pixels picture{size.width, size.height, std::vector<uint8_t>(static_cast<size_t>(size.width * size.height * 4))};
    const int first = static_cast<int>(number("from", 0) * 60), last = stills.empty() ? static_cast<int>(number("to", 20.5) * 60) : stills.back();
    if (given.count("clock")) rules.clock = number("clock", 0);
    const double hour = rules.clock;
    Point found, lies;  // what it finds, and where that lay
    for (int step = 0; step <= last; step++) {
        const double t = step / 60.0;
        reclaim::Wind& wind = rules.wind;
        if (step == static_cast<int>(kLull * 60)) wind.phase = reclaim::Wind::kLull, wind.t = 0, wind.to = kPi;
        if (wind.phase == reclaim::Wind::kLull && t < kComes) wind.t = std::min(wind.t, 4.0);
        if (step == static_cast<int>(kComes * 60)) wind.phase = reclaim::Wind::kComes, wind.a = kPi, wind.t = (rules.land.width - rules.hero.x) / 300 - 0.1, wind.strong = 0.95;
        reclaim::Input pressed;
        // She walks, stops a moment when the wind has gone, goes on, and stops when somebody is missing.
        const bool walks = given["who"] != "moods" && (t < kLull + 1 || (t > kComes + 1.3 && t < kFinds + 0.9) || (t > kFinds + 2.6 && t < kStands));
        if (walks) pressed.x = 0.5 * std::cos(walk), pressed.y = 0.5 * std::sin(walk);
        rules.step(1.0 / 60, pressed);
        rules.clock = hour;
        rules.hero.hp = reclaim::kHearts;
        if (step == static_cast<int>((kFinds - 0.1) * 60)) found = on(on({rules.hero.x, rules.hero.y}, walk, 48), aside, 50), lies = found;
        if (t > kStands + 0.4) rules.hero.dir = nearer(rules.hero.dir, is_lee ? kPi * 0.86 : way(play.her, on(found, way(found, play.her), 22)), 0.08);
        play.t = t, play.her = {rules.hero.x, rules.hero.y}, play.wind = wind.a, play.strong = rules.gust(rules.hero.x, rules.hero.y), play.walks = walks;
        play.dir = walk, play.thing = t < kFinds - 0.1 ? on(on({rules.hero.x, rules.hero.y}, walk, 48), aside, 50) : found;
        if (far(play.steps.back(), play.her) > 1.5) play.steps.push_back(play.her);
        is_lee ? lee.step(play, 1.0 / 60) : few.step(play, 1.0 / 60);

        reclaim::Rules shown = rules;
        if (t > kFinds - 0.2 && given["who"] != "moods") {  // What gets up is the wolf of the first sketch. The hollow has its own body on another branch.
            reclaim::Beast beast = wolf;
            beast.x = lies.x + 40 * std::cos(walk * 0.5 + aside * 0.5), beast.y = lies.y + 34 * std::sin(walk * 0.5 + aside * 0.5), beast.under = false;
            beast.state = t < kFright ? reclaim::Beast::kSleep : t < kCalm + 0.6 ? reclaim::Beast::kAlert : reclaim::Beast::kRest;
            beast.dir = way({beast.x, beast.y}, play.her), beast.t = t;
            shown.wolves = {beast};
        }
        bodies.begin();
        if (given["who"] == "moods") {
            for (int i = 0; i < 6; i++) put_heap(bodies, {rules.hero.x + 24 + 27.0 * (i % 3), rules.hero.y - 8 + 26.0 * (i / 3)}, mood(i, t));
        } else {
            is_lee ? lee.show(bodies) : few.show(bodies);
        }
        if (t > kFinds - 0.2 && given["who"] != "moods") {
            if (lee.holds()) found = on(lee.at(), 0, 1);
            else if (t > kCalm + 1) found = {lee.at().x + 3, lee.at().y + 8};
            bodies.put("find", play.thing, lee.holds() ? lee.lifted() : 0).size = given["who"] == "heap" ? 0.72f : 1.0f;
        }
        view.guests = bodies.stands;
        view.step(shown, 1.0 / 60);
        rules.events.clear();
        const bool is_wanted = film ? step >= first && step % 2 == 0 : std::find(stills.begin(), stills.end(), step) != stills.end();
        if (!is_wanted && step % 10) continue;  // The camera and the shadows want to keep up.
        graphics.set_target(canvas);
        graphics.clear(0xff000000);
        graphics.set_view(0, 0, static_cast<float>(size.width), static_cast<float>(size.height), {0, 0, size.width, size.height});
        view.draw(shown, {0, 0, static_cast<float>(size.width), static_cast<float>(size.height)});
        graphics.reset_target();
        if (!is_wanted) continue;
        graphics.read(canvas, {0, 0, size.width, size.height}, picture.rgba.data());
        for (size_t at = 3; at < picture.rgba.size(); at += 4) picture.rgba[at] = 255;
        if (film) {
            std::fwrite(picture.rgba.data(), 1, picture.rgba.size(), film);
        } else {
            char name[16];
            std::snprintf(name, sizeof name, "-%04.1f.png", t);
            const std::vector<uint8_t> bytes = write_png(picture);
            if (FILE* const file = std::fopen((out.substr(0, out.size() - 4) + name).c_str(), "wb")) std::fwrite(bytes.data(), 1, bytes.size(), file), std::fclose(file);
        }
    }
    if (film) close_film(film);
    printf("she is at %.0f %.0f\n", rules.hero.x, rules.hero.y);
    window.close();
    return 0;
}
