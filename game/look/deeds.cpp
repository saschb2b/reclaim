#include "game/look/deeds.h"

#include <algorithm>
#include <cmath>

#include "game/look/figures.h"
#include "game/look/pail_and_basket.h"
#include "game/look/small_things.h"
#include "game/look/stroke.h"

namespace reclaim {

using namespace beyond;

namespace {

constexpr Colour kSpark{1.25f, 0.92f, 0.42f}, kFlames{1.20f, 0.52f, 0.12f}, kWarm{1.0f, 0.50f, 0.16f};
constexpr Colour kStraw{0.72f, 0.60f, 0.30f}, kFresh{0.34f, 0.56f, 0.20f};
constexpr double kStoneSize = 2.7;
constexpr double kDrivenBack = 0.15;  // It drives her back for so many seconds, and her heels stir the ground up where she comes to a stop (taper.cpp).
constexpr double kSeat = 7, kJar = 10;  // So far around her, when she sits, and around the jar the grass lies flat, in pixels. Otherwise it hides the jar.
constexpr double kGetsUp = 0.8;         // and it takes so many seconds to stand again
constexpr int kEmbers = 100;  // lamps
constexpr int kBlade = 900;   // OwnEffects::band

float as_float(double value) { return static_cast<float>(value); }

double floor_of(const void* self, double x, double y) { return static_cast<const OwnEffects*>(self)->floor_at(x, y); }

bool is_grass(const Rules& state, double x, double y) {
    const int cell = state.land.at(x, y);
    return cell >= 0 && state.land.grass[static_cast<size_t>(cell)] > 0.2f;
}

}  // namespace

void Deeds::begin() {
    const uint32_t still = bodies_.still.version, moving = bodies_.moving.version, many = bodies_.many.version;
    *this = Deeds();
    bodies_.still.version = still + 1, bodies_.moving.version = moving + 1, bodies_.many.version = many + 1;
}

// It leaves her hand and comes down after its time.
double Deeds::lift_of(const Shot& shot) {
    const double part = clamp(shot.t / std::max(shot.lasts, 0.01), 0, 1), high = shot.kind == kThrow ? (shot.wind ? 7 : 15) : 13;
    return 11 * (1 - part) + 4 * high * part * (1 - part);
}

void Deeds::step(const Rules& state, const Figures& figures, double seconds) {
    if (stroke_ >= 0 && state.hero.hit_stop <= 0 && (stroke_ += seconds) > 0.6) stroke_ = -1;
    for (Told& told : events_) told.waits -= seconds;
    for (Mark& mark : marks_) mark.lies += seconds;
    marks_.erase(std::remove_if(marks_.begin(), marks_.end(), [](const Mark& mark) { return mark.lies > 9; }), marks_.end());
    blown_.walk(state, seconds);
    small_ = figures.small_one;
    if (small_) shed(*small_);
    const auto rests = [&](Rest& rest, bool is_there, const Point& at) {
        if (is_there) rest = {at, 1};
        else rest.much = std::max(rest.much - seconds / kGetsUp, 0.0);
    };
    rests(seat_, state.after_days.sits, {state.hero.x, state.hero.y});
    rests(jar_, state.jar.is_down && !state.at_bench, state.jar.at);
    for (const Event& event : state.events) {
        if (events_.size() < 200) {
            Told told;
            told.event = event, told.waits = event.kind == Event::kHurt ? kDrivenBack : 0;
            for (const Beast& wolf : state.wolves) {
                if (event.kind == Event::kHit && wolf.x == event.x && wolf.y == event.y) told.has_gap = figures.last_gap(wolf.number, told.gap);
            }
            events_.push_back(told);
        }
        if (event.kind == Event::kDull && event.blade) stroke_ = -1;  // It goes no further.
        if (event.kind == Event::kSweeps) {
            stroke_ = 0, stroke_dir_ = state.hero.dir;
            if (state.wet < 0.35) marks_.push_back({event.x, event.y, stroke_dir_, 0});
            if (marks_.size() > 8) marks_.erase(marks_.begin());
            blown_.sweep(event.x, event.y, state.hero.dir, Stroke::kReach + 6);
        }
        if (event.kind == Event::kKnock) {
            // It jumps on a little, the way it came, and lies there.
            Fallen stone;
            stone.at = {event.x, event.y, 0.4}, stone.size = kStoneSize;
            for (const Shot& shot : last_shots_) if (shot.kind == kThrow && length(shot.x - event.x, shot.y - event.y) < 16) stone.goes = {shot.across * 0.16, shot.down * 0.16, 44};
            stones_.push_back(stone);
            if (stones_.size() > 12) stones_.erase(stones_.begin());
        }
    }
    last_shots_ = state.shots;
    // A drink leaves small rings. They spread out from the wet side of the rim.
    for (const Beast& w : state.wolves) {
        if (w.trip != Beast::kShore || !w.drinks || w.state != Beast::kRest) continue;
        const double since = std::fmod(w.t, 1.8);
        for (int crest = 0; crest < 3; crest++) {
            const double after = since - 0.23 * crest;
            if (after < 0 || after >= seconds) continue;
            const double x = w.x + 22 * std::cos(w.dir), y = w.y + 22 * std::sin(w.dir);
            if (state.depth_at(x, y) > 0) drinks_.push_back({x, y, crest});
        }
    }
    for (const Ring& ring : state.rings) if (ring.t <= seconds * 1.5) rings_.push_back(ring);
    for (const Gust& gust : state.gusts) blown_.push(gust.x, gust.y, gust.r + 4, gust.across * 0.8, gust.down * 0.8);
    blown_.step(state, seconds);
    fires_.step(state, seconds);
    step_sods(state, seconds);
    for (Fallen& stone : stones_) {
        stone.lies += seconds;
        if (stone.goes.z == 0 && stone.at.z <= 0) continue;
        stone.goes.z -= 260 * seconds;
        const Vector to = stone.at + stone.goes * seconds;
        const int cell = state.land.at(to.x, to.y);
        if (cell >= 0 && !state.land.solid[static_cast<size_t>(cell)]) stone.at.x = to.x, stone.at.y = to.y;
        stone.at.z = to.z, stone.turned += length(stone.goes.x, stone.goes.y) * seconds / kStoneSize;
        if (stone.at.z > 0) continue;
        stone.at.z = 0;
        const bool is_done = stone.goes.z > -26;
        stone.goes = is_done ? Vector{} : Vector{stone.goes.x * 0.55, stone.goes.y * 0.55, -stone.goes.z * 0.42};
    }
    stones_.erase(std::remove_if(stones_.begin(), stones_.end(), [](const Fallen& stone) { return stone.lies > 30; }), stones_.end());
}

void Deeds::show(const Rules& state, Effects& effects) {
    Fx fx(effects);
    bodies_.moving.clear();
    bodies_.shades.clear();
    bodies_.weights.clear();
    for (const Told& told : events_) if (told.waits <= 0) answer(state, told, fx);
    events_.erase(std::remove_if(events_.begin(), events_.end(), [](const Told& told) { return told.waits <= 0; }), events_.end());
    for (const Ripple& drink : drinks_) {
        // Only the leading crest has a trough. The two behind it just catch the sky.
        constexpr float strength[] = {0.64f, 0.31f, 0.16f};
        const float blue = as_float(state.night());
        Particle ring = fx.at(drink.x, drink.y, 0.5);
        ring.shape = Particle::kRing, ring.light = Particle::kShines;
        ring.seed = drink.crest == 0 ? 32 : 0;
        ring.colour = ring.last = Colour{1.15f, 0.70f, 0.30f} * (1 - blue) + Colour{0.44f, 0.58f, 0.78f} * blue;
        // A ring grows thinner with age. Use its last, fine part and let the radius grow separately.
        ring.life = 420, ring.age = 342, ring.size = 1, ring.grows = 0.33f;
        ring.fades = 0.15f, ring.strength = strength[drink.crest];
        fx.add(ring);
    }
    drinks_.clear();
    for (const Ring& ring : rings_) {
        const Particle at = fx.at(ring.x, ring.y);
        fx.wave(at, as_float(ring.r), static_cast<int>(ring.lasts * 60), ring.hard ? 0.9f : 0.6f);
        fx.wave(at, as_float(ring.r * 0.62), static_cast<int>(ring.lasts * 60), ring.hard ? 0.6f : 0.34f, 7);
    }
    rings_.clear();
    show_stroke(state, fx);
    show_shots(state, fx);
    show_sods(state, fx);
    show_earth(state, fx);
    show_gusts(state, fx);
    show_growth(state, fx);
    show_leaves(state, fx);
    fires_.show(state, fx);
    show_talk(state, fx);
}

// The jar between two who talk, the empty stool at the fire, and the spark on a sleeve
void Deeds::show_talk(const Rules& state, Fx& fx) {
    const auto stands = [&](const Point& at, double half, auto&& add) {
        const size_t from = bodies_.moving.corners.size();
        LooseBodies::Body body;
        body.x = at.x, body.y = at.y, body.row = at.y + half * 0.6;
        add(Vector{at.x, at.y, fx.floor_at(at.x, at.y)}, bodies_.moving.corners);
        bodies_.moving.add(body, from);
        bodies_.shades.push_back({at.x + 0.8, at.y + 0.8, half * 1.25, half * 0.85, 0.5});
    };
    bodies_.weights.push_back({seat_.at.x, seat_.at.y, kSeat * seat_.much});
    bodies_.weights.push_back({jar_.at.x, jar_.at.y, kJar * jar_.much});
    if (state.jar.is_down && !state.at_bench) stands(state.jar.at, 3.3, add_jar);  // That on the table belongs to the room (her_room.cpp).
    if (Point at; state.stool_place(at)) stands(at, 5, add_stool);
    if (state.bucket.is_there) stands(state.bucket.at, Bucket::kHalf, [&](const Vector& at, auto& to) { add_bucket(state.bucket, at.z, to); });
    if (state.basket_stands && !state.basket) stands(state.basket_at, 4, [&](const Vector& at, auto& to) { add_bean_basket(at, 1.3, to); });
    const Talk::Step* const now = state.talk.now();
    if (!now || now->kind != Talk::Step::kBeats || state.talk.t > 0.6 * now->lasts) return;
    const Person& one = state.people[static_cast<size_t>(state.talk.who)];
    Particle spark = fx.at(one.x + 5 * std::cos(one.dir + 0.9), one.y + 5 * std::sin(one.dir + 0.9), 13, 3);
    fx.glow(spark, 5, kFlames, 0.6f);
    if (fx.passed() && fx.chance() < 0.3f) fx.ember(spark, kFlames, 0.4f);
}

// --- What has just happened --------------------------------------------------------------------------------------------

void Deeds::answer(const Rules& state, const Told& told, Fx& fx) {
    const Event& event = told.event;
    const Particle here = fx.at(event.x, event.y);
    switch (event.kind) {
    case Event::kFoot: {
        if (state.is_below(state.hero) && length(event.x - state.hero.x, event.y - state.hero.y) < 8) break;  // nobody sees it below the bridge
        const bool is_soft = !is_grass(state, event.x, event.y);
        fx.stir_up(here, 1, 5, is_soft ? 2.0f : 1.4f, is_soft ? 0.42f : 0.16f);
        if (is_soft) fx.crumbs(here, 1, 0.45f, 0.9f, 0.6f);
        break;
    }
    case Event::kWade: fx.drops(here, 5, 6, 5); break;
    case Event::kSplash: fx.splash(here, 11); break;
    case Event::kPlop: fx.splash(here, 8); break;
    case Event::kKnock:
        fx.stir_up(here, 6, 9, 1.9f, 0.5f);
        fx.crumbs(here, 5, 0.9f, 1.5f, 0.9f);
        break;
    case Event::kHiss:
        fx.drops(here, 5, 6, 7);
        for (int i = 0; i < 4; i++) fx.smoke(here, 3.4f, {0.92f, 0.95f, 0.98f}, 0.4f);
        break;
    case Event::kEmberFalls: {
        Particle at = here;
        at.z += 3;
        fx.flash(at, 13, 9, kFlames, 0.6f);
        fx.sparks(at, 9, 1.6f, kSpark);
        break;
    }
    case Event::kSparks: {
        // One that the wind takes from here to there
        for (int i = 0; i < 3; i++) {
            Particle spark = fx.at(event.x + static_cast<double>(fx.around(0, 5)), event.y + static_cast<double>(fx.around(0, 3)), 5);
            spark.shape = Particle::kStreak, spark.light = Particle::kShines;
            spark.colour = kSpark, spark.last = kFlames;
            spark.size = i ? 0.35f : 0.7f, spark.life = 34, spark.fades = 0.2f;
            spark.land_at(as_float(event.to_x) + fx.around(0, i ? 9.0f : 1.0f), as_float(event.to_y) + fx.around(0, i ? 6.0f : 1.0f), 1, i ? 30 : 26, 0.06f);
            fx.add(spark, i ? 0.6f : 1);
        }
        break;
    }
    case Event::kRolls: fx.stir_up(here, 6, 10, 2.0f, 0.42f); break;
    case Event::kGlides: fx.stir_up(here, 8, 15, 2.2f, 0.42f); break;
    case Event::kHeal: {
        Particle at = here;
        at.z += 8;
        fx.motes(at, 16, 9, {0.80f, 1.05f, 0.92f});
        for (int i = 0; i < 6; i++) fx.petal(at, 1.7f, {1.0f, 0.92f, 0.98f});
        break;
    }
    case Event::kHit: crumble(state, event, event.last_hit ? 1.6 : 1, fx), tear(state, told); break;
    case Event::kDull: crumble(state, event, 1, fx); break;
    case Event::kHurt: fx.stir_up(here, 8, 12, 2.6f, 0.5f); break;  // She is born, and not made of ground. It drives her back over it.
    case Event::kThud:
        if (fx.is_water(event.x, event.y)) fx.splash(here, 18);
        else fx.stir_up(here, 12, 16, 3.0f, 0.55f), fx.crumbs(here, 8, 1.1f, 1.6f, 1.0f);
        break;
    case Event::kTrickles: {  // over the near edge of the bridge, down into the bed, in three thin streams
        constexpr Colour kSand{1.05f, 0.90f, 0.64f};
        constexpr double kBefore = 40;  // pixels, so that they are in front of the arch
        constexpr int kGrains = 7;
        const Channel::Reach bed = state.land.channel.at(event.x, event.y);
        const Point along = bed.down;
        const double side = along.y < 0 ? -1 : 1, across = clamp(bed.across(event.x, event.y), -9, 9);  // over the bed and not over the road
        double x = bed.centre.x - along.y * across, y = bed.centre.y + along.x * across;
        for (int i = 0; i < 24 && state.land.bridge_at(x, y) == kPassage; i++) x += along.x * side * 2, y += along.y * side * 2;
        for (const double beside : {-7.0, 1.0, 6.0}) for (int i = 0; i < kGrains; i++) {
            Particle grain = fx.at(x - along.y * beside, y + along.x * beside, 0, kBefore);
            grain.x += fx.around(0, 0.7f), grain.y += fx.around(0, 0.5f);
            grain.z = static_cast<float>(state.land.deck) - 2;
            grain.shape = Particle::kStreak;
            grain.age = -2 * i;  // one after the other
            grain.up = -0.2f, grain.weight = 0.09f;
            grain.size = fx.between(0.35f, 0.7f), grain.life = 22, grain.fades = 0.2f;  // so long it falls
            grain.colour = grain.last = kSand * fx.between(0.75f, 1.15f);
            fx.add(grain);
        }
        break;
    }
    case Event::kScrape: fx.stir_up(here, 4, 8, 1.5f, 0.4f); break;
    case Event::kDigsIn:
    case Event::kRises: fx.stir_up(here, 8, 12, 2.2f, 0.5f); break;
    default: break;
    }
}

// --- The blade -----------------------------------------------------------------------------------------------------------

// One sees the blade itself as one sees what is fast: smeared over the way that it has come in the last few pictures, in the tone of its steel, and out to where it
// ends. It gives no light. Then all that lies there moves: dust rolls along with it, grass bends, and bare ground keeps the line of its point for a while.
void Deeds::show_blade(const Rules& state, double from, double to, Fx& fx) {
    constexpr double kFine = 0.10, kFrom = 9, kHigh = 3;
    Band& band = fx.band(kBlade);
    // Without any lamp near, steel has as much light as the sky gives.
    const float light = as_float(1 - 0.66 * state.night());
    band.kind = Band::kBlade, band.colour = Colour{0.60f, 0.61f, 0.60f} * light, band.hot = Colour{0.80f, 0.81f, 0.80f} * light;
    band.life = 11, band.strength = 1, band.covers = 0.85f;
    const int parts = std::max(static_cast<int>(std::ceil(std::fabs(to - from) / kFine)), 1);
    for (int i = band.nodes.empty() ? 0 : 1; i <= parts; i++) {
        const double part = static_cast<double>(i) / parts, angle = stroke_dir_ + lerp(from, to, part);
        const auto at = [&](double out) { return fx.at(state.hero.x + std::cos(angle) * out, state.hero.y + std::sin(angle) * out, kHigh, std::sin(angle) > 0 ? 3 : -8); };
        if (band.nodes.empty()) band.begin(at(kFrom), at(Stroke::kReach));
        else band.go_on(at(kFrom), at(Stroke::kReach), as_float(std::fabs(to - from) * Stroke::kReach / parts), as_float((1 - part) * fx.passed()));
    }
}

void Deeds::show_stroke(const Rules& state, Fx& fx) {
    for (const Mark& mark : marks_) {
        constexpr int kParts = 15;
        for (int i = 0; i < kParts; i++) {
            const double part = (i + 0.5) / kParts, angle = mark.dir - Stroke::side(mark.dir) * Stroke::kHalf * (1 - 2 * part), out = Stroke::kReach - 3.6 - 1.2 * hash(mark.x + i, mark.y, 361);
            const double much = smooth(0, 1, (mark.lies - Stroke::kWaits - Stroke::kLasts * part) * 14) * (1 - smooth(3, 9, mark.lies)) * std::sin(kPi * (0.12 + 0.76 * part));
            const double x = mark.x + std::cos(angle) * out, y = mark.y + std::sin(angle) * out * 0.92;
            if (much > 0 && !is_grass(state, x, y)) bodies_.shades.push_back({x, y, 4.4, 3.0, 0.15 * much});
        }
    }
    if (stroke_ < 0 || stroke_ > Stroke::kWaits + Stroke::kLasts + 0.03 || fx.passed() == 0) return;
    const double seconds = fx.passed() / 60.0, x = state.hero.x, y = state.hero.y;
    const double from = Stroke::angle(stroke_dir_, std::max(stroke_ - seconds, 0.0)), to = Stroke::angle(stroke_dir_, stroke_);
    const int parts = std::max(static_cast<int>(std::ceil(std::fabs(to - from) / 0.10)), 1);
    const bool is_wet = state.wet > 0.35;
    if (std::fabs(to - from) > 0.005) show_blade(state, from, to, fx);
    for (int i = 1; i <= parts && std::fabs(to - from) > 0.005; i++) {
        const double angle = stroke_dir_ + lerp(from, to, static_cast<double>(i) / parts), out = Stroke::kReach - 14 * static_cast<double>(fx.chance());
        const double there_x = x + std::cos(angle) * out, there_y = y + std::sin(angle) * out * 0.92, way = angle + Stroke::side(stroke_dir_) * 1.0;
        const Particle there = fx.at(there_x, there_y);
        if (fx.is_water(there_x, there_y)) {
            fx.drops(there, 2, 11, 6);
        } else if (is_grass(state, there_x, there_y)) {
            if (i % 2) continue;
            Particle blade = there;
            blade.z += 4, blade.up = fx.between(0.6f, 1.2f), blade.across = as_float(std::cos(way) * 0.9), blade.down = as_float(std::sin(way) * 0.9);
            fx.leaf(blade, fx.between(0.8f, 1.4f), state.is_home() || state.is_green(state.land.at(there_x, there_y)) ? kFresh : kStraw, true);
        } else if (is_wet) {
            fx.drops(there, 1, 9, 4);
        } else {
            fx.roll_dust(there, way, 9, fx.between(1.6f, 2.8f), 0.30f);
            Particle grain = there;
            grain.shape = Particle::kGrain, grain.size = fx.between(0.3f, 0.65f), grain.weight = 0.16f, grain.bounce = 0.3f, grain.life = 45, grain.fades = 0.3f;
            grain.across = as_float(std::cos(way)) * fx.between(0.8f, 2.0f), grain.down = as_float(std::sin(way)) * fx.between(0.7f, 1.6f), grain.up = fx.between(0.3f, 1.1f);
            grain.colour = grain.last = Colour{0.50f, 0.34f, 0.20f} * fx.between(0.8f, 1.2f);
            fx.add(grain, 0.7f);
        }
    }
    Stir cut;
    cut.kind = Stir::kCuts;
    cut.x = as_float(x), cut.y = as_float(y), cut.near = 5, cut.far = as_float(Stroke::kReach);
    cut.from = as_float(stroke_dir_ + from), cut.to = as_float(stroke_dir_ + to), cut.strength = 2.6f;
    fx.stir(cut);
}

// --- What flies ----------------------------------------------------------------------------------------------------------

void Deeds::show_shots(const Rules& state, Fx& fx) {
    int number = 0;
    for (const Shot& shot : state.shots) {
        const double z = fx.floor_at(shot.x, shot.y), high = lift_of(shot), way = std::atan2(shot.down, shot.across), speed = length(shot.across, shot.down);
        const Turn turn = turn_around({-std::sin(way), std::cos(way), 0}, shot.t * 14);
        const size_t from = bodies_.moving.corners.size();
        LooseBodies::Body body;
        body.x = shot.x, body.y = shot.y, body.row = shot.y + 3;
        if (shot.kind == kThrow) add_pebble({shot.x, shot.y, z + high + kStoneSize}, turn, kStoneSize, 0.6, bodies_.moving.corners);
        else add_coal({shot.x, shot.y, z + high + 1.5}, turn, 1.5, bodies_.moving.corners);
        bodies_.moving.add(body, from);
        bodies_.shades.push_back({shot.x, shot.y + 0.5, 3.2 + high * 0.05, 2.3 + high * 0.04, 0.5 - high * 0.008});
        Particle middle = fx.at(shot.x, shot.y, high + 2, 3);
        number++;
        if (shot.kind == kEmber) {
            fx.glow(middle, 8, kFlames, 0.55f);
            fx.lamp(kEmbers + number, middle, 62, kWarm, 1.5f);
            if (fx.passed() && fx.chance() < 0.45f) fx.ember(middle, kFlames, 0.5f);
        }
        if (!shot.wind || fx.passed() == 0) continue;
        // The wind has it: threads of air run beside it and dust rolls below it.
        for (int i = 0; i < 2; i++) {
            Particle thread = middle;
            thread.shape = Particle::kStreak, thread.light = Particle::kShines;
            const double aside = static_cast<double>(fx.around(0, 5));
            thread.x -= as_float(std::sin(way) * aside), thread.y += as_float(std::cos(way) * aside), thread.z += fx.around(0, 4);
            thread.across = as_float(shot.across / 60 * 0.75), thread.down = as_float(shot.down / 60 * 0.75);
            thread.size = 0.28f, thread.life = 14, thread.fades = 0.7f, thread.opens = 3, thread.strength = 0.5f;
            thread.colour = thread.last = {0.90f, 0.90f, 0.80f};
            fx.add(thread, 0.7f);
        }
        if (fx.every(3) && speed > 60) fx.roll_dust(fx.at(shot.x, shot.y), way, 10, 2.0f, 0.34f);
    }
    for (const Fallen& stone : stones_) {
        const double z = fx.floor_at(stone.at.x, stone.at.y), size = stone.size * (1 - smooth(28, 30, stone.lies));
        const size_t from = bodies_.moving.corners.size();
        LooseBodies::Body body;
        body.x = stone.at.x, body.y = stone.at.y, body.row = stone.at.y + 1;
        const double way = std::atan2(stone.goes.y, stone.goes.x);
        add_pebble({stone.at.x, stone.at.y, z + stone.at.z + size * 0.6}, turn_around({-std::sin(way), std::cos(way), 0}, stone.turned), size, 0.6, bodies_.moving.corners);
        bodies_.moving.add(body, from);
        bodies_.shades.push_back({stone.at.x + 0.5, stone.at.y + 0.6, size * 1.3, size * 0.9, 0.55});
    }
}

// A front of air that runs over the ground and drives before it what lies there.
void Deeds::show_gusts(const Rules& state, Fx& fx) {
    if (fx.passed() == 0) return;
    for (const Gust& gust : state.gusts) {
        const double way = std::atan2(gust.down, gust.across), speed = length(gust.across, gust.down);
        for (int i = fx.many(4); i > 0; i--) {
            // On the bow in front of it
            const double aside = static_cast<double>(fx.around(0, 1.15f)), x = gust.x + std::cos(way + aside) * gust.r, y = gust.y + std::sin(way + aside) * gust.r * 0.8;
            const Particle there = fx.at(x, y);
            if (fx.is_water(x, y)) {
                if (i == 1) fx.drops(there, 2, 8, 5);
            } else if (is_grass(state, x, y)) {
                Particle blade = there;
                blade.z += 4, blade.up = fx.between(0.5f, 1.3f), blade.across = as_float(gust.across / 60), blade.down = as_float(gust.down / 60);
                fx.leaf(blade, fx.between(1.0f, 1.9f), state.is_home() || state.is_green(state.land.at(x, y)) ? kFresh : kStraw, fx.chance() < 0.6f);
            } else {
                fx.roll_dust(there, way + aside * 0.5, as_float(speed * 0.16), 2.8f, 0.42f);
            }
            Particle thread = fx.at(x, y, 3 + 7 * static_cast<double>(fx.chance()), 4);
            thread.shape = Particle::kStreak, thread.light = Particle::kShines;
            thread.across = as_float(gust.across / 60), thread.down = as_float(gust.down / 60);
            thread.size = 0.22f, thread.life = 16, thread.opens = 5, thread.fades = 0.9f, thread.strength = 0.2f;
            thread.colour = thread.last = {0.80f, 0.76f, 0.64f};
            if (i == 1) fx.add(thread, 0.5f);
        }
        Stir air;
        air.kind = Stir::kBlows;
        air.x = as_float(gust.x), air.y = as_float(gust.y), air.far = as_float(gust.r + 6), air.strength = 3;
        fx.stir(air);
    }
}

// --- What grows, and what floats -----------------------------------------------------------------------------------------

void Deeds::show_growth(const Rules& state, Fx& fx) {
    const bool changed = growing_.follow(state.growth, floor_of, &fx);
    for (size_t i = 0; i < state.growth.size(); i++) {
        const Growth& one = state.growth[i];
        const double there = growing_.amount(i);
        if (one.lasts - one.t < 0.03) {
            const Particle at = fx.at(one.x, one.y);
            if (one.kind == Growth::kRaft) fx.drops(at, 5, 9, 6);
            else fx.crumbs(at, 4, 0.7f, 1.3f, 0.9f), fx.stir_up(at, 2, 8, 1.8f, 0.34f);
        }
        if (one.kind == Growth::kLily && there > 0.5) {
            const Particle heart = fx.at(one.x, one.y, 11, 2);
            fx.glow(heart, 7, {0.80f, 0.95f, 0.72f}, as_float(0.28 * there));
            if (fx.every(17, static_cast<int>(one.look * 17))) fx.motes(heart, 1, 6, {0.80f, 1.0f, 0.75f});
        }
        // Air comes up from between its leaves, and the water closes over them from the rim.
        if (const double wilts = one.kind == Growth::kRaft ? RaftEnd::of(one).wilts : 0; wilts > 0.1) {
            const int own = static_cast<int>(one.look * 60);
            if (fx.every(wilts > 0.6 ? 7 : 13, own)) {
                const double a = kTau * static_cast<double>(fx.chance()), far = one.r * (0.55 + 0.4 * static_cast<double>(fx.chance()));
                fx.foam(fx.at(one.x + std::cos(a) * far, one.y + std::sin(a) * far * 0.75), 2, 1.5f, 0.9f, 0.5f);
            }
            if (fx.every(38, own)) fx.wave(fx.at(one.x, one.y), as_float(one.r * 1.05), 50, as_float(0.14 + 0.16 * wilts));
        }
        if (one.kind != Growth::kRaft) bodies_.shades.push_back({one.x + 2, one.y + 1.5, one.r * 1.1 * there + 0.5, one.r * 0.62 * there + 0.5, 0.42 * there});
    }
    if (!changed) return;
    bodies_.still.clear();
    growing_.lay(bodies_.still);
}

void Deeds::show_leaves(const Rules& state, Fx& fx) {
    blown_.lay(bodies_.many, floor_of, &fx);
    blown_.build(bodies_, floor_of, &fx);
    for (const Leaf& leaf : state.leaves) {
        const size_t from = bodies_.moving.corners.size();
        LooseBodies::Body body;
        body.x = leaf.x, body.y = leaf.y, body.lies = body.is_land = true;
        add_pad(leaf, leaf.look * 1.9 + 0.12 * std::sin(state.time * 0.4 + leaf.look), bodies_.moving.corners);
        bodies_.moving.add(body, from);
        // Behind it the water closes.
        const double speed = length(leaf.across, leaf.down);
        if (speed > 12 && fx.every(16, leaf.look * 5)) fx.wave(fx.at(leaf.x - leaf.across / speed * leaf.r * 0.7, leaf.y - leaf.down / speed * leaf.r * 0.5), as_float(leaf.r * 0.9), 50, 0.28f);
    }
}

}  // namespace reclaim
