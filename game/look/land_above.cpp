// The land from straight above, tile by tile, for the map. It is the same scene with the same models, so whatever the land gets the map has, too.
#include "game/look/land_view.h"
#include "game/look/sky.h"

namespace reclaim {

using namespace beyond;

namespace {

// The eye. From there a crown hides what lies below it, and nothing leans: half a tile beside its middle something as high as a tree would lean by 5 pixels of the land
// if this were 3600, and the other way in the next tile, so that the two halves of a crown would not meet.
constexpr double kFarAway = 150000;
constexpr double kReaches = 96;   // so far from its foot something tall is still seen: a crown, or the roof of a house
constexpr int kAtOnce = 16;       // steps in which new shadows come. Nobody sees how these do

}  // namespace

void LandView::begin_above(const Size& pixels) {
    before_above_ = scene_.size();
    scene_.set_size(pixels);
}

bool LandView::prepare_above(const Rules& state) {
    const Sky sky = sky_of_map(state);
    above_lighting_.set_land(sky.noon, sky.hour, look_.x - Scene::kWidth / 2.0, look_.y - Scene::kHeight / 2.0, steps_, 1, 0);
    return above_shades_.prepare(above_lighting_);
}

Rectangle LandView::above() const { return {0, 0, static_cast<float>(scene_.camera.width()), static_cast<float>(scene_.camera.height())}; }

int LandView::draw_above(const Rules& state, double left, double top) {
    const Graphics::Settings before = graphics_.settings();
    const TiltedCamera::Sides sides = scene_.camera.sides();
    const Point look = look_;
    const double wide = scene_.camera.width(), high = scene_.camera.height();
    look_ = {left + wide / 2, top + high / 2};
    rooms_.stand_at(look_.x, look_.y);
    scene_.begin(look_.x - Scene::kWidth / 2.0, look_.y - Scene::kHeight / 2.0, 1);
    TiltedCamera::Shot eye;
    eye.x = look_.x, eye.y = look_.y;
    eye.away = kFarAway, eye.tilt = 0, eye.is_map = true;
    eye.width = wide, eye.height = high;
    eye.north = top - kReaches, eye.south = eye.crowns = top + high + kReaches;
    scene_.camera.take(eye);
    const Atlas& atlas = scene_.atlas;
    land_.follow(state, {atlas.x, atlas.y, atlas.x + static_cast<float>(atlas.part.width), atlas.y + static_cast<float>(atlas.part.height)});
    land_.lay_trees({static_cast<float>(left), static_cast<float>(top), static_cast<float>(left + wide), static_cast<float>(top + high)});
    land_.lay(scene_, state);
    effects_.begin(steps_, scene_.camera);
    stands_.clear();
    effects_.end(stands_, {}, steps_);
    const Sky sky = sky_of_map(state);
    above_lighting_.set_land(sky.noon, sky.hour, look_.x - Scene::kWidth / 2.0, look_.y - Scene::kHeight / 2.0, steps_, 1, 0);
    scene_.shades().change_places(above_shades_);
    scene_.shades().look_at_rooms(above_lighting_, kAtOnce);
    Scene::Contents contents{stands_, falls_, above_lighting_, stage_, effects_, steps_, false, {}};
    const int canvas = scene_.draw(contents);
    scene_.shades().change_places(above_shades_);
    graphics_.set_settings(before);
    graphics_.release_recordings();
    scene_.camera = TiltedCamera();
    scene_.camera.show_beside(sides);
    look_ = look;
    return canvas;
}

void LandView::end_above() {
    land_.raise_trees();
    scene_.set_size(before_above_);
}

}  // namespace reclaim
