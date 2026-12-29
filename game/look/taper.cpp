#include "game/look/taper.h"

#include <algorithm>
#include <cmath>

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

ThingType make_type() {
    ThingType type;
    type.armed = type.casts = type.sorted = type.hero = true;
    return type;
}

}  // namespace

void Taper::step(const Rules& state, double seconds) {
    if (state.hero.hit_stop <= 0) t_ += seconds;  // A blow that meets something holds her.
    if (t_ >= lasts_) act_ = Moment::kNone;
    for (const Event& event : state.events) {
        const bool is_here = length(event.x - state.hero.x, event.y - state.hero.y) < 24;
        switch (event.kind) {
            case Event::kSweeps: begin(Moment::kSword, length_of(Moment::kSword)); break;
            case Event::kThrows: {
                const bool is_ember = !state.shots.empty() && state.shots.back().kind == kEmber;
                begin(is_ember ? Moment::kRod : Moment::kBoomerang, is_ember ? 0.25 : 0.375);
                break;
            }
            case Event::kRolls: act_ = Moment::kNone; break;  // It cuts off whatever she did.
            case Event::kHurt: begin(Moment::kHurt, 0.3); break;
            case Event::kGain: if (is_here) begin(Moment::kHoldingItem, 1.8); break;
            default: break;
        }
    }
    // The last step of a roll is this part of a walk (AFTER in taper_moves.py).
    constexpr double kUpIn = 0.125;
    if (state.hero.roll > 0 && !state.hero.flies) strides_ = kUpIn - state.hero.walked / Hero::kCycle;
    const double high = state.hero.flies ? 13 * smooth(0, 0.12, state.hero.roll) : 0;
    lift_ += (high - lift_) * std::min(1.0, seconds * 14);
}

Moment Taper::moment(const Rules& state) const {
    const Hero& hero = state.hero;
    Moment shown;
    shown.x = hero.x, shown.y = hero.y;
    const double turned = 90 - hero.dir * 180 / kPi;  // 0 to the south, 90 to the east
    shown.turned = turned;
    const double across = std::cos(hero.dir), down = std::sin(hero.dir);
    shown.way = std::fabs(across) > std::fabs(down) ? (across > 0 ? Moment::kRight : Moment::kLeft) : down > 0 ? Moment::kDown : Moment::kUp;
    shown.is_weak = hero.hp <= 1;
    shown.is_held = hero.hit_stop > 0;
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
    constexpr double kFeet = 2, kDeepest = 12;  // The middle between her feet is so far over the foot of the picture (figure_page.cpp).
    const Hero& hero = state.hero;
    Stand stand;
    stand.type = &kType;
    stand.instance = 1;
    stand.hero = 0;
    stand.x = stand.start.x = stand.middle = hero.x, stand.y = stand.start.y = hero.y;
    stand.level = kLevelUpper;
    const double foot = hero.y + kFeet;
    stand.spot.y = stand.spot.foot = stand.spot.order = foot;
    stand.spot.z = lift_ + state.land.height_at(hero.x, hero.y);
    stand.touch.x = hero.x, stand.touch.y = foot, stand.touch.half = 7, stand.touch.air = stand.touch.parted = lift_;
    stand.casts = true;
    // But not in a fire: there everybody has to see her and run.
    constexpr double kNearFire = 48;
    const bool is_in_fire = std::any_of(state.burning.begin(), state.burning.end(), [&](int cell) { return length(state.land.middle(cell).x - hero.x, state.land.middle(cell).y - hero.y) < kNearFire; });
    stand.blinks = !is_in_fire && hero.immune > 0 && state.dead <= 0 && std::fmod(state.time, 0.14) < 0.05;
    const double deep = hero.roll > 0 || state.is_carried(hero.x, hero.y) ? 0 : state.depth_at(hero.x, hero.y);
    if (deep > 0.05) stand.wading = {std::min(deep * 15, kDeepest), hero.x, 8, Liquid::kBlue};
    stand.shown = moment(state);
    return stand;
}

}  // namespace reclaim
