#include "game/look/land_view.h"

#include <algorithm>
#include <cmath>

#include "game/look/her_room.h"
#include "game/look/sky.h"
#include "game/look/trees.h"
#include "view/all_around.h"
#include "view/figure_page.h"
#include "view/wind.h"

namespace reclaim {

using namespace beyond;

namespace {

constexpr double kStepsEachSecond = 60;

// How high the land is around a place: a middle of what lies up to a third of a picture away
double broad_height(const Land& land, double x, double y) {
    constexpr int kSteps = 2;
    constexpr double kStep = 40;
    double sum = 0, all = 0;
    for (int down = -kSteps; down <= kSteps; down++) {
        for (int across = -kSteps; across <= kSteps; across++) {
            const double much = (kSteps + 1 - std::abs(across)) * (kSteps + 1 - std::abs(down));
            sum += much * land.height_at(clamp(x + across * kStep, 0, land.width), clamp(y + down * kStep, 0, land.height)), all += much;
        }
    }
    return sum / all;
}

}  // namespace

LandView::LandView(World& world, Drawing& drawing, ShaderSet& shaders)
    : graphics_(drawing.graphics), shaders_(shaders), rooms_(world, drawing.graphics), lighting_(world, rooms_), above_lighting_(world, rooms_), effects_(world, drawing, rooms_, lighting_),
      scene_(drawing.graphics, shaders, rooms_), above_shades_(drawing.graphics, rooms_, 1 << 28), lens_(drawing.graphics, shaders), land_(drawing.graphics, rooms_), figures_(drawing.graphics) {}

void LandView::open(const Size& shown, Quality quality, bool yard) {
    if (is_open_ && shown == shown_ && quality == quality_ && yard == yard_) return;
    yard_ = yard;
    closer_ = 1, attention_ = 0;
    const bool is_other = !is_open_ || quality != quality_;
    if (is_other) {
        close();
        quality_ = quality;
        shaders_.choose(quality);
        rooms_.use({is_full(quality), is_full(quality), quality == Quality::kSmallest});
    }
    shown_ = shown;
    AllAround::set(low_eye.is_wanted && low_eye.all_sides);
    if (low_eye.is_wanted) shaders_.see_around(), FigurePage::finest_around = low_eye.fine;
    shaders_.go_around(false);
    drawn_low_ = false;
    // The engine's own picture is 256 x 224. In a wider place the same camera shows more on both sides, and in a higher one more above and below.
    double part = std::min(static_cast<double>(shown.width) / Scene::kWidth, static_cast<double>(shown.height) / Scene::kHeight);
    // Keep the gate and bench in the same picture. A narrow window follows her a little way.
    if (yard) part = std::max(shown.height / 425., std::min(part, shown.width / 658.));
    const Size own{static_cast<int>(std::lround(Scene::kWidth * part)), static_cast<int>(std::lround(Scene::kHeight * part))};
    const Fitting fitting = fit_to(own, quality, steps_in(own));
    const Placing placing{shown, (shown.width - own.width) / 2, (shown.height - own.height) / 2, own};
    const TiltedCamera::Sides more = sides_of(placing, fitting.scene);
    const TiltedCamera::Sides most{more.left + slack.left, more.top + slack.top, more.right + slack.right, more.bottom + slack.bottom};
    usual_ = more;
    scene_.camera.show_beside(more);
    scene_.atlas.show_beside(most);
    most_ = most;
    rooms_.see_beside(most);
    if (is_other) {
        scene_.open(quality);
        effects_.open(quality, shaders_.noise());
    } else {
        scene_.fit_flat();
        lens_.close();
    }
    const auto pixels = [](double all, int of, double game) { return static_cast<int>(std::lround(all * of / game)); };
    scene_.set_size({pixels(scene_.camera.width(), fitting.scene.width, Scene::kWidth), pixels(scene_.camera.height(), fitting.scene.height, Scene::kHeight)});
    lens_.open(static_cast<int>(std::lround(scene_.camera.width())), static_cast<int>(std::lround(scene_.camera.height())));
    usual_size_ = scene_.size(), low_size_ = fit_to(shown, quality, steps_in(shown), true).scene;
    constexpr int kFinestSkin = 1201;  // as for a picture of so many rows
    scene_.choose_hero(0, Taper::kName, low_eye.is_wanted ? kFinestSkin : 0);
    if (is_other) figures_.open(scene_.size().height);
    is_open_ = true;
}

void LandView::draw_back(const TiltedCamera::Sides& more) {
    scene_.camera.show_beside({usual_.left + more.left, usual_.top + more.top, usual_.right + more.right, usual_.bottom + more.bottom});
}

void LandView::close() {
    if (!is_open_) return;
    first_uses_.stop();
    land_.clear();
    figures_.close();
    lighting_.clear();
    above_lighting_.clear();
    above_shades_.close();
    effects_.clear();
    scene_.close();
    lens_.close();
    is_open_ = is_ready_ = room_ready_ = false;
}

void LandView::begin(const Rules& state) {
    lighting_.clear();
    above_lighting_.clear();
    effects_.clear();
    scene_.shades().close();
    above_shades_.close();
    rooms_.turn(state.autumn ? late_autumn() : Season());
    land_.begin(state);
    // The first fire in the yard and the return of the water used to stop play.
    // These are the programs the walk first asked for between loading pictures.
    first_uses_.stop();
    first_draws_.clear();
    next_uses_ = FirstUses::kTitle;
    const auto add = [&](ShaderSet::Kind kind) {
        if (shaders_.has(kind)) first_draws_.push_back(shaders_[kind]);
    };
    if (state.is_home()) {
        for (const auto kind : {ShaderSet::kPrint, ShaderSet::kOutline, ShaderSet::kFireShadowFigure, ShaderSet::kRoamingShade,
                                ShaderSet::kFog, ShaderSet::kFireLine}) add(kind);
    } else {
        for (const auto kind : {ShaderSet::kFigure, ShaderSet::kRain, ShaderSet::kRill, ShaderSet::kShoreWide,
                                ShaderSet::kShoreAcross, ShaderSet::kShoreDown, ShaderSet::kShore}) add(kind);
    }
    // What the low eye has instead, so that nothing stops when it comes down.
    for (int kind = 0; low_eye.is_wanted && kind < ShaderSet::kKinds; kind++) {
        const int usual = shaders_[static_cast<ShaderSet::Kind>(kind)];
        shaders_.go_around(true);
        const int low = shaders_[static_cast<ShaderSet::Kind>(kind)];
        shaders_.go_around(false);
        if (low >= 0 && low != usual) first_draws_.push_back(low);
    }
    low_air_.begin(state.land);
    taper_.begin();
    deeds_.begin();
    snorer_ = {}, figures_.snorer = &snorer_;
    figures_.begin();
    is_ready_ = false, is_new_ = true, low_tried_ = 0;
    run_.begin(state.hero);
    drawn_ = steps_;
}

// Even a linked program can stall on its first draw. Try each recorded way of drawing it on a tiny surface.
// The two groups are those of the engine. A single land can use programs from both.
bool LandView::prepare_draws(bool home) {
    if (first_draws_.empty()) return false;
    for (const int shader : first_draws_) {
        if (graphics_.is_prepared(shader)) continue;
        graphics_.prepare_shader(shader);
        return true;
    }
    if (!first_uses_.work(quality_, next_uses_, first_draws_, 0)) {
        if (next_uses_ == FirstUses::kTitle) next_uses_ = FirstUses::kRooms;
        else {
            first_uses_.stop();
            first_draws_.clear();
            if (!home) prepare_shore();
        }
    }
    return true;
}

// Water draws its outline into alpha alone and its depths into RGB. Both use the plain program.
// Even with the shore programs ready, the first such draw can hold up the driver.
void LandView::prepare_shore() {
    const Graphics::Settings before = graphics_.settings();
    beyond::Water water(graphics_, shaders_, rooms_);
    Atlas atlas;
    atlas.part = {32, 32};
    atlas.above = {0, 0, 32, 32};
    water.open(atlas.part);
    water.begin(atlas, rooms_.version());
    water.add_pond(true, {8, 8, 24, 24}, Liquid::kBlue);
    water.draw(false);
    uint8_t pixel[4];
    graphics_.read(water.canvas(), {0, 0, 1, 1}, pixel);
    water.close();
    graphics_.set_settings(before);
}

bool LandView::prepare(const Rules& state, bool title) {
    return prepare_land(state) || (!title && state.is_home() && prepare_room()) || try_low(state);
}

bool LandView::prepare_room() {
    if (room_ready_) return false;
    if (first_draws_.empty()) {
        next_uses_ = FirstUses::kTitle;
        // She can first see the woman when the roof opens.
        scene_.living_programs(first_draws_);
        for (const auto kind : {ShaderSet::kSunbeam, ShaderSet::kSunPatch, ShaderSet::kStillInLight}) {
            if (shaders_.has(kind)) first_draws_.push_back(shaders_[kind]);
        }
        // The two lighter qualities use the outdoor programs in the house too.
        if (is_full(quality_)) {
            // The first reflection pass comes as soon as the roof starts to open.
            for (const auto kind : {ShaderSet::kMeadowMirrored, ShaderSet::kPlantMirrored, ShaderSet::kBodyMirrored}) {
                first_draws_.push_back(shaders_[kind]);
            }
            first_draws_.push_back(shaders_[ShaderSet::kRelief]);
            first_draws_.push_back(shaders_[ShaderSet::kBody]);
        }
    }
    prepare_draws(true);
    room_ready_ = first_draws_.empty();
    return !room_ready_;
}

bool LandView::prepare_land(const Rules& state) {
    if (land_.step()) return true;
    if (is_ready_) return false;
    if (prepare_draws(state.is_home())) return true;
    rooms_.stand_at(state.hero.x, state.hero.y);
    light(state, 1);
    if (scene_.shades().prepare(lighting_) || prepare_above(state) || scene_.prepare(scene_.size())) return true;
    is_ready_ = true;
    return false;
}

TiltedCamera::Point LandView::seen(double x, double y, double z) const {
    TiltedCamera::Point at = scene_.camera.project(x, y, z);
    at.x /= scene_.camera.width(), at.y /= scene_.camera.height();
    return at;
}

// --- What goes on --------------------------------------------------------------------------------------------------------

void LandView::step(const Rules& state, double seconds) {
    steps_++;
    if (state.cut.on()) run_.begin(state.hero);
    else run_.step(state.hero, seconds, state.hero.run > 0 && state.is_hunted());
    taper_.step(state, seconds);
    snorer_.step(state, seconds);
    figures_.step(state, seconds);
    deeds_.step(state, figures_, seconds);  // What a blow tears out flies from where it is missing now.
    // The shadows of the clouds go with the wind that everything else goes with.
    const Point way{std::cos(state.wind.a), std::sin(state.wind.a)};
    Clouds::is_own = true;
    const double speed = (6 + 16 * state.wind.strong) * seconds / static_cast<double>(kCloudsWide);
    Clouds::own.across = std::fmod(Clouds::own.across - static_cast<float>(way.x * speed), 3.0f), Clouds::own.down = std::fmod(Clouds::own.down - static_cast<float>(way.y * speed), 3.0f);  // The larger of their two pictures begins again after two, and the other one after three.
    beyond::Wind::across = static_cast<float>(way.x), beyond::Wind::down = static_cast<float>(way.y);
}

// She stays in the middle, a little less of what lies behind her is seen than of what is ahead, and beyond its borders nobody sees the land end.
void LandView::follow(const Rules& state, int passed) {
    constexpr double kRim = 12, kRises = 0.03;
    const TiltedCamera& camera = scene_.camera;
    // The camera climbs with the land and not with her: it takes the ground all around her, and follows it slowly. So a step leaves the picture as it is.
    const double here = state.land.height_at(state.hero.x, state.hero.y), broad = broad_height(state.land, state.hero.x, state.hero.y);
    if (is_new_ || is_ground_new_) ground_ = broad;
    is_ground_new_ = false;
    ground_ += (broad - ground_) * (1 - std::pow(1 - kRises, run_.climbing_steps(passed)));
    // What stands higher than that is seen over a place further north, by as much as the eye leans.
    constexpr double kLeans = beyond::TiltedCamera::kSine / beyond::TiltedCamera::kCosine;
    Point to{state.hero.x, state.hero.y - 10 - kLeans * (here - ground_)};
    if (state.cut.kind == Cut::kAwake) to = {state.cut.x, state.cut.y};
    else {
        const Point by = run_.offset(state.hero);
        to.x += by.x, to.y += by.y;
    }
    const TiltedCamera::Sides& more = camera.sides();
    const double wide = Scene::kWidth / 2 + more.left + kRim, high = Scene::kHeight / 2 + more.top;
    const auto within = [](double at, double least, double most) { return least > most ? (least + most) / 2 : clamp(at, least, most); };
    const auto inside = [&](Point p) {
        return Point{within(p.x, wide, state.land.width - wide), within(p.y, high + kRim, state.land.height - high - kRim / 2)};
    };
    if (yard_) {
        to = {clamp(493., to.x - wide + 88, to.x + wide - 92), clamp(264., to.y - high + 62, to.y + high - 65)};
        // Stay with the two of them between replies. Only a walk takes the view away.
        const Hero& h = state.hero;
        const bool seated = h.sits && (state.opening == State::kSwapped || state.autumn);
        const bool talking = state.talk.on() && state.talk.who >= 0 && size_t(state.talk.who) < state.people.size();
        if (seated && !state.hat.lifted && state.talk.which != Talk::kMyTurn) company_ = {h.x - 12, h.y - 14};
        else if (talking) {
            const auto& other = state.people[size_t(state.talk.who)];
            company_ = {(h.x + other.x) / 2, (h.y + other.y) / 2 - 10};
        } else if (state.autumn && !h.jar) company_ = {h.x, h.y - 10};
        const bool near = seated || talking || (state.autumn && !h.jar);
        if (is_new_ || (!near && length(h.x - company_.x, h.y - company_.y) > 250)) attention_ = near ? 1 : 0;
        if (near || h.moves) attention_ = clamp(attention_ + (near ? 1 : -1) * passed / 105., 0, 1);
        const double part = smooth(0, 1, attention_);
        closer_ = lerp(1, std::max(1.55, camera.width() / 460.), part);
        const double w = (wide - kRim) / closer_, d = high / closer_;
        const Point target{within(lerp(to.x, company_.x, part), w, state.land.width - w),
                           within(lerp(to.y, company_.y, part), d, state.land.height - d)};
        const double ease = is_new_ || !attention_ ? 1 : 1 - std::pow(0.90, passed);
        look_ = {lerp(look_.x, target.x, ease), lerp(look_.y, target.y, ease)};
        const Point room = Indoors::at(0, -64);
        const double in = smooth(0, 1, state.indoors.much);
        middle_ = {lerp(look_.x, room.x, in), lerp(look_.y, room.y, in)};
        closer_ = lerp(closer_, camera.width() / 270., in);
        is_new_ = false;
        return;
    }
    to = inside(to);
    if (is_new_) look_ = to, run_.place(to);
    is_new_ = false;
    if (state.cut.on()) {
        const double much = 1 - std::pow(1 - 0.055, passed);
        look_.x += (to.x - look_.x) * much, look_.y += (to.y - look_.y) * much;
        run_.place(look_);
    }
    else look_ = inside(run_.follow(look_, to, passed));
    // In her house the picture stands still. It goes there and back with her, from wherever it is.
    const Point room = Indoors::at(0, -64);
    const double in = smooth(0, 1, state.indoors.much);
    middle_ = {lerp(look_.x, room.x, in), lerp(look_.y, room.y, in)};
}

// Around the house it gets dark, as it does for whoever comes in from the light. What still moves out there is the wind.
void LandView::put_dark(const Rules& state) {
    const double much = smooth(0, 1, state.indoors.much);
    if (much <= 0) return;
    constexpr double kStep = 6, kRound = 5, kHigh = 31;
    constexpr double kSoft = 30, kMost = 0.93;
    const TiltedCamera& camera = scene_.camera;
    const Point back = Indoors::at(-Indoors::kHalf, -kHouse.deep), front = Indoors::at(Indoors::kHalf, 0);
    const double left = camera.project(back.x, back.y, kHigh).x, right = camera.project(front.x, back.y, kHigh).x, top = camera.project(back.x, back.y, kHigh).y, bottom = camera.project(back.x, front.y, 0).y;
    const auto dark = [&](double x, double y) {
        const double across = std::max({left + kRound - x, x - right + kRound, 0.0}), down = std::max({top + kRound - y, y - bottom + kRound, 0.0});
        return static_cast<uint32_t>(255 * much * kMost * smooth(kRound - 2, kRound + kSoft, length(across, down)));
    };
    const Graphics::Plain plain = graphics_.plain();
    constexpr uint32_t kColour = 0x0a0605;
    for (double y = 0; y < camera.height(); y += kStep) {
        for (double x = 0; x < camera.width(); x += kStep) {
            const double across[4] = {x, x + kStep, x + kStep, x}, along[4] = {y, y, y + kStep, y + kStep};
            uint32_t part[4];
            for (int i = 0; i < 4; i++) part[i] = dark(across[i], along[i]);
            if (!(part[0] | part[1] | part[2] | part[3])) continue;
            Vertex* const corner = graphics_.quads(1, plain.texture);
            for (int i = 0; i < 4; i++) corner[i] = {static_cast<float>(across[i]), static_cast<float>(along[i]), part[i] << 24 | kColour, plain.u, plain.v};
        }
    }
}

void LandView::light(const Rules& state, int passed) {
    Sky sky = sky_of(state);
    hour_ = sky.hour;
    sky.noon.clouds *= static_cast<float>(much_clouds_);
    // The lighter qualities light what stands at its corners alone, and the rim of a cloud would end at each wall. They keep faint ones without a rim.
    constexpr float kFaint = 0.24f;
    if (!beyond::is_full(quality_)) sky.noon.clouds = std::min(sky.noon.clouds, kFaint), sky.noon.clouds_single = 0;
    lighting_.guests = effects_.lamps();
    Heroes heroes;
    heroes.add(0, state.hero.x, state.hero.y);
    if (const SmallOne* const small = figures_.small_one; small && small->is_there && small->up > 0.5) heroes.add(1, small->x, small->y);  // The grass gives way to it as to her.
    lighting_.heroes = heroes;
    lighting_.inside = Hours::window(state, sky.hour);
    lighting_.set_land(sky.noon, sky.hour, middle_.x - Scene::kWidth / 2.0, middle_.y - Scene::kHeight / 2.0, steps_, passed);
}

void LandView::set_stands(const Rules& state) {
    stands_.clear();
    if (!state.hero.young) stands_.push_back(taper_.stand(state));
    figures_.add(state, stands_);
    if (drawn_low_) set_low();
    std::stable_sort(stands_.begin(), stands_.end(), [](const Stand& a, const Stand& b) { return a.level != b.level ? a.level < b.level : a.spot.order < b.spot.order; });
}

// The first picture with other programs can take seconds. So both eyes draw one while nobody sees it.
bool LandView::try_low(const Rules& state) {
    if (!low_eye.is_wanted || low_tried_ >= 3) return false;
    const double part = std::exchange(low_eye.part, low_tried_ == 1 ? 1 : 0);
    const int target = graphics_.target(), small = graphics_.add_surface(64, 36);
    graphics_.set_target(small);
    draw(state, {0, 0, 64, 36});
    uint8_t pixel[4];
    graphics_.read(small, {0, 0, 1, 1}, pixel);
    graphics_.set_target(target);
    graphics_.remove_texture(small);
    low_eye.part = part;
    // Nobody has seen these, so the first one that somebody sees is the first again.
    is_new_ = true, drawn_ = steps_;
    taper_.begin();
    return ++low_tried_ < 3;
}

// A figure is a picture that stands upright, and its foot is drawn two pixels before its middle. From above that is right. From low down it would float, so it comes
// towards the eye until one sees its foot where the ground is.
void LandView::set_low() {
    constexpr double kFeet = 2, kMost = 8;
    const TiltedCamera::Way eye = scene_.camera.eye(), ahead = scene_.camera.ahead();
    for (Stand& stand : stands_) {
        if (!stand.type->casts) continue;  // what lies flat
        const double far = (stand.middle - static_cast<double>(eye.x)) * static_cast<double>(ahead.x) + (stand.spot.y - static_cast<double>(eye.y)) * static_cast<double>(ahead.y);
        const double down = (static_cast<double>(eye.z) - stand.spot.z) / std::max(far, 1.0), nearer = clamp(kFeet / std::max(down, 0.05) - kFeet, 0, std::min(kMost, std::max(far, 0.0) * 0.3));
        stand.spot.aside -= nearer * static_cast<double>(ahead.x), stand.spot.y -= nearer * static_cast<double>(ahead.y);
    }
}

// Each of the two has a canvas and a lens of its own size, and the low one sees from all sides and by depths.
void LandView::go_low(bool low) {
    drawn_low_ = low;
    shaders_.go_around(low);
    scene_.set_size(low ? low_size_ : usual_size_, low);
    lens_.close();
    const double wide = low ? static_cast<double>(Scene::kHeight) * shown_.width / shown_.height : scene_.camera.width(), high = low ? Scene::kHeight : scene_.camera.height();
    lens_.open(static_cast<int>(std::lround(wide)), static_cast<int>(std::lround(high)));
    if (!low) scene_.atlas.show_beside(most_);
}

void LandView::take_low(const Rules& state) {
    game_view_ = scene_.camera;
    TiltedCamera::Follow eye = low_eye.at;
    eye.aspect = static_cast<double>(shown_.width) / shown_.height;  // A lighter quality may draw on fewer points across.
    eye.z += state.land.height_at(eye.x, eye.y);
    eye.west = 0, eye.north = 0, eye.east = state.land.width, eye.south = state.land.height;
    // The lightest quality has no dust. There the land ends before the first trees, and the plain goes on.
    if (!shaders_.has(ShaderSet::kAroundLens)) {
        constexpr double kAhead = 90;
        const double way = eye.turn * kPi / 180, x = eye.x + kAhead * std::sin(way), y = eye.y - kAhead * std::cos(way);
        if (std::cos(way) > 0.5) eye.north = std::max(eye.north, y);
        if (std::cos(way) < -0.5) eye.south = std::min(eye.south, y);
        if (std::sin(way) > 0.5) eye.east = std::min(eye.east, x);
        if (std::sin(way) < -0.5) eye.west = std::max(eye.west, x);
    }
    if (low_eye.part < 1) {
        TiltedCamera::Follow above = game_view_.as_follow(eye.aspect);
        above.wide = 1;  // That is for the narrow picture of the other game. Ours fills the window already.
        // First it comes nearer and then it sinks, so that it stays this side of the trees.
        const double sinks = above.down + (eye.down - above.down) * low_eye.part * low_eye.part;
        eye = TiltedCamera::between(above, eye, low_eye.part * (2 - low_eye.part));
        eye.down = sinks;
    }
    scene_.camera.take(eye);
    // What stands between the eye and this place would go. Nothing of a scene may, so it is the eye itself.
    const TiltedCamera::Way from = scene_.camera.eye();
    scene_.around_x = static_cast<double>(from.x), scene_.around_y = static_cast<double>(from.y), scene_.around_z = state.land.height_at(eye.x, eye.y);
}

// The sky goes up evenly from the hills, and these lie so far away that nothing of a scene moves them.
void LandView::draw_afar() {
    const TiltedCamera& camera = scene_.camera;
    const Graphics::Plain plain = graphics_.plain();
    graphics_.set_shader(-1);
    graphics_.set_blend_factors(2, 6, 1, 2);
    const auto packed = [](const Colour& of, double much) {
        const auto byte = [&](float part) { return static_cast<uint32_t>(std::lround(255 * clamp(static_cast<double>(part) * much, 0, 1))); };
        return 0xff000000u | byte(of.blue) << 16 | byte(of.green) << 8 | byte(of.red);
    };
    const auto four = [&](double left, double top, double right, double bottom, double right_top, double right_bottom, uint32_t above, uint32_t below) {
        Vertex* const corner = graphics_.quads(1, plain.texture);
        const double across[4] = {left, right, right, left}, down[4] = {top, right_top, right_bottom, bottom};
        for (int i = 0; i < 4; i++) corner[i] = {static_cast<float>(across[i]), static_cast<float>(down[i]), i < 2 ? above : below, plain.u, plain.v};
    };
    constexpr double kFar = 2600;
    constexpr int kColumns = 96, kRows = 12;
    const TiltedCamera::Way eye = camera.eye();
    const double turn = camera.turn() * kPi / 180, ahead_x = std::sin(turn), ahead_y = -std::cos(turn), wide = camera.width(), high = camera.height();
    const auto seen = [&](double aside, double up) {
        return camera.project(static_cast<double>(eye.x) + kFar * (ahead_x - ahead_y * aside), static_cast<double>(eye.y) + kFar * (ahead_y + ahead_x * aside), static_cast<double>(eye.z) + up);
    };
    const double horizon = seen(0, 0).y, top = seen(0, kFar * 0.55).y;
    const Colour low_light = hour_.horizon * 2.2f;
    const auto sky_at = [&](double y) { return mix(low_light, hour_.zenith, static_cast<float>(std::pow(clamp((horizon - y) / std::max(horizon - top, 1.0), 0, 1), 0.55))); };
    for (int i = 0; i < kRows; i++) {
        const double from = high * i / kRows, to = high * (i + 1) / kRows;
        four(0, from, wide, to, from, to, packed(sky_at(from), 1), packed(sky_at(to), 1));
    }
    const auto shines = [&](const Colour& of, double much) { return packed(of, much) & 0xffffffu; };  // It adds light and hides nothing.
    for (int i = 0; i < 1800; i++) {
        // Most of them are faint, and low over the hills the air takes them.
        const double rise = noise(i * 3.17, 9.1, 42), faint = noise(i * 2.7, 4.4, 44), aside = 6.4 * (noise(i * 7.31, 3.7, 41) - 0.5), size = high / 224 * (0.22 + 0.5 * std::pow(faint, 6));
        const TiltedCamera::Point at = seen(aside, kFar * (0.05 + 1.2 * rise));
        const uint32_t light = shines({1, 0.94f, 0.88f}, static_cast<double>(hour_.stars) * smooth(0, 0.3, rise) * (0.12 + 0.88 * std::pow(faint, 3)));
        four(at.x, at.y, at.x + size, at.y + size, at.y, at.y + size, light, light);
    }
    const uint32_t dark = packed(hour_.horizon, static_cast<double>(low_eye.dust_light)), plain_far = dark, plain_near = packed(hour_.horizon, 0.5);
    four(0, horizon, wide, high, horizon, high, plain_far, plain_near);
    const double across = 1.15 * wide / high * 0.5;
    const auto hill = [&](double aside) {
        const double way = camera.turn() / 57.3 + aside;
        return 150 + 90 * noise(way * 5 + 31, 2.2, 45) + 24 * noise(way * 17 + 11, 5.1, 46);
    };
    for (int i = 0; i < kColumns; i++) {
        const double a = across * (2.0 * i / kColumns - 1), b = across * (2.0 * (i + 1) / kColumns - 1);
        const TiltedCamera::Point left = seen(a, hill(a)), right = seen(b, hill(b));
        four(left.x, left.y, right.x, horizon + 0.3, right.y, horizon + 0.3, dark, dark);
    }
    // The fire of the camp, far in the west. The stars go, and this stays.
    const TiltedCamera::Point camp = seen(-0.37, 40);
    const auto glow = [&](double size, double much) {
        constexpr int kParts = 24;
        const auto fades = [](double x) { const double left = 1 - x * x; return left > 0 ? left * left : 0; };
        for (int row = 0; row < kParts; row++) for (int column = 0; column < kParts; column++) {
            const double x = (column + 0.5) * 2 / kParts - 1, one = 2 * size / kParts, left = camp.x + size * (column * 2.0 / kParts - 1);
            const auto at = [&](int of) { const double y = of * 2.0 / kParts - 1; return shines({1, 0.55f, 0.22f}, much * fades(std::sqrt(x * x + y * y))); };
            const double up = camp.y + size * (row * 2.0 / kParts - 1);
            four(left, up, left + one, up + one, up, up + one, at(row), at(row + 1));
        }
    };
    if (low_eye.camp && hour_.stars > 0) glow(high * 0.045, 0.35), glow(high * 0.006, 1);
    graphics_.set_blend_factors(5, 6, 1, 2);
}

// --- The picture ---------------------------------------------------------------------------------------------------------

void LandView::draw(const Rules& state, const Rectangle& to) {
    if (!is_open_) return;
    const Graphics::Settings before = graphics_.settings();
    const int passed = static_cast<int>(std::clamp<int64_t>(steps_ - drawn_, 0, 30));
    drawn_ = steps_;
    follow(state, passed);
    rooms_.stand_at(state.hero.x, state.hero.y);
    rooms_.turn(state.autumn ? late_autumn() : Season());
    const bool is_low = low_eye.is_wanted && low_eye.part > 0;
    if (drawn_low_) scene_.camera = game_view_;
    if (is_low != drawn_low_) go_low(is_low);
    scene_.camera.aim(0);
    constexpr double kNear = 1.5;
    scene_.camera.come_near({scene_.camera.width() / 2, scene_.camera.height() / 2, 1}, yard_ ? closer_ : lerp(1, kNear, smooth(0, 1, state.indoors.much)));
    scene_.camera.rise(ground_);
    if (is_low) {
        const int most = Atlas::around(is_full(quality_));
        scene_.begin_around({0, 0, static_cast<float>(state.land.width), static_cast<float>(state.land.height)}, {most, most}, middle_.x - Scene::kWidth / 2.0, middle_.y - Scene::kHeight / 2.0,
                            low_eye.at.x, low_eye.at.y, std::max(passed, 1));
        take_low(state);
    } else scene_.begin(middle_.x - Scene::kWidth / 2.0, middle_.y - Scene::kHeight / 2.0, std::max(passed, 1));
    const Atlas& atlas = scene_.atlas;
    const Rectangle seen{atlas.x, atlas.y, atlas.x + static_cast<float>(atlas.part.width), atlas.y + static_cast<float>(atlas.part.height)};
    land_.follow(state, seen);
    land_.lay(scene_, state);
    if (after) after("Land and camera");
    effects_.begin(steps_, scene_.camera);
    set_stands(state);
    deeds_.show(state, effects_);
    hearths_.show(state, effects_);
    effects_.end(stands_, lighting_.heroes, steps_);
    if (after) after("Figures and effects");
    light(state, passed);
    scene_.shades().look_at_rooms(lighting_, passed);
    if (steps_ % 2 == 0) scene_.shades().prepare(lighting_);  // those of the land around it, and of trees that have got their leaves
    else prepare_above(state);
    constexpr float kShades = 900;  // thousandths of a millisecond on a PC. Our day is short, so its shadows turn fast.
    scene_.shades().follow(kShades, false);
    if (after) after("Light and shadows");
    Scene::Contents contents{stands_, falls_, lighting_, stage_, effects_, steps_, false, lighting_.heroes};
    contents.last = lens_.blurred();
    contents.loose = &deeds_.bodies();
    if (is_low) contents.behind = {this, [](void* self) { static_cast<LandView*>(self)->draw_afar(); }};
    const int canvas = scene_.draw(contents);
    if (after) after("Scene");
    graphics_.set_settings(before);
    graphics_.set_target(canvas);
    const Size size = scene_.size();
    graphics_.set_view(0, 0, static_cast<float>(scene_.camera.width()), static_cast<float>(scene_.camera.height()), {0, 0, size.width, size.height});
    graphics_.set_blend_factors(5, 6, 1, 2);  // alpha keeps the rows of the picture
    const Sky sky = sky_of(state);
    if (over_the_edge) over_the_edge(sky.hour);
    low_air_.draw(graphics_, scene_.camera, state.land, sky.hour, much_air_ * static_cast<double>(sky.low) * (1 - state.rain), state.time, {state.hero.x, state.hero.y});
    put_dark(state);
    graphics_.reset_target();
    graphics_.set_settings(before);
    lens_.focus_on(over_the_edge ? beyond::Lens::Rows{0.05, 0.98, 0.34} : beyond::Lens::Rows{0.22, 0.86, 0.34});
    Lens::Sources from{canvas, scene_.camera, lighting_, stage_, steps_, 0.5};
    from.is_whole = true;
    if (is_low) {
        from.depths = scene_.depths(), from.blur = 0.25;
        from.air = hour_.horizon * low_eye.dust_light, from.far = {low_eye.dust_from, 1 / low_eye.dust_over, low_eye.dust_most * static_cast<float>(smooth(0.3, 1, low_eye.part))};
    }
    lens_.draw(from, to);
    graphics_.set_settings(before);
    graphics_.release_recordings();
    if (after) after("Lens");
}

}  // namespace reclaim
