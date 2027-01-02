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

// A narrow thread at the pot. Neighbouring puffs rise together until the wind carries them away.
// Four steps between them and 72 to fade give at most 18, down from about 20 at a high fire.
void camp_smoke(const Particle& foot, double flames, int own, OwnEffects& fx) {
    if (!fx.every(4, own * 3)) return;
    Particle puff = foot;
    puff.z += as_float(lerp(6, 15, flames));
    puff.shape = Particle::kPuff, puff.light = Particle::kBurns;
    puff.seed = static_cast<uint8_t>(fx.between(0, 63));
    puff.up = 0.56f, puff.drag = 0.005f;
    puff.wind = 0.44f;  // Particles carries it on the gust that bends the grass.
    puff.size = 2.6f, puff.grows = 0.078f;
    puff.life = 72, puff.opens = 4, puff.fades = 0.88f;
    puff.strength = as_float(lerp(0.24, 0.34, flames));
    puff.colour = {0.80f, 0.66f, 0.49f}, puff.last = {0.73f, 0.72f, 0.70f}, puff.cools = 0.24f;
    fx.add(puff, Particles::kTells);
}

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

// She has to be seen in the fire, more than anywhere. So what burns before her only gets to her knees, and what burns behind her stays as high as it is.
double Fires::before_her(const Rules& state, double x, double y, double high, double leans) {
    constexpr double kKnees = 5, kHalf = 10, kNorth = 9, kSouth = 44;
    const double south = y - state.hero.y, tip = x + leans * high * 1.2;
    if (state.hero.hp <= 0 || south < -kNorth || south > kSouth) return high;
    const double aside = std::max({std::min(x, tip) - state.hero.x, state.hero.x - std::max(x, tip), 0.0});
    const double least = std::min(kKnees + 0.75 * std::max(south, 0.0), high);
    return lerp(least, high, std::max(smooth(kHalf - 4, kHalf + 32, aside), smooth(kSouth - 12, kSouth, south)));
}

void Fires::show_sheets(const Rules& state, Fx& fx) const {
    const double c = std::cos(state.wind.a), s = std::sin(state.wind.a);
    FireLine line;
    const auto finish = [&] {
        fx.fire(line);
        line.points.clear();
    };
    const auto put = [&](int column, int row, bool is_end = false) {
        const double x = (column + 0.5) * kCell, y = (row + 0.5) * kCell;
        FireLine::Point point;
        const double much = static_cast<double>(high_at(column, row, point.hot, point.whole));
        // It breathes, in one place more than in another.
        const double breathes = 0.72 + 0.56 * noise(x / 46 + state.time * 0.5, y / 46 - state.time * 0.35, 353);
        // The rows of cells are not to be seen.
        if (is_end) point.whole = 0;
        point.foot = fx.at(x, y + 9 * (noise(x / 17, row * 3.7, 354) - 0.5) + 3, 0, 7);  // before the grass that it burns
        const double high = much > 0 && !is_end ? (kLow * smooth(0, 0.3, much) + (kHigh - kLow) * much) * breathes * (0.62 + 0.38 * static_cast<double>(point.hot)) : 0;
        point.high = as_float(before_her(state, x, y, high, static_cast<double>(line.across)));
        line.points.push_back(point);
    };
    int last_row = -1, last_column = 0;
    // Its neighbours may burn on where a row ends, and it runs out beside them.
    const auto finish_row = [&] {
        if (last_row >= 0) put(last_column + 1, last_row), put(last_column + 2, last_row, true), finish();
    };
    for (const int cell : there_) {
        const int column = cell % columns_, row = cell / columns_;
        if (cells_[static_cast<size_t>(cell)].much <= 0) continue;
        if (row == last_row && column <= last_column + 4) {
            for (int next = last_column + 1; next <= column; next++) put(next, row);
        } else {
            finish_row();
            const double wind = 0.25 + 0.75 * state.gust((column + 0.5) * kCell, (row + 0.5) * kCell);
            line.across = as_float(c * wind * 0.55), line.down = as_float(s * wind * 0.55);
            line.seed = as_float(hash(row, 3, 355));
            put(column - 2, row, true), put(column - 1, row), put(column, row);
        }
        last_row = row, last_column = column;
    }
    finish_row();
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
        // The air shines behind her, or she would be as bright as the fire.
        const bool is_near = length(x - state.hero.x, y - state.hero.y) < 90;
        fx.glow(fx.at(x, y, 14, is_near ? std::min(6.0, state.hero.y - y - 12) : 6), 34 + 26 * much, kWarm, 0.20f * much);
    }
}

