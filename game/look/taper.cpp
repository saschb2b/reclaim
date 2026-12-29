#include "game/look/taper.h"

#include <algorithm>
#include <cmath>

#include "game/rules/blade.h"

namespace reclaim {

using namespace beyond;

namespace {

using Moment = HeroMoment;

// How many pictures the engine knows of each, and how many of them go by in a second
struct Pictures {
    int count;
    double each_second;
};
Pictures pictures_of(Moment::Act act) {
    switch (act) {
        case Moment::kWalk: return {8, 25};
        case Moment::kSword: return {14, 60};
        case Moment::kSwordSpin: return {13, 32};
        case Moment::kPush: return {3, 8};
        case Moment::kPickUp: return {3, 16};
        case Moment::kBoomerang: return {3, 8};
        case Moment::kRod: return {4, 16};
        case Moment::kPowder: return {5, 12};
        case Moment::kDead: return {3, 12};
        case Moment::kFalling: return {6, 6};
        case Moment::kDodge: return {36, 60};  // not drawings but steps of the rules
        default: return {1, 1};
    }
}
double length_of(Moment::Act act) {
    const Pictures all = pictures_of(act);
    return all.count / all.each_second;
}

constexpr double kSpringsBack = 1.4;           // So quickly the blade goes back from stone, on the way that it came.
constexpr double kShort = 0.017;              // One sees the blade stop where it was last seen on its way, before the skin and not in it.
constexpr double kThrown = 0.34, kThrownRound = 0.7, kThrownBack = 4;  // seconds, radians and pixels
constexpr double kSlides = 17;                 // of what is left of the way in a second
constexpr double kSteps = 3, kFarthest = 72;  // A shorter way than this is her own step, and a longer one is no shove: the lake has given her back

ThingType make_type() {
    ThingType type;
    type.armed = type.casts = type.sorted = type.hero = true;
    return type;
}

}  // namespace

void Taper::step(const Rules& state, double seconds) {
    // A blow that meets something holds her. From stone her blade comes back up, and she with it.
    if (state.hero.hit_stop <= 0) {
        const bool springs = springs_ && act_ == Moment::kSword;
        t_ = springs ? std::max(0.0, t_ - kSpringsBack * seconds) : t_ + seconds;
        if (springs && (thrown_ += seconds) > kThrown) t_ = lasts_, springs_ = false;
    }
    slides_.x *= std::exp(-kSlides * seconds), slides_.y *= std::exp(-kSlides * seconds);
    if (t_ >= lasts_) act_ = Moment::kNone;
    for (const Event& event : state.events) {
        const bool is_here = length(event.x - state.hero.x, event.y - state.hero.y) < 24;
        switch (event.kind) {
            case Event::kDull: if (event.blade) springs_ = true, thrown_ = 0, t_ = std::max(0.0, t_ - kShort), hard_ = {event.to_x, event.to_y}; break;
            case Event::kSweeps: springs_ = false, begin(Moment::kSword, length_of(Moment::kSword)); break;
            case Event::kThrows: {
                const bool is_ember = !state.shots.empty() && state.shots.back().kind == kEmber;
                begin(is_ember ? Moment::kRod : Moment::kBoomerang, is_ember ? 0.25 : 0.375);
                break;
            }
            case Event::kRolls: act_ = Moment::kNone; break;  // It cuts off whatever she did.
            case Event::kHurt: is_driven_ = false, begin(Moment::kHurt, 0.3); break;
            case Event::kGain: if (is_here) begin(Moment::kHoldingItem, 1.8); break;
            default: break;
        }
    }
    // The last step of a roll is this part of a walk (AFTER in taper_moves.py).
    constexpr double kUpIn = 0.125;
    if (state.hero.roll > 0 && !state.hero.flies) strides_ = kUpIn - state.hero.walked / Hero::kCycle;
    // The rules move her away from a hit in one step, with it or right after. One sees her being driven there.
    const Point back{was_.x - state.hero.x, was_.y - state.hero.y};
    if (const double far = length(back.x, back.y); act_ == Moment::kHurt && !is_driven_ && was_.x >= 0 && far > kSteps && far < kFarthest) {
        is_driven_ = true, slides_ = back, bitten_ = std::atan2(back.y, back.x);
    }
    was_ = {state.hero.x, state.hero.y};
    const double high = state.hero.flies ? 13 * smooth(0, 0.12, state.hero.roll) : 0;
    lift_ += (high - lift_) * std::min(1.0, seconds * 14);
}

// Her blade throws her back from something hard and lets her go again: from 0 to 1 and to 0
double Taper::is_thrown() const { return springs_ ? smooth(0, 0.05, thrown_) * (1 - smooth(0.13, kThrown, thrown_)) : 0; }

Point Taper::place(const Rules& state) const {
    const double back = act_ == Moment::kSword ? is_thrown() * kThrownBack : 0;
    return {state.hero.x + slides_.x - hard_.x * back, state.hero.y + slides_.y - hard_.y * back};
}

Moment Taper::moment(const Rules& state) const {
    const Hero& hero = state.hero;
    Moment shown;
    const Point at = place(state);
    shown.x = at.x, shown.y = at.y;
    // Whoever is bitten looks at what has done it, and is driven away from it when the two let go of each other.
    const double dir = act_ != Moment::kHurt ? hero.dir : is_driven_ ? bitten_ : hero.shove.x || hero.shove.y ? std::atan2(-hero.shove.y, -hero.shove.x) : hero.dir;
    const double thrown = act_ == Moment::kSword ? is_thrown() * kThrownRound * Blade::side(hero.dir) : 0;
    const double turned = 90 - (dir - thrown) * 180 / kPi;  // 0 to the south, 90 to the east
    shown.turned = turned;
    const double across = std::cos(dir), down = std::sin(dir);
    shown.way = std::fabs(across) > std::fabs(down) ? (across > 0 ? Moment::kRight : Moment::kLeft) : down > 0 ? Moment::kDown : Moment::kUp;
    shown.is_weak = hero.hp <= 1;
    shown.is_held = hero.hit_stop > 0, shown.at_once = act_ == Moment::kHurt;
    shown.ducks = hero.roll > 0 && !hero.flies ? 0 : is_safe(state);
    shown.listens = state.saying.there() || state.caption.there();
    double part = 0;  // of what she does
    if (state.dead > 0) {
        shown.act = Moment::kDead, part = std::min((2.2 - state.dead) / 0.6, 1.0);
    } else if (hero.flies) {
        shown.act = Moment::kHoldingItem2;  // Her coat is a sail, which she holds up with both hands.
    } else if (hero.roll > 0) {
        shown.act = Moment::kDodge, part = hero.roll_phase;
    } else if (act_ != Moment::kNone) {
        shown.act = act_, part = lasts_ > 0 ? t_ / lasts_ : 0;
    } else if (hero.laid > 0) {
        shown.act = Moment::kPowder, part = std::fmod(state.time / length_of(Moment::kPowder), 1);
    } else if (state.hold > 0) {
        shown.act = Moment::kPush, part = std::fmod(state.time / length_of(Moment::kPush), 1);
    } else if (hero.sits) {
        shown.act = Moment::kPickUp;  // down on her knees, at the fire
    } else if (hero.moves) {
        const double strides = hero.walked / Hero::kCycle + strides_;
        shown.act = Moment::kWalk, part = strides - std::floor(strides);
        shown.reach = static_cast<float>(hero.reach);
        shown.rise = 0.55f * (1 - shown.reach);  // less bend in her knees brings the hips up a little
    } else {
        shown.act = Moment::kStand;
    }
    const Pictures all = pictures_of(shown.act);
    shown.pictures = all.count;
    shown.picture = static_cast<float>(std::min(part * all.count, all.count - 0.001));
    return shown;
}

Stand Taper::stand(const Rules& state) const {
    static const ThingType kType = make_type();
    constexpr double kFeet = 2, kDeepest = 12, kBeside = 22;  // The middle between her feet is so far over the foot of the picture (figure_page.cpp).
    const Hero& hero = state.hero;
    const Point at = place(state);
    const double x = at.x, y = at.y;
    Stand stand;
    stand.type = &kType;
    stand.instance = 1;
    stand.hero = 0;
    stand.x = stand.start.x = stand.middle = x, stand.y = stand.start.y = y;
    stand.level = kLevelUpper;
    const double foot = y + kFeet;
    stand.spot.y = stand.spot.foot = stand.spot.order = foot;
    stand.spot.z = lift_ + state.land.height_at(x, y);
    stand.touch.x = x, stand.touch.y = foot, stand.touch.half = 7, stand.touch.air = stand.touch.parted = lift_;
    for (const Beast& old : state.old) {  // It is wide. Whoever fights at its side stands before it, with all of the blade.
        const bool is_beside = !old.under && old.z <= 0 && y > old.y - kBeside && y < old.y + 1 && length(x - old.x, y - old.y) < 80;
        if (is_beside) stand.spot.order = old.y + kFeet + 1;
    }
    stand.casts = true;
    const double deep = hero.roll > 0 || state.is_carried(hero.x, hero.y) ? 0 : state.depth_at(hero.x, hero.y);
    if (deep > 0.05) stand.wading = {std::min(deep * 15, kDeepest), hero.x, 8, Liquid::kBlue};
    stand.shown = moment(state);
    return stand;
}

}  // namespace reclaim
