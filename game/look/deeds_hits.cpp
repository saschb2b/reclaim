// The others are made of the ground of their land (docs/GAME.md, What lives here). So a blow knocks some of that out of them: dry crumbs and dust, or wet lumps after
// the rain.
#include <algorithm>
#include <cmath>

#include "game/look/deeds.h"
#include "game/look/figures.h"
#include "game/look/small_things.h"
#include "game/look/stroke.h"

namespace reclaim {

using namespace beyond;

namespace {

constexpr Colour kPeat{0.27f, 0.18f, 0.115f}, kMud{0.23f, 0.155f, 0.10f}, kChips{0.70f, 0.66f, 0.58f};  // The dry ground is lighter than what comes out of them.
constexpr Colour kEarth{0.56f, 0.52f, 0.46f};  // that has dried on somebody
constexpr double kSoaked = 0.35;  // From so much rain on it holds together.
constexpr double kLies = 40;      // seconds, and then the land has it again

float as_float(double value) { return static_cast<float>(value); }

}  // namespace

// What a blow has driven, and in which way: that of the blade as long as one swings, and away from the one who threw something otherwise.
Vector Deeds::way_of(const Event& event) const {
    if (event.blade) {  // It goes on the way of the blade, out of the body and past it.
        const double side = Stroke::side(stroke_dir_);
        return {-event.to_y * side * 160 + event.to_x * 62, event.to_x * side * 160 + event.to_y * 62, 150};
    }
    return {event.to_x * 170, event.to_y * 170, 150};
}

// On the side from where the blow came, and never further out than the blade gets
Point Deeds::where_met(const Rules& state, const Event& event) const {
    const double far = length(event.x - state.hero.x, event.y - state.hero.y);
    if (event.blade && event.kind == Event::kDull) {  // where the edge stands now
        const Blade::Touch touch = Blade::touches(far, Rules::size_of(state.old.empty() ? Beast() : state.old.front()));
        const double way = std::atan2(event.to_y, event.to_x) - touch.before * Blade::side(stroke_dir_);
        return {state.hero.x + std::cos(way) * touch.out, state.hero.y + std::sin(way) * touch.out};
    }
    const double in = event.blade ? std::max(6.0, far - Stroke::kReach + 5) : 6;
    return {event.x - event.to_x * in, event.y - event.to_y * in};
}

// `much` is how hard it was, up to 1. Something that glances off stone only knocks chips and pale dust out, and they come back to where the blow came from.
void Deeds::crumble(const Rules& state, const Event& event, double much, Fx& fx) {
    const bool is_wet = state.wet > kSoaked || state.depth_at(event.x, event.y) > 0.02, is_dull = event.kind == Event::kDull;
    Vector blow = way_of(event);
    if (is_dull) blow = {-event.to_x * 120, -event.to_y * 120, 120};
    const Point met = where_met(state, event);
    // Whoever has a hard hide is wide. What comes off that flies before it, on the side from where the blow came.
    const Particle from = is_dull ? fx.at(met.x, met.y, 11, std::max(3.0, event.y + 4 - met.y)) : fx.at(met.x, met.y, 8, 3);
    const Colour colour = is_dull ? kChips : is_wet ? kMud : kPeat;
    for (int i = fx.many(as_float((is_dull ? 18 : is_wet ? 13 : 17) * much)); i > 0; i--) {
        Particle piece = from;
        const float fast = fx.between(0.25f, 1.15f), aside = fx.around(0, 0.55f);
        piece.x += fx.around(0, 3), piece.y += fx.around(0, 2), piece.z += fx.around(0, 4);
        piece.across = as_float(blow.x / 60) * fast * 0.62f - as_float(blow.y / 60) * aside * 0.5f;
        piece.down = as_float(blow.y / 60) * fast * 0.62f + as_float(blow.x / 60) * aside * 0.5f;
        piece.up = fx.between(0.5f, is_wet ? 1.6f : 2.1f);
        piece.weight = is_wet ? 0.22f : 0.17f, piece.bounce = is_wet ? 0.0f : 0.30f;  // Mud stays where it falls.
        piece.size = is_dull ? fx.between(0.5f, 1.5f) : fx.between(0.6f, 2.0f);
        piece.shape = piece.size > 0.6f ? Particle::kStone : Particle::kGrain;
        piece.seed = static_cast<uint8_t>(fx.between(0, 63)), piece.turn = fx.between(0, as_float(kTau)), piece.spin = fx.around(0, is_wet ? 0.15f : 0.35f);
        piece.life = static_cast<int>(fx.between(50, 95)), piece.fades = 0.25f;
        piece.shades = piece.size > 0.8f ? 0.42f : 0;
        piece.colour = piece.last = colour * fx.between(0.7f, 1.2f);
        fx.add(piece);
    }
    if (is_wet) return;
    Particle low = from;
    low.z -= 5;
    fx.roll_dust(low, std::atan2(blow.y, blow.x), as_float(12 * much), 3.2f, is_dull ? 0.55f : 0.42f);
    if (is_dull) fx.stir_up(low, 4, 7, 2.6f, 0.5f);
}

// One piece of turf for each blow, and all that is left with the last one.
void Deeds::tear(const Rules& state, const Told& told) {
    const Event& event = told.event;
    const Vector blow = way_of(event);
    const Point met = where_met(state, event);
    const int pieces = event.last_hit ? 4 : 1, now = static_cast<int>(state.time * 61);
    for (int i = 0; i < pieces; i++) {
        const double look = hash(event.x + i * 7, event.y, now), other = hash(event.y, event.x + i, now + 5), aside = pieces > 1 ? (i - 1.5) * 0.5 : (look - 0.5) * 0.3;
        const double across = blow.x * std::cos(aside) - blow.y * std::sin(aside), down = blow.x * std::sin(aside) + blow.y * std::cos(aside), hard = 0.36 + 0.14 * other;
        Sod sod;
        sod.at = told.has_gap ? told.gap : Vector{met.x, met.y, 11};
        sod.at.z = std::max(2.0, sod.at.z);
        sod.goes = {across * hard, down * hard, 78 + 26 * look};
        sod.axis = unit(Vector{-down, across, 0});  // Its top goes first.
        sod.size = pieces > 1 ? 3.6 + 1.4 * other : 3.5 + 0.3 * other, sod.look = look, sod.spins = 8 + 4 * other;
        sods_.push_back(sod);
    }
    constexpr size_t kMost = 24;
    if (sods_.size() > kMost) sods_.erase(sods_.begin(), sods_.begin() + static_cast<std::ptrdiff_t>(sods_.size() - kMost));
}

void Deeds::step_sods(const Rules& state, double seconds) {
    for (Sod& sod : sods_) {
        sod.lies += seconds;
        if (sod.goes.z == 0 && sod.at.z <= 0) {  // It comes to rest with its roots up.
            const double rests = kPi * (2 * std::round((sod.turned / kPi - 1) / 2) + 1);
            sod.turned += (rests - sod.turned) * std::min(1.0, seconds * 16);
            continue;
        }
        sod.goes.z -= 300 * seconds;
        const Vector to = sod.at + sod.goes * seconds;
        const int cell = state.land.at(to.x, to.y);
        if (cell >= 0 && !state.land.solid[static_cast<size_t>(cell)]) sod.at.x = to.x, sod.at.y = to.y;
        sod.at.z = to.z, sod.turned += sod.spins * seconds;
        if (sod.at.z > 0) continue;
        sod.at.z = 0;
        // It is heavy and soft: one short hop, and no more.
        sod.goes = sod.goes.z > -60 ? Vector{} : Vector{sod.goes.x * 0.35, sod.goes.y * 0.35, -sod.goes.z * 0.22};
    }
    sods_.erase(std::remove_if(sods_.begin(), sods_.end(), [](const Sod& sod) { return sod.lies > kLies; }), sods_.end());
}

void Deeds::show_sods(const Rules& state, Fx& fx) {
    for (const Sod& sod : sods_) {
        const double size = sod.size * (1 - smooth(kLies - 3, kLies, sod.lies)), z = fx.floor_at(sod.at.x, sod.at.y);
        const size_t from = bodies_.moving.corners.size();
        LooseBodies::Body body;
        body.x = sod.at.x, body.y = sod.at.y, body.row = sod.at.y + 1, body.is_land = true;
        const Turn turn = turn_around(sod.axis, sod.turned);
        if (sod.is_bare) add_clod({sod.at.x, sod.at.y, z + sod.at.z + size * 0.15}, turn, size, sod.look, bodies_.moving.corners);
        else add_sod({sod.at.x, sod.at.y, z + sod.at.z + size * 0.5}, turn, size, sod.look, state.awake || state.is_home(), bodies_.moving.corners);
        bodies_.moving.add(body, from);
        const double high = clamp(sod.at.z / 20, 0, 1);
        bodies_.shades.push_back({sod.at.x + 0.5, sod.at.y + 0.8, size * (1.25 + 0.4 * high), size * (0.8 + 0.3 * high), 0.6 - 0.35 * high});
    }
}

// --- Dried out -------------------------------------------------------------------------------------------------------------

// The earth on it goes in three pieces, one after the other, and each lands on its own side.
void Deeds::shed(const SmallOne& small) {
    constexpr double kHigh = 4, kOut = 2.5, kSoon = kLies - 4.5;
    int on_it = 0;
    for (int i = 0; i < 3; i++) {
        if (small.is_there && Figures::earth_on(small, i) > 0.5) {
            on_it |= 1 << i;
        } else if (earth_ >> i & 1 && small.does == SmallOne::kWakes) {
            constexpr double kWay[] = {1, -1, 3};  // over its right half, over its left one, and behind
            for (int part = 0; part < 2; part++) {  // a large one and a small one
                const double way = small.dir + (kWay[i] + (part ? 0.9 : -0.3)) * kTau / 6, across = std::cos(way), down = std::sin(way), goes = part ? 34 : 24;
                Sod clod;
                clod.at = {small.x + across * kOut, small.y + down * kOut, kHigh + 2 * part}, clod.goes = {across * goes, down * goes, 46.0 + 12 * part}, clod.axis = {-down, across, 0};
                clod.size = part ? 1.3 : 2.3 - 0.3 * (i % 2), clod.look = 0.2 + 0.3 * i + 0.13 * part, clod.spins = 7 + 3 * part, clod.lies = kSoon, clod.is_bare = true;
                sods_.push_back(clod);
            }
        }
    }
    earth_ = on_it;
}

// Crumbs, for as long as the wind gets at it. Whoever stands before it stops that.
void Deeds::show_earth(const Rules& state, Fx& fx) {
    constexpr double kCalm = 0.12, kHard = 0.8, kMost = 0.9;  // in each step
    if (!small_ || !small_->is_there || fx.passed() == 0) return;
    const auto crumb = [&](const Particle& from, double across, double down, float up, float size) {
        Particle piece = from;
        piece.across = as_float(across), piece.down = as_float(down), piece.up = up;
        piece.size = size, piece.shape = Particle::kStone;
        piece.seed = static_cast<uint8_t>(fx.between(0, Particle::kGlazed - 1)), piece.turn = fx.between(0, as_float(kTau)), piece.spin = fx.around(0, 0.4f);
        piece.weight = 0.05f, piece.bounce = 0.25f, piece.life = static_cast<int>(fx.between(28, 60)), piece.fades = 0.3f;
        piece.colour = piece.last = kEarth * fx.between(0.75f, 1.15f);
        fx.add(piece);
    };
    for (int j = 0; j < (row_ ? 3 : 1); ++j) {
        const auto& one = row_ ? row_[j] : *small_;
        const auto place = [&] { return fx.at(one.x + static_cast<double>(fx.around(0, 2.6f)), one.y + static_cast<double>(fx.around(0, 1.8f)), static_cast<double>(fx.between(1, 6)), 3); };
        const Point wind = state.wind_at(one.x, one.y);
        const double much = one.does == SmallOne::kLies ? kMost * smooth(kCalm, kHard, one.blown(state)) : 0;
        for (int i = 0; i < std::min(fx.passed(), 4); i++) {
            if (static_cast<double>(fx.chance()) < much) crumb(place(), wind.x / 60 * static_cast<double>(fx.between(0.7f, 1.3f)), wind.y / 60 + static_cast<double>(fx.around(0, 0.12f)), fx.between(0.1f, 0.7f), fx.between(0.25f, 0.65f));
        }
    }
    const Point wind = state.wind_at(small_->x, small_->y);
    for (const Sod& clod : sods_) {
        if (!clod.is_bare) continue;
        // Dust where it breaks off, and crumbs while it falls to pieces
        const bool falls = clod.at.z > 1;
        if (fx.chance() < (falls ? 0.6f : clod.lies > kLies - 3 ? 0.14f : 0.0f)) {
            Particle from = fx.at(clod.at.x + static_cast<double>(fx.around(0, 1)), clod.at.y + static_cast<double>(fx.around(0, 1)), clod.at.z + 0.4, 2);
            crumb(from, clod.goes.x / 90 + wind.x / 90, clod.goes.y / 90 + wind.y / 90, fx.between(0, 0.4f), fx.between(0.3f, 0.7f));
            if (falls && fx.chance() < 0.3f) fx.stir_up(from, 1, 3, 1.3f, 0.3f);
        }
    }
}

}  // namespace reclaim