// Whether something burns there, or a little further on with the wind
bool Fires::is_near_front(const Rules& state, double x, double y) const {
    const double c = std::cos(state.wind.a), s = std::sin(state.wind.a);
    for (const double far : {0.0, 12.0, 24.0}) {
        const int cell = state.land.at(x + c * far, y + s * far);
        if (cell >= 0 && cells_[static_cast<size_t>(cell)].hot > 0.35f) return true;
    }
    return false;
}

namespace {
constexpr float kSmokes = 3.0f;  // so long after the flames
// One cell in each square of four by four, always the same one
bool smoulders(const Point& middle) {
    const int column = static_cast<int>(middle.x / kCell), row = static_cast<int>(middle.y / kCell);
    return column % 4 + row % 4 * 4 == static_cast<int>(hash(column / 4, row / 4, 358) * 16);
}
}  // namespace

void Fires::show_air(const Rules& state, Fx& fx) const {
    if (fx.passed() == 0) return;
    for (const int cell : there_) {
        const Cell& one = cells_[static_cast<size_t>(cell)];
        const Point middle = state.land.middle(cell);
        const double x = middle.x + static_cast<double>(fx.around(0, 4)), y = middle.y + static_cast<double>(fx.around(0, 4));
        if (one.much > 0.1f) {
            const double tip = (kLow + (kHigh - kLow) * static_cast<double>(one.high)) * static_cast<double>(one.much);
            if (fx.chance() < 0.035f * one.high) fx.ember(fx.at(x, y, tip * 0.7, 3), kFlames, 0.9f);
        }
        // It smokes where the fire has been, and not where it is: the front hurts, so it stays clear. What rises there is behind the flames that stand further north, too.
        // Only a place here and there does, each with a trail of its own. Black ground is the way out, so one has to see it between them.
        if (one.much < 0.3f && one.embers > as_float(kEmbers) - kSmokes && smoulders(middle) && fx.chance() < 0.15f && !is_near_front(state, x, y)) {
            constexpr double kBehind = 46;
            const double since = clamp((kEmbers - static_cast<double>(one.embers)) / static_cast<double>(kSmokes), 0, 1);
            smoke(state, fx.at(middle.x, middle.y, 2, -kBehind), 4.6, 0.74 - 0.5 * since, 0.6 * (1 - since), fx);
        }
        if (one.much <= 0.1f && one.embers > 0 && fx.chance() < 0.05f) {
            // What still glows in the ash, a while longer in one place than in another
            Particle ember = fx.at(x, y, 0.4);
            ember.shape = Particle::kGrain, ember.light = Particle::kBurns;
            ember.size = fx.between(0.15f, 0.4f), ember.life = static_cast<int>(fx.between(30, 80)), ember.opens = 6, ember.fades = 0.6f, ember.blinks = 0.2f;
            ember.colour = kFlames, ember.last = {0.55f, 0.12f, 0.03f};
            fx.add(ember, 0.5f);
        }
    }
}

