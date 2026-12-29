#include "game/look/fires.h"

#include <algorithm>
#include <cmath>

namespace reclaim {

using namespace beyond;

namespace {

constexpr Colour kFlames{1.20f, 0.52f, 0.12f}, kWarm{1.0f, 0.47f, 0.14f};
constexpr int kLamps = 200, kMostLamps = 4;  // OwnEffects::lamp
constexpr double kLow = 9, kHigh = 32;       // pixels, of short and of tall grass
constexpr double kEmbers = 4.5;              // seconds

Colour tint(const Colour& a, const Colour& b, float part) { return a * (1 - part) + b * part; }
float as_float(double value) { return static_cast<float>(value); }

}  // namespace

void Fires::step(const Rules& state, double seconds) {
    if (cells_.size() != state.fire.size()) cells_.assign(state.fire.size(), {}), there_.clear();
    columns_ = std::max(state.land.columns, 1);
    bool is_new = false;
    for (const int cell : state.burning) {
        const size_t i = static_cast<size_t>(cell);
        Cell& one = cells_[i];
        if (!one.is_known) one.is_known = true, there_.push_back(cell), is_new = true;
        one.high = std::max(state.land.grass[i], 0.25f);
    }
    if (is_new) std::sort(there_.begin(), there_.end());
    const float dt = as_float(seconds);
    for (const int cell : there_) {
        const size_t i = static_cast<size_t>(cell);
        Cell& one = cells_[i];
        const float left = state.fire[i];
        if (left > 0) {
            one.much += (std::min(0.45f + 0.75f * left, 1.0f) - one.much) * std::min(9 * dt, 1.0f);
            one.hot += (std::min(left * 1.1f, 1.0f) - one.hot) * std::min(12 * dt, 1.0f);
            one.embers = as_float(kEmbers);
        } else {
            one.much = std::max(one.much - 2.4f * dt, 0.0f), one.hot = std::max(one.hot - 3 * dt, 0.0f);
            one.embers -= dt * as_float(1 + 6 * state.rain);
        }
        if (one.much <= 0 && one.embers <= 0) one = {};
    }
    there_.erase(std::remove_if(there_.begin(), there_.end(), [&](int cell) { return !cells_[static_cast<size_t>(cell)].is_known; }), there_.end());
}

void Fires::show(const Rules& state, Fx& fx) const {
    if (there_.empty()) return;
    show_sheets(state, fx);
    show_light(state, fx);
    show_air(state, fx);
}

// Each of them reaches into those beside it, so that the fire has no corners, and no holes of one cell.
float Fires::high_at(int column, int row, float& hot, float& whole) const {
    const int rows = static_cast<int>(cells_.size()) / columns_;
    float high = 0, much = 0, heat = 0;
    for (int down = -1; down <= 1; down++) {
        for (int across = -1; across <= 1; across++) {
            const int c = column + across, r = row + down;
            if (c < 0 || c >= columns_ || r < 0 || r >= rows) continue;
            const Cell& one = cells_[static_cast<size_t>(r * columns_ + c)];
            const float weight = (across ? 1.0f : 2.0f) * (down ? 1.0f : 2.0f) / 16 * one.much;
            high += weight * one.high, heat += weight * one.hot, much += weight;
        }
    }
    hot = much > 0 ? heat / much : 0;
    whole = std::min(much * 2.0f, 1.0f);
    return much > 0 ? high / much * std::min(0.25f + much * 1.6f, 1.0f) : 0;
}

void Fires::show_sheets(const Rules& state, Fx& fx) const {
    const double c = std::cos(state.wind.a), s = std::sin(state.wind.a);
    FireLine line;
    const auto finish = [&] {
        fx.fire(line);
        line.points.clear();
    };
    const auto put = [&](int column, int row) {
        const double x = (column + 0.5) * kCell, y = (row + 0.5) * kCell;
        FireLine::Point point;
        const double much = static_cast<double>(high_at(column, row, point.hot, point.whole));
        // It breathes, in one place more than in another.
        const double breathes = 0.72 + 0.56 * noise(x / 46 + state.time * 0.5, y / 46 - state.time * 0.35, 353);
        // The rows of cells are not to be seen.
        point.foot = fx.at(x, y + 9 * (noise(x / 17, row * 3.7, 354) - 0.5) + 3, 0, 7);  // before the grass that it burns
        point.high = much > 0 ? as_float((kLow * smooth(0, 0.3, much) + (kHigh - kLow) * much) * breathes * (0.62 + 0.38 * static_cast<double>(point.hot))) : 0;
        line.points.push_back(point);
    };
    int last_row = -1, last_column = 0;
    for (const int cell : there_) {
        const int column = cell % columns_, row = cell / columns_;
        if (cells_[static_cast<size_t>(cell)].much <= 0) continue;
        if (row == last_row && column <= last_column + 2) {
            for (int next = last_column + 1; next <= column; next++) put(next, row);
        } else {
            if (last_row >= 0) put(last_column + 1, last_row), finish();
            const double wind = 0.25 + 0.75 * state.gust((column + 0.5) * kCell, (row + 0.5) * kCell);
            line.across = as_float(c * wind * 0.55), line.down = as_float(s * wind * 0.55);
            line.seed = as_float(hash(row, 3, 355));
            put(column - 1, row), put(column, row);
        }
        last_row = row, last_column = column;
    }
    if (last_row >= 0) put(last_column + 1, last_row), finish();
}

// Only a few lamps light a picture, so the fire has one where most of it is, and then the next. What lies around it shines in its light, too.
void Fires::show_light(const Rules& state, Fx& fx) const {
    struct Part {
        double x = 0, y = 0, much = 0;
    };
    std::vector<Part> parts;
    for (const int cell : there_) {
        const Cell& one = cells_[static_cast<size_t>(cell)];
        const double much = static_cast<double>(one.much * (0.3f + 0.7f * one.hot) * one.high);
        if (much <= 0.01) continue;
        const Point middle = state.land.middle(cell);
        const auto near = std::find_if(parts.begin(), parts.end(), [&](const Part& part) { return length(part.x / part.much - middle.x, part.y / part.much - middle.y) < 46; });
        if (near == parts.end()) parts.push_back({middle.x * much, middle.y * much, much});
        else near->x += middle.x * much, near->y += middle.y * much, near->much += much;
    }
    std::sort(parts.begin(), parts.end(), [](const Part& a, const Part& b) { return a.much > b.much; });
    for (size_t i = 0; i < parts.size() && i < static_cast<size_t>(kMostLamps); i++) {
        const Part& one = parts[i];
        const double x = one.x / one.much, y = one.y / one.much, restless = 0.90 + 0.10 * std::sin(state.time * 8.3 + x) * std::sin(state.time * 5.1 + y);
        const float much = as_float((1 - std::exp(-one.much * 0.22)) * restless);
        fx.lamp(kLamps + static_cast<int>(i), fx.at(x, y, 13), 90 + 110 * much, kWarm * (1.7f * much), 2 + 3 * much);
        fx.pool(fx.at(x, y), 30 + 34 * much, kWarm, 0.34f * much);
        fx.glow(fx.at(x, y, 14, 6), 34 + 26 * much, kWarm, 0.20f * much);
    }
}

void Fires::show_air(const Rules& state, Fx& fx) const {
    if (fx.passed() == 0) return;
    for (const int cell : there_) {
        const Cell& one = cells_[static_cast<size_t>(cell)];
        const Point middle = state.land.middle(cell);
        const double x = middle.x + static_cast<double>(fx.around(0, 4)), y = middle.y + static_cast<double>(fx.around(0, 4));
        if (one.much > 0.1f) {
            const double tip = (kLow + (kHigh - kLow) * static_cast<double>(one.high)) * static_cast<double>(one.much);
            if (fx.chance() < 0.035f * one.high) fx.ember(fx.at(x, y, tip * 0.7, 3), kFlames, 0.9f);
            // It comes from where the fire is nearly through with it.
            if (fx.chance() < 0.030f * (1.3f - one.hot)) smoke(state, fx.at(x, y, tip * 0.9, 2), 5.2, 0.62 + 0.3 * static_cast<double>(one.high), 0.55, fx);
        } else if (one.embers > 0 && fx.chance() < 0.05f) {
            // What still glows in the ash, a while longer in one place than in another
            Particle ember = fx.at(x, y, 0.4);
            ember.shape = Particle::kGrain, ember.light = Particle::kBurns;
            ember.size = fx.between(0.35f, 0.8f), ember.life = static_cast<int>(fx.between(30, 80)), ember.opens = 6, ember.fades = 0.6f, ember.blinks = 0.2f;
            ember.colour = kFlames, ember.last = {0.55f, 0.12f, 0.03f};
            fx.add(ember, 0.5f);
        }
    }
}

void Fires::smoke(const Rules& state, const Particle& from, double size, double much, double warm, Fx& fx) {
    const float dark = as_float(state.night()), wide = as_float(size), part = as_float(warm);
    Particle puff = from;
    puff.shape = Particle::kPuff, puff.light = Particle::kBurns;
    puff.seed = static_cast<uint8_t>(fx.between(0, 63));
    puff.across = fx.around(0, 0.05f), puff.up = fx.between(0.30f, 0.42f);
    puff.drag = 0.004f, puff.wind = 1.15f;
    puff.size = wide * fx.between(0.8f, 1.15f), puff.grows = 0.02f * wide;
    puff.life = static_cast<int>(fx.between(120, 200)), puff.opens = 7, puff.fades = 0.8f;
    puff.strength = as_float(much) * (0.46f + 0.10f * dark);
    puff.last = tint(Colour{0.62f, 0.60f, 0.58f}, Colour{0.36f, 0.36f, 0.40f}, dark);
    puff.colour = tint(puff.last, Colour{0.86f, 0.50f, 0.28f}, part * (0.5f + 0.5f * dark));
    puff.cools = 0.3f;
    fx.add(puff, Particles::kTells);  // Without it nobody sees where the wind goes.
}

}  // namespace reclaim
