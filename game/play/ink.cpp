#include "game/play/ink.h"

#include <algorithm>
#include <cmath>

#include "core/png.h"
#include "core/text.h"
#include "game/play/shaders.h"
#include "game/rules/numbers.h"

bool read_model(const std::string& path, std::vector<uint8_t>& to);

namespace reclaim {

namespace {

uint32_t byte(double n) { return static_cast<uint32_t>(std::round(std::clamp(n, 0.0, 1.0) * 255)); }

uint32_t paint(unsigned rgb, double alpha) {
    return (byte(alpha) << 24) | ((rgb & 255) << 16) | (rgb & 0xff00) | (rgb >> 16);
}

const char* key_name(Key key) {
    constexpr const char* names[] = {"E", "Esc", "J", "K", "I", "Space", "Q", "R"};
    return names[static_cast<int>(key)];
}

std::string button(Key key, beyond::ControllerKind kind) {
    using Family = beyond::ControllerFamily;
    const auto family = family_of(kind);
    if (key >= Key::kRoll) {
        const bool left = key == Key::kPrevious;
        if (family == Family::kPlayStation) return (left ? "playstation_trigger_l1" : "playstation_trigger_r1");
        if (family == Family::kNintendo) return (left ? "switch_button_l" : "switch_button_r");
        if (kind == beyond::ControllerKind::kSteamDeck || kind == beyond::ControllerKind::kSteam2026) return (left ? "steamdeck_button_l1" : "steamdeck_button_r1");
        return family == Family::kSteam ? (left ? "steam_lb" : "steam_rb") : (left ? "xbox_lb" : "xbox_rb");
    }
    const int place = key == Key::kUse ? 0 : key == Key::kStone ? 2 : key == Key::kEmber ? 3 : 1;
    constexpr const char* shapes[] = {"cross", "circle", "square", "triangle"};
    if (family == Family::kPlayStation) return std::string("playstation_button_") + shapes[place];
    return std::string("switch_button_") + (family == Family::kNintendo ? "bayx" : "abxy")[place];
}

}  // namespace

int Ink::texture(const std::string& path) {
    auto& id = textures_[path];
    if (id) return id;
    std::vector<uint8_t> file;
    beyond::Pixels picture;
    if (!read_model("interface/" + path + ".png", file) || !beyond::read_png({file.data(), file.size()}, picture)) return 0;
    return id = g_.add_texture(picture);
}

bool Ink::open() {
    type_ = g_.add_shader("Round", kVertex, kLetter);
    heart_ = g_.add_shader("Heart", kVertex, kHeart);
    glyph_ = g_.add_shader("Button", kVertex, kGlyph);
    sheet_ = texture("round");
    glass_ = texture("heart");
    std::vector<uint8_t> file;
    if (!sheet_ || !glass_ || !read_model("interface/metrics.bin", file)) return false;
    const beyond::Bytes metrics{file.data(), file.size()};
    for (size_t i = 0; metrics.has(i, 6); i += 6) {
        const uint64_t a = metrics.u16(i);
        const uint32_t b = metrics.u16(i + 2);
        const double advance = metrics.i16(i + 4) / 64.0;
        if (!a) letters_.emplace(b, Letter{static_cast<int>(letters_.size()), advance});
        else pairs_[(a << 32) | b] = advance;
    }
    beyond::Pixels soft{64, 64, {}};
    for (int j = 0; j < 64; j++) for (int i = 0; i < 64; i++) {
        const double r = std::hypot(i - 31.5, j - 31.5) / 32;
        soft.rgba.insert(soft.rgba.end(), {255, 255, 255, static_cast<uint8_t>(byte(std::exp(-5 * r * r) - 0.007))});
    }
    shadow_ = g_.add_texture(soft);
    return letters_.count('?') && shadow_ && g_.shader_works(type_) && g_.shader_works(heart_) && g_.shader_works(glyph_);
}

void Ink::quad(int texture_id, double x, double y, double w, double h, uint32_t colour, float u, float v, float du, float dv) const {
    auto* out = g_.quads(1, texture_id);
    const float l = float(x), r = float(x + w), t = float(y), b = float(y + h);
    out[0] = {l, t, colour, u, v};
    out[1] = {r, t, colour, u + du, v};
    out[2] = {r, b, colour, u + du, v + dv};
    out[3] = {l, b, colour, u, v + dv};
}

void Ink::block(double x, double y, double wide, double high, unsigned colour, double alpha) {
    const auto p = g_.plain();
    quad(p.texture, x, y, wide, high, paint(colour, alpha), p.u, p.v, 0, 0);
}

// The shade starts at an edge of the picture. Fade it out before it reaches the middle.
void Ink::fade(double x, double y, double wide, double high, unsigned colour, double alpha, bool across) {
    const auto p = g_.plain();
    const auto point = [&](double t, double side) -> beyond::Vertex {
        return {float(x + wide * (across ? t : side)), float(y + high * (across ? side : t)),
                paint(colour, alpha * (1 - smooth(0, 1, t))), p.u, p.v};
    };
    for (int i = 0; i < 16; i++) {
        const double a = i / 16., b = (i + 1) / 16.;
        auto* out = g_.quads(1, p.texture);
        out[0] = point(a, 0);
        out[1] = point(b, 0);
        out[2] = point(b, 1);
        out[3] = point(a, 1);
    }
}

// The same walk along the line measures it and draws it. The sheet has twenty cells across.
double Ink::line(std::string_view words, double high, double x, double y, uint32_t colour, double reveal) const {
    const double s = high / 40;
    const float du = 96.f / float(g_.width(sheet_)), dv = 96.f / float(g_.height(sheet_));
    double pen = 0;
    uint64_t previous = 0;
    for (size_t at = 0; at < words.size();) {
        const uint32_t c = beyond::read_character(words, at);
        auto pair = pairs_.find((previous << 32) | c);
        if (pair != pairs_.end()) pen += pair->second;
        auto found = letters_.find(c);
        const auto& letter = (found == letters_.end() ? letters_.at('?') : found->second);
        const int i = letter.index;
        if (colour && pen * s < reveal && c != ' ')
            quad(sheet_, x + (pen - 12) * s, y - 46 * s, 96 * s, 96 * s, colour, float(i % 20) * du, float(i / 20) * dv, du, dv);
        pen += letter.advance;
        previous = c;
    }
    return pen * s;
}

double Ink::width(std::string_view words, double high) const { return line(words, high, 0, 0, 0, 0); }

void Ink::text(std::string_view words, double middle, double y, double high, unsigned colour, double alpha, double revealed) {
    if (alpha <= 0 || revealed <= 0) return;
    const double w = width(words, high), x = std::round(middle - w / 2);
    g_.set_shader(type_);
    const float edge[] = {float(high * 14 / 40), 0.05f};
    g_.set_uniform(g_.find_uniform(type_, "u_Edge"), edge, 2);
    line(words, high, x, std::round(y) + 1, paint(0x0e0907, alpha), w * revealed);
    line(words, high, x, std::round(y), paint(colour, alpha), w * revealed);
    g_.set_shader(-1);
}

void Ink::heart(double x, double y, double size, double full, double flash, double gleam, double alpha) {
    g_.set_shader(heart_);
    const float edge = float(size * 10 / 48);
    g_.set_uniform(g_.find_uniform(heart_, "u_Edge"), &edge, 1);
    quad(glass_, x, y, size, size, byte(full) | byte(flash) << 8 | byte(gleam) << 16 | byte(alpha) << 24);
    g_.set_shader(-1);
}

double Ink::key_width(Key key, double high) const {
    if (!devices_.shows_controller()) return std::max(high * 1.5, width(key_name(key), high * 0.86) + high * 0.65);
    return std::max(21.0, high * 16 / 11) * (key >= Key::kRoll ? 1.25 : 1);
}

double Ink::hint(Key key, std::string_view word, double high) const {
    if (word.empty()) return key_width(key, high);
    return key_width(key, high) + 3 * high / 11 + width(word, high);
}

void Ink::hint(Key key, std::string_view word, double x, double y, double high, double alpha, double hold, unsigned colour) {
    const double wide = hint(key, word, high), size = key_width(key, high), cx = x - (wide - size) / 2;
    if (devices_.shows_controller()) {
        const auto kind = devices_.controllers.kind(devices_.controller_in_hand());
        const int id = texture("buttons/" + button(key, kind));
        const double side = size * 4 / 3;
        const float delta = float(0.25 / side), step[] = {delta, delta};
        g_.set_shader(glyph_);
        g_.set_uniform(g_.find_uniform(glyph_, "u_Step"), step, 2);
        quad(id, cx - side / 2, y - side / 2, side, side, paint(kCream, alpha));
        g_.set_shader(-1);
    } else {
        text(key_name(key), cx, y, high * 0.86, kGold, alpha);
    }
    text(word, x + (wide - width(word, high)) / 2, y, high, colour, alpha);
    if (hold > 0) {
        block(x - wide / 2, y + high, wide, high / 7, 0x160f12, alpha * 0.8);
        block(x - wide / 2, y + high, wide * hold, high / 7, kGold, alpha);
    }
}

void Ink::loading(int width_px, int height_px, double seconds, double done) {
    g_.clear(0xff100c09);
    g_.set_filter(true);
    const double s = std::min(width_px / 400., height_px / 300.), x = width_px / 2., y = height_px / 2.;
    const double pulse = 0.75 + 0.25 * std::cos(seconds * 6.28318530718 * 60 / 170);
    const double says = smooth(1, 2, seconds);
    const double steps = clamp((seconds - last_) * 60, 1, 30);
    last_ = seconds;
    if (there_ <= 0) part_ = 0;
    part_ = lerp(done, std::min(part_, done), std::pow(done < 1 ? 0.92 : 0.75, steps));
    there_ = std::min(says, there_ + steps / 30);
    const double wide = 72 * s * there_, half = wide * part_;
    if (wide > 0) block(x - wide, y - 0.4 * s, 2 * wide, 0.8 * s, kCream, 0.3 * there_);
    if (half > 0) block(x - half, y - s / 2, 2 * half, s, kGold, pulse);
    for (double at : {x - half, x + half}) quad(shadow_, at - 3 * s, y - 3 * s, 6 * s, 6 * s, paint(kGold, pulse));
    text("Loading", x, y + 14 * s, 7 * s, kCream, 0.8 * says);
    g_.set_filter(false);
}

}  // namespace reclaim
