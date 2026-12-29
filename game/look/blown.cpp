#include "game/look/blown.h"

#include <algorithm>
#include <cmath>

#include "game/look/small_things.h"
#include "game/look/stroke.h"

namespace reclaim {

using namespace beyond;

namespace {

constexpr size_t kMost = 260, kEnough = 210;  // and from so many on the wind brings no more
constexpr double kLow = 0.35;  // over the floor lies the middle of one

// Flat, turned some way, and leaning a little on whatever is below it
Turn lying(double way, double lean, double towards) {
    return turned(turn_around({0, 0, 1}, way), turn_around({std::cos(towards), std::sin(towards), 0}, lean));
}

// In grass they lie on the blades.
double low_at(const Rules& state, double x, double y) {
    const int cell = state.land.at(x, y);
    return kLow + (cell < 0 ? 0 : 3.2 * static_cast<double>(state.land.grass[static_cast<size_t>(cell)]));
}

}  // namespace

// Three heaps of the rules are some dozen leaves. Most of them lie close together, and a few have strayed.
void Blown::heap_up(const Rules& state) {
    constexpr int kInHeap = 46;
    all_.erase(std::remove_if(all_.begin(), all_.end(), [](const One& one) { return one.heap >= 0; }), all_.end());
    for (size_t heap = 0; heap < state.swept.size(); heap++) {
        const Swept& from = state.swept[heap];
        if (from.gone > 0) continue;
        for (int i = 0; i < kInHeap; i++) {
            const auto own = [&](double which) { return hash(from.x + i * 3, from.y + which, 341); };
            const double angle = kTau * own(1), far = 18 * std::pow(own(2), 0.8);
            One one;
            one.at = {from.x + std::cos(angle) * far * 1.2, from.y + std::sin(angle) * far * 0.8, kLow + 0.9 * std::max(0.0, 1 - far / 9) * own(3)};
            one.turn = lying(kTau * own(4), 0.5 * own(5), kTau * own(6));
            one.size = 1.6 + 1.5 * own(7), one.sinks = 0.6 + 0.8 * own(8.5), one.look = own(8), one.heap = static_cast<int>(heap);
            one.at.z += low_at(state, one.at.x, one.at.y) - kLow;
            all_.push_back(one);
        }
    }
    heaps_ = state.swept.size();
}

void Blown::strew(const Rules& state) {
    for (int i = 0; i < 46; i++) {
        const auto own = [&](int which) { return hash(i * 5, which, 343); };
        One one;
        one.at = {200 + 300 * own(1), 236 + 110 * own(2) * own(3) + 20 * own(4), kLow};
        const int cell = state.land.at(one.at.x, one.at.y);
        if (cell < 0 || state.land.solid[static_cast<size_t>(cell)]) continue;
        one.turn = lying(kTau * own(5), 0.4 * own(6), kTau * own(7));
        one.size = 1.5 + 1.3 * own(8), one.look = own(9), one.sinks = 0.6 + 0.8 * own(10), one.at.z = low_at(state, one.at.x, one.at.y);
        all_.push_back(one);
    }
}

// At home the wind never stops bringing leaves. They come from beyond the picture.
void Blown::bring(const Rules& state, double seconds) {
    if (!state.is_home() || state.swept.empty() || (comes_ -= seconds) > 0 || all_.size() > kEnough) return;
    comes_ = 0.4 + 1.5 * static_cast<double>(dice_.roll());
    const Point way = state.wind_at(state.hero.x, state.hero.y);
    const double pace = length(way.x, way.y);
    if (pace < 25) return;
    const double back = 235, aside = static_cast<double>(dice_.around(0, 110));
    One one;
    one.at = {state.hero.x - way.x / pace * back - way.y / pace * aside, state.hero.y - way.y / pace * back + way.x / pace * aside, 26.0 + 40 * static_cast<double>(dice_.roll())};
    if (state.land.at(one.at.x, one.at.y) < 0) return;
    one.goes = {way.x, way.y, 0}, one.rests = false;
    one.spins = {static_cast<double>(dice_.around(0, 5)), static_cast<double>(dice_.around(0, 5)), static_cast<double>(dice_.around(0, 3))};
    one.size = 1.6 + 1.4 * static_cast<double>(dice_.roll()), one.look = static_cast<double>(dice_.roll()) * 0.999, one.sinks = 0.35 + 0.4 * static_cast<double>(dice_.roll());
    all_.push_back(one);
}

void Blown::lift(One& one, const Vector& blow) {
    const auto dice = [&](double far) { return static_cast<double>(dice_.around(0, static_cast<float>(far))); };
    one.goes = blow, one.spins = {dice(8), dice(8), dice(5)};
    one.rests = false, one.lies = 0;
}

void Blown::walk(const Rules& state, double seconds) {
    const Hero& hero = state.hero;
    if (!hero.moves && hero.roll <= 0) return;
    const bool rolls = hero.roll > 0;
    for (One& one : all_) {
        const double x = one.at.x - hero.x, y = one.at.y - hero.y, far = length(x, y);
        if (!one.rests || far > (rolls ? 13 : 7) || static_cast<double>(dice_.roll()) > seconds * (rolls ? 40 : 14)) continue;
        const double much = rolls ? 75 : 26 + 16 * static_cast<double>(dice_.roll()), out = far > 0.5 ? 0.5 / far : 0;
        lift(one, {(std::cos(hero.dir) + x * out) * much, (std::sin(hero.dir) + y * out) * much, much * 0.8});
    }
}

void Blown::step(const Rules& state, double seconds) {
    const bool is_new = heaps_ != state.swept.size() || std::any_of(state.swept.begin(), state.swept.end(), [&](const Swept& heap) {
        const int number = static_cast<int>(&heap - state.swept.data());
        return heap.gone <= 0 && std::none_of(all_.begin(), all_.end(), [&](const One& one) { return one.heap == number; });
    });
    if (is_new && all_.empty()) strew(state);
    if (is_new) heap_up(state);
    // The rules say when a heap is gone. Then all of it is loose, and the blade gets to one leaf after the other.
    for (One& one : all_) {
        if (one.heap < 0 || state.swept[static_cast<size_t>(one.heap)].gone <= 0) continue;
        const Swept& heap = state.swept[static_cast<size_t>(one.heap)];
        one.heap = -1;
        const Stroke::Meets meets = Stroke::meets(state.hero.x, state.hero.y, heap.dir, one.at.x, one.at.y, 1e9);
        one.waits = meets.after, one.blow = meets.blow;
    }
    bring(state, seconds);
    for (One& one : all_) fly(state, one, seconds);
    all_.erase(std::remove_if(all_.begin(), all_.end(), [](const One& one) { return one.fades >= 1; }), all_.end());
    size_t loose = static_cast<size_t>(std::count_if(all_.begin(), all_.end(), [](const One& one) { return one.fades <= 0; }));
    for (One& one : all_) if (loose > kMost && one.rests && one.heap < 0 && one.fades <= 0) one.fades = 0.01, loose--;
}

void Blown::sweep(double x, double y, double dir, double reach) {
    for (One& one : all_) {
        if (one.heap >= 0 || one.waits >= 0) continue;
        // Beyond its point the air that it moves still stirs them, less and less.
        constexpr double kAir = 20;
        const Stroke::Meets meets = Stroke::meets(x, y, dir, one.at.x, one.at.y, reach + kAir);
        const double much = 1 - 0.85 * smooth(reach, reach + kAir, length(one.at.x - x, one.at.y - y));
        if (meets.after < 0) continue;
        one.waits = meets.after + 0.08 * (1 - much), one.blow = {meets.blow.x * much, meets.blow.y * much, meets.blow.z * much};
    }
}

void Blown::push(double x, double y, double r, double across, double down) {
    for (One& one : all_) {
        if (one.heap >= 0 || length(one.at.x - x, one.at.y - y) > r) continue;
        const double much = one.rests ? 1 : 0.12;
        one.goes = one.goes + Vector{across * much, down * much, one.rests ? 30.0 + 50 * static_cast<double>(dice_.roll()) : 0};
        if (one.rests) one.rests = false, one.spins = {static_cast<double>(dice_.around(0, 6)), static_cast<double>(dice_.around(0, 6)), static_cast<double>(dice_.around(0, 5))};
    }
}

void Blown::fly(const Rules& state, One& one, double dt) {
    constexpr double kSinks = 25, kTakes = 2.0, kFalls = 5;  // pixels in a second, and how soon the air has its way
    const auto dice = [&](double far) { return static_cast<double>(dice_.around(0, static_cast<float>(far))); };
    if (one.waits >= 0 && (one.waits -= dt) < 0) {
        const double strong = 0.75 + 0.5 * static_cast<double>(dice_.roll());
        one.goes = Vector{one.blow.x * strong + dice(34), one.blow.y * strong + dice(34), one.blow.z * (0.5 + 0.9 * static_cast<double>(dice_.roll()))};
        one.spins = {dice(11), dice(11), dice(7)};
        one.rests = false, one.lies = 0;
    }
    if (one.fades > 0) one.fades += dt / 1.5;
    const Point way = state.wind_at(one.at.x, one.at.y);
    if (one.rests) {
        one.lies += dt;
        const double strong = length(way.x, way.y) / 76;
        if (one.heap < 0 && one.lies > 1.5 && one.waits < 0 && strong > 0.8 && static_cast<double>(dice_.roll()) < dt * 0.10) lift(one, {way.x * 0.5, way.y * 0.5, 16 + 26 * static_cast<double>(dice_.roll())});
        return;
    }
    const double high = smooth(0, 9, one.at.z), part = std::min(kTakes * dt, 1.0);
    // The higher it is, the more wind it has. It slides to one side and back while it falls.
    const double sway = std::sin(state.time * 5.2 + one.look * 30) * 26 * high;
    one.goes.x += (way.x * (0.35 + 0.95 * high) - way.y / 76 * sway - one.goes.x) * part;
    one.goes.y += (way.y * (0.35 + 0.95 * high) + way.x / 76 * sway - one.goes.y) * part;
    one.goes.z += (-kSinks * one.sinks * (0.6 + 0.4 * std::cos(state.time * 10.4 + one.look * 60)) - one.goes.z) * std::min(kFalls * 0.55 * dt, 1.0);
    const double x = one.at.x + one.goes.x * dt, y = one.at.y + one.goes.y * dt;
    const int cell = state.land.at(x, y);
    if (cell < 0) return void(one.fades = 1);
    if (state.land.solid[static_cast<size_t>(cell)] && !state.land.solid[static_cast<size_t>(std::max(state.land.at(one.at.x, one.at.y), 0))]) one.goes.x *= -0.2, one.goes.y *= -0.2;
    else one.at.x = x, one.at.y = y;
    one.at.z += one.goes.z * dt;
    const double low = low_at(state, one.at.x, one.at.y);
    const double turns = length(one.spins.x, length(one.spins.y, one.spins.z));
    if (turns > 0.01) one.turn = turned(one.turn, turn_around(one.spins * (1 / turns), turns * dt));
    one.spins = one.spins * (1 - 0.5 * dt);
    if (one.at.z > low) return;
    one.at.z = low;
    // It lies down flat where it has landed, and slides a little.
    const Vector up = turned(Vector{0, 0, 1}, one.turn);
    const double way_round = std::atan2(turned(Vector{1, 0, 0}, one.turn).y, turned(Vector{1, 0, 0}, one.turn).x);
    one.turn = mix(one.turn, lying(way_round + (up.z < 0 ? kPi : 0), 0.25 * one.look, one.look * 20), std::min(1.0, dt * 14));
    one.goes.z = std::max(one.goes.z, 0.0), one.goes.x *= 1 - std::min(6 * dt, 1.0), one.goes.y *= 1 - std::min(6 * dt, 1.0), one.spins = one.spins * (1 - std::min(9 * dt, 1.0));
    if (length(one.goes.x, one.goes.y) < 9 && std::fabs(up.z) > 0.93) one.rests = true, one.lies = 0;
}

void Blown::build(const Rules& state, LooseBodies& to, double (*floor)(const void* self, double x, double y), const void* self) const {
    (void)state;
    for (const One& one : all_) {
        const double z = floor(self, one.at.x, one.at.y), size = one.size * (1 - one.fades);
        if (z < -100) continue;
        const size_t from = to.moving.corners.size();
        add_fallen({one.at.x, one.at.y, z + one.at.z}, one.turn, size, one.look, to.moving.corners);
        LooseBodies::Body body;
        body.x = one.at.x, body.y = one.at.y, body.row = one.at.y + (one.at.z > 1.2 ? 3 : 1), body.lies = one.at.z < 1.2;
        to.moving.add(body, from);
        const double air = smooth(0, 30, one.at.z), wide = size * (1.1 + 1.4 * air);
        to.shades.push_back({one.at.x + 0.4, one.at.y + 0.5, wide, wide * 0.7, (one.at.z < 1.2 ? 0.38 : 0.16) * (1 - 0.8 * air)});
    }
}

}  // namespace reclaim