// The same sheets as those of the land, but three short ones, one behind the other, and each highest in its middle.
void Fires::hearth(const Rules& state, const Particle& foot, int own, double burns, Fx& fx) {
    constexpr struct { double down, half, tall; } kSheets[] = {{-2.4, 6.0, 0.85}, {0, 7.6, 1}, {2.4, 5.4, 0.55}};
    constexpr int kPoints = 9;
    constexpr double kFed = 21, kEmber = 5.0;  // so high it is
    const double x = static_cast<double>(foot.x), y = static_cast<double>(foot.y), wind = 0.2 + 0.8 * state.gust(x, y), breathes = 0.90 + 0.10 * std::sin(state.time * 3.1 + own);
    const double flames = smooth(0.05, 0.9, burns), high = lerp(kEmber, kFed, flames) * breathes;
    FireLine line;
    line.across = as_float(std::cos(state.wind.a) * wind * 0.45), line.down = as_float(std::sin(state.wind.a) * wind * 0.45);
    int number = 0;
    for (const auto& sheet : kSheets) {
        line.points.clear();
        line.seed = as_float(hash(own, number++, 356));
        for (int i = 0; i < kPoints; i++) {
            const double t = 2.0 * i / (kPoints - 1) - 1, round = 1 - t * t;
            FireLine::Point point;
            point.foot = foot;
            point.foot.x += as_float(t * sheet.half), point.foot.y += as_float(sheet.down + 0.8 * round), point.foot.depth.row += 1;
            point.high = as_float(high * sheet.tall * std::pow(round, 0.8) * (0.8 + 0.4 * noise(i * 0.9 + state.time * 1.7, own * 5.3 + number, 357)));
            point.hot = as_float(0.25 + 0.75 * flames), point.whole = as_float(std::min(round * 2.5, 1.0) * lerp(0.62, 1, flames));
            line.points.push_back(point);
        }
        fx.fire(line);
    }
    // What glows below it is seen as soon as the flames are low.
    Particle heart = foot;
    heart.z += 2;
    fx.glow(heart, as_float(lerp(11, 15, flames)), {1.0f, 0.32f, 0.08f}, as_float((0.85 - 0.63 * flames) * breathes));
    if (fx.passed() && fx.chance() < 0.10f) {
        // Coals that light up between the logs and go dark again
        Particle coal = foot;
        coal.x += fx.around(0, 6), coal.y += fx.around(0, 3), coal.z += 1;
        coal.shape = Particle::kGrain, coal.light = Particle::kBurns;
        coal.size = fx.between(0.4f, 0.8f), coal.life = static_cast<int>(fx.between(50, 110)), coal.opens = 14, coal.fades = 0.6f;
        coal.colour = kFlames, coal.last = {0.55f, 0.12f, 0.03f};
        fx.add(coal, 0.5f);
    }
    Particle tip = foot;
    tip.z += as_float(high * 0.8);
    if (fx.every(burns > 0.5 ? 11 : 70, own)) fx.ember(tip, kFlames, 0.7f);
    if (!state.is_home() && x == kFire.x && y == kFire.y) camp_smoke(foot, flames, own, fx);
    else if (fx.every(burns > 0.5 ? 8 : 6, own * 3)) smoke(state, tip, lerp(1.6, 3.4, flames), lerp(0.55, 0.85, flames), 0.6, fx);
}

void Fires::smoke(const Rules& state, const Particle& from, double size, double much, double warm, Fx& fx) {
    const float dark = as_float(state.night()), wide = as_float(size), part = as_float(warm);
    Particle puff = from;
    puff.shape = Particle::kPuff, puff.light = Particle::kBurns;
    puff.seed = static_cast<uint8_t>(fx.between(0, 63));
    puff.across = fx.around(0, 0.05f), puff.up = fx.between(0.30f, 0.42f);
    puff.drag = 0.004f, puff.wind = 0.70f;
    puff.size = wide * fx.between(0.8f, 1.15f), puff.grows = 0.013f * wide + 0.045f;
    puff.life = static_cast<int>(fx.between(120, 200)), puff.opens = 16, puff.fades = 0.9f;
    puff.strength = as_float(much) * (0.46f + 0.10f * dark);
    puff.last = tint(Colour{0.62f, 0.60f, 0.58f}, Colour{0.36f, 0.36f, 0.40f}, dark);
    puff.colour = tint(puff.last, Colour{0.86f, 0.50f, 0.28f}, part * (0.5f + 0.5f * dark));
    puff.cools = 0.3f;
    fx.add(puff, Particles::kTells);  // Without it nobody sees where the wind goes.
}

}  // namespace reclaim
