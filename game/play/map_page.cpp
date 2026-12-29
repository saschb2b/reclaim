#include "game/play/map_page.h"

#include <algorithm>
#include <cmath>

#include "game/play/hand.h"
#include "game/play/page_foot.h"

namespace reclaim {

namespace {

constexpr double kNear = 0.34, kNearest = 0.62;  // when it opens, and how far one can go in. On a page that is 1080 high the second is two pixels for one of the land.
constexpr double kPush = 230, kZoom = 1.5;       // of the page in a second with the stick all the way over, and how many times e in a second
constexpr double kStarts = 12, kGlides = 7;      // how soon it moves and rests, and how soon it comes to a place that it rests beside
constexpr double kAt = 20;                       // so close to the middle a place says its name
constexpr double kSignHigh = 12.5, kLeastHigh = 22;  // of the page, and pixels of the screen

}  // namespace

bool MapPage::prepare(const Rules& state) {
    if (!map_.is_busy()) map_.begin(state, {state.hero.x, state.hero.y});
    return map_.step();
}

void MapPage::find_places(const Rules& state) {
    places_.clear();
    const auto add = [&](Sign sign, Point at, const char* name) {
        if (state.has_seen(at.x, at.y)) places_.push_back({sign, at, name});
    };
    if (state.is_home()) {
        add(Sign::kHome, {kHouse.x, kHouse.y}, "Her house");
        return;
    }
    add(Sign::kFlame, kFire, "The village");
    add(Sign::kFlame, kShelter, "The shelter");
    add(Sign::kSpiral, kSpring, state.garden ? "The garden" : "The stone");
    add(Sign::kSeed, kPod, "The island");
}

void MapPage::open(const Rules& state) {
    const Land& land = state.land;
    middle_ = {state.hero.x, state.hero.y};
    find_places(state);
    least_ = {static_cast<double>(land.width), static_cast<double>(land.height)}, most_ = {0, 0};
    for (size_t i = 0; i < state.seen.size(); i++) {
        if (!state.seen[i]) continue;
        const int cell = static_cast<int>(i);
        const double x = (cell % land.columns + 0.5) * kCell, y = (cell / land.columns + 0.5) * kCell;
        least_ = {std::min(least_.x, x), std::min(least_.y, y)}, most_ = {std::max(most_.x, x), std::max(most_.y, y)};
    }
    farthest_ = std::min(400.0 / land.width, 260.0 / land.height);  // all of it, above the buttons
    near_ = std::max(kNear, farthest_), nearest_ = std::max(kNearest, 1.6 * near_);
    moves_x_ = moves_y_ = zooms_ = name_ = 0;
    has_moved_ = false, at_ = -1;
    map_.begin(state, middle_);
    // An old sheet that is still right is shown at once and follows tile by tile. One of another land or without the water is not.
    if (!map_.is_whole()) while (map_.step()) {}
}

void MapPage::step(double seconds) {
    using Pad = beyond::Controllers;
    const auto& pad = devices_.controllers;
    const auto& keys = devices_.keyboard;
    const int slot = devices_.shows_controller() ? devices_.controller_in_hand() : -1;
    const auto held = [&](int button, int key, int other) { return pad.down(slot, Pad::kFirstButton + button) || keys.down(key) || (other && keys.down(other)); };
    const int across = held(15, 'D', 39) - held(14, 'A', 37), along = held(13, 'S', 40) - held(12, 'W', 38);
    const Point thumb = stick(pad, slot);
    double x = across || along ? across : thumb.x, y = across || along ? along : thumb.y;
    if (const double size = length(x, y); size > 1) x /= size, y /= size;
    const int zoom = held(5, 'R', 0) - held(4, 'Q', 0);

    const double soon = 1 - std::exp(-kStarts * seconds);
    moves_x_ += (x * kPush - moves_x_) * soon, moves_y_ += (y * kPush - moves_y_) * soon, zooms_ += (zoom * kZoom - zooms_) * soon;
    near_ = clamp(near_ * std::exp(zooms_ * seconds), farthest_, nearest_);
    middle_.x = clamp(middle_.x + moves_x_ * seconds / near_, least_.x, most_.x);
    middle_.y = clamp(middle_.y + moves_y_ * seconds / near_, least_.y, most_.y);

    int at = -1;
    double closest = kAt;
    for (size_t i = 0; i < places_.size(); i++) {
        const double far = length(places_[i].at.x - middle_.x, places_[i].at.y - middle_.y) * near_;
        if (far < closest) at = static_cast<int>(i), closest = far;
    }
    const bool pushes = x != 0 || y != 0;
    has_moved_ = has_moved_ || pushes;
    if (at >= 0 && has_moved_ && !pushes) {  // It comes to rest on a place, and not a little beside it.
        const Point to = places_[static_cast<size_t>(at)].at;
        const double much = 1 - std::exp(-kGlides * seconds);
        middle_.x += (to.x - middle_.x) * much, middle_.y += (to.y - middle_.y) * much;
    }
    if (at >= 0 && at == at_) name_ = std::min(1.0, name_ + seconds / 0.12);
    else if ((name_ -= seconds / 0.12) <= 0) at_ = at, name_ = 0;
}

void MapPage::draw(const Rules& state, int width, int height) {
    if (!map_.is_busy()) map_.go_on();
    for (int i = 0; i < 2; i++) map_.step();
    const PageSize page(width, height);
    const double near = near_ * page.s, side = std::max(kSignHigh * page.s, kLeastHigh);
    // What lies in the middle stands a little above that of the screen, for the buttons are below.
    const Point centre{page.w / 2, page.h / 2 - 5 * page.s};
    map_.draw({middle_.x, middle_.y + (page.h / 2 - centre.y) / near}, near, {width, height});
    const auto on_page = [&](Point at) { return Point{centre.x + (at.x - middle_.x) * near, centre.y + (at.y - middle_.y) * near}; };
    for (size_t i = 0; i < places_.size(); i++) {
        const Point at = on_page(places_[i].at);
        if (at.x < -side || at.x > page.w + side || at.y < -side) continue;
        const double light = 1 - smooth(page.h - 36 * page.s, page.h - 28 * page.s, at.y);  // The buttons are there.
        ink_.sign(places_[i].sign, at.x, at.y, side, 0, kWhite, light);
        if (static_cast<int>(i) == at_) ink_.write(Face::kHead, places_[i].name, at.x + side * 0.74, at.y, kSmall * page.s, kWhite, light * name_);
    }
    // Taper is the only colour, and lies over the signs.
    const Point her = on_page({state.hero.x, state.hero.y});
    ink_.sign(Sign::kHer, her.x, her.y, side * 1.05, state.hero.dir, kGold);
    draw_foot(ink_, page, {{Key::kBack}, "Back"}, {{{Key::kMove}, "Move"}, {{Key::kPrevious, Key::kNext}, "Zoom"}});
}

}  // namespace reclaim
