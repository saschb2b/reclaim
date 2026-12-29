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

constexpr unsigned kShade = 0x090706;

uint32_t byte(double n) { return static_cast<uint32_t>(std::round(std::clamp(n, 0.0, 1.0) * 255)); }

uint32_t paint(unsigned rgb, double alpha) {
    return (byte(alpha) << 24) | ((rgb & 255) << 16) | (rgb & 0xff00) | (rgb >> 16);
}

bool is_shoulder(Key key) { return key != Key::kMove && binding(key).pad >= 4 && binding(key).pad < 8; }
const char* key_name(Key key) { return key == Key::kMove ? "WASD" : binding(key).name; }

std::string button_name(Key key, beyond::ControllerKind kind) {
    using Family = beyond::ControllerFamily;
    const auto family = family_of(kind);
    const int place = binding(key).pad;
    if (place >= 4) {
        const bool left = place == 4, trigger = place == 7;
        if (family == Family::kPlayStation) return trigger ? "playstation_trigger_r2" : left ? "playstation_trigger_l1" : "playstation_trigger_r1";
        if (family == Family::kNintendo) return trigger ? "switch_button_zr" : left ? "switch_button_l" : "switch_button_r";
        if (kind == beyond::ControllerKind::kSteamDeck || kind == beyond::ControllerKind::kSteam2026)
            return trigger ? "steamdeck_button_r2" : left ? "steamdeck_button_l1" : "steamdeck_button_r1";
        if (family == Family::kSteam) return trigger ? "steam_rt" : left ? "steam_lb" : "steam_rb";
        return trigger ? "xbox_rt" : left ? "xbox_lb" : "xbox_rb";
    }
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

bool Ink::open(Letters& letters, const std::string& name) {
    letters.sheet = texture(name);
    std::vector<uint8_t> file;
    if (!letters.sheet || !read_model("interface/" + name + ".bin", file)) return false;
    const beyond::Bytes metrics{file.data(), file.size()};
    for (size_t i = 0; metrics.has(i, 6); i += 6) {
        const uint64_t a = metrics.u16(i);
        const uint32_t b = metrics.u16(i + 2);
        const double advance = metrics.i16(i + 4) / 64.0;
        if (!a) letters.all.emplace(b, Letter{static_cast<int>(letters.all.size()), advance});
        else letters.pairs[(a << 32) | b] = advance;
    }
    return letters.all.count('?') != 0;
}

bool Ink::open() {
    type_ = g_.add_shader("Round", kVertex, kLetter);
    heart_ = g_.add_shader("Heart", kVertex, kHeart);
    glyph_ = g_.add_shader("Button", kVertex, kGlyph);
    glass_ = texture("heart");
    signs_ = texture("signs");
    if (!glass_ || !signs_ || !open(faces_[0], "head") || !open(faces_[1], "text")) return false;
    beyond::Pixels soft{64, 64, {}};
    for (int j = 0; j < 64; j++) for (int i = 0; i < 64; i++) {
        const double r = std::hypot(i - 31.5, j - 31.5) / 32;
        soft.rgba.insert(soft.rgba.end(), {255, 255, 255, static_cast<uint8_t>(byte(std::exp(-5 * r * r) - 0.007))});
    }
    shadow_ = g_.add_texture(soft);
    return shadow_ && g_.shader_works(type_) && g_.shader_works(heart_) && g_.shader_works(glyph_);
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
double Ink::line(const Letters& letters, std::string_view words, double high, double x, double y, uint32_t colour, double reveal) const {
    const double s = high / 40;
    const float du = 96.f / float(g_.width(letters.sheet)), dv = 96.f / float(g_.height(letters.sheet));
    double pen = 0;
    uint64_t previous = 0;
    for (size_t at = 0; at < words.size();) {
        const uint32_t c = beyond::read_character(words, at);
        const auto pair = letters.pairs.find((previous << 32) | c);
        if (pair != letters.pairs.end()) pen += pair->second;
        const auto found = letters.all.find(c);
        const auto& letter = (found == letters.all.end() ? letters.all.at('?') : found->second);
        const int i = letter.index;
        if (colour && pen * s < reveal && c != ' ')
            quad(letters.sheet, x + (pen - 12) * s, y - 46 * s, 96 * s, 96 * s, colour, float(i % 20) * du, float(i / 20) * dv, du, dv);
        pen += letter.advance;
        previous = c;
    }
    return pen * s;
}

void Ink::text(std::string_view words, double middle, double y, double high, unsigned colour, double alpha, double revealed, Face face) {
    write(face, words, middle - width(words, high, face) / 2, y, high, colour, alpha, revealed);
}

void Ink::write(Face face, std::string_view words, double left, double y, double high, unsigned colour, double alpha, double revealed, bool stands) {
    if (alpha <= 0 || revealed <= 0 || words.empty()) return;
    const double x = stands ? std::round(left) : left, middle = stands ? std::round(y) : y, all = wide(face, words, high), shown = revealed < 1 ? all * revealed : 1e9;
    shade(x + all / 2, y, all + 3 * high, 3.4 * high, (stands ? 0.5 : 0.63) * alpha);  // a voice has no dark side of the picture to help it
    g_.set_shader(type_);
    const float edge[] = {float(high * 14 / 40), 0.05f};
    g_.set_uniform(g_.find_uniform(type_, "u_Edge"), edge, 2);
    line(letters(face), words, high, x, middle, paint(kShade, (stands ? 0.55 : 0.85) * alpha), shown);
    line(letters(face), words, high, x, middle, paint(colour, alpha), shown);
    g_.set_shader(-1);
}

void Ink::stroke(double x, double y, double to_x, double to_y, double thick, double alpha) {
    const double far = length(to_x - x, to_y - y);
    if (alpha <= 0 || far <= 0) return;
    const double across = (to_y - y) / far, down = -(to_x - x) / far;
    const auto p = g_.plain();
    // Full in the middle, and nothing at `half`
    const auto band = [&](double half, double full, unsigned colour, double light) {
        const double ends[] = {-half, -full, full, half};
        for (int i = 0; i < 3; i++) {
            auto* out = g_.quads(1, p.texture);
            const uint32_t from = paint(colour, i == 0 ? 0 : light), to = paint(colour, i == 2 ? 0 : light);
            const auto corner = [&](double at_x, double at_y, double side, uint32_t tint) -> beyond::Vertex {
                return {float(at_x + across * side), float(at_y + down * side), tint, p.u, p.v};
            };
            out[0] = corner(x, y, ends[i], from), out[1] = corner(x, y, ends[i + 1], to);
            out[2] = corner(to_x, to_y, ends[i + 1], to), out[3] = corner(to_x, to_y, ends[i], from);
        }
    };
    band(2.5 * thick + 1, 0.5 * thick, kShade, 0.45 * alpha);
    band(0.5 * thick + 0.5, std::max(0.0, 0.5 * thick - 0.5), kWhite, 0.92 * alpha);
}

void Ink::corner(double wide, double high, double height, double alpha) {
    quad(shadow_, 0, height - high, wide, high, paint(kShade, alpha), 0.5f, 0, 0.5f, 0.5f);
}

// A cell of the sheet with the signs, or a part of it from left to right, which may be wider than it is.
void Ink::part(Sign sign, double x, double y, double side, double turn, uint32_t colour, double from, double to, double stretch) const {
    const double cell = side * 96 / 72, c = std::cos(turn), s = std::sin(turn);
    const float du = 1.f / static_cast<float>(g_.width(signs_) / g_.height(signs_)), u = static_cast<float>(sign) * du;
    auto* out = g_.quads(1, signs_);
    const auto corner = [&](double across, double down) -> beyond::Vertex {
        const double px = (across - (from + to) / 2) * cell * stretch, py = (down - 0.5) * cell;
        return {float(x + px * c - py * s), float(y + px * s + py * c), colour, u + static_cast<float>(across) * du, static_cast<float>(down)};
    };
    out[0] = corner(from, 0), out[1] = corner(to, 0), out[2] = corner(to, 1), out[3] = corner(from, 1);
}

// Dark that nobody sees as a shape: round at both ends, and gone before its edge
void Ink::shade(double x, double y, double wide, double high, double alpha) {
    if (!on_land) return;
    const double end = std::min(high, wide) / 2, middle = wide - 2 * end;
    const uint32_t colour = paint(kShade, alpha);
    quad(shadow_, x - wide / 2, y - high / 2, end, high, colour, 0, 0, 0.5f, 1);
    if (middle > 0) quad(shadow_, x - middle / 2, y - high / 2, middle, high, colour, 0.5f, 0, 0, 1);
    quad(shadow_, x + wide / 2 - end, y - high / 2, end, high, colour, 0.5f, 0, 0.5f, 1);
}

void Ink::sign(Sign sign, double x, double y, double side, double turn, unsigned colour, double alpha) {
    if (alpha <= 0) return;
    shade(x, y, 2.1 * side, 2.1 * side, 0.6 * alpha);
    g_.set_shader(type_);
    const float edge[] = {float(side * 14 / 72), 0.05f};
    g_.set_uniform(g_.find_uniform(type_, "u_Edge"), edge, 2);
    part(sign, x, y, side, turn, paint(kShade, 0.35 * alpha));
    part(sign, x, y, side, turn, paint(colour, alpha));
    g_.set_shader(-1);
}

// Each side of the line runs out over one pixel. Two parts of it share their corners, so nothing lies on itself.
void Ink::pen(const std::vector<Point>& given, double thick, unsigned colour, double alpha) {
    std::vector<Point> path;
    for (const Point& one : given) if (path.empty() || length(one.x - path.back().x, one.y - path.back().y) > 0.05) path.push_back(one);
    if (path.size() < 2 || alpha <= 0) return;
    const bool closed = path.size() > 3 && length(path.front().x - given.back().x, path.front().y - given.back().y) < 0.06;
    if (closed && length(path.front().x - path.back().x, path.front().y - path.back().y) < 0.06) path.pop_back();
    const size_t count = path.size();
    const auto across = [&](size_t i) {  // of the part from this point to the next one
        const Point &a = path[i % count], &b = path[(i + 1) % count];
        const double far = length(b.x - a.x, b.y - a.y);
        return Point{(b.y - a.y) / far, (a.x - b.x) / far};
    };
    std::vector<Point> aside(count);
    for (size_t i = 0; i < count; i++) {
        const bool first = !closed && i == 0, last = !closed && i + 1 == count;
        const Point one = across(first ? 0 : i + count - 1), two = across(last ? i - 1 : i);
        const Point sum{one.x + two.x, one.y + two.y};
        const double by = std::max(0.3, (sum.x * sum.x + sum.y * sum.y) / 2);
        aside[i] = first ? two : last ? one : Point{sum.x / by, sum.y / by};
    }
    const auto p = g_.plain();
    const double full = std::max(0.0, thick / 2 - 0.5), ends[] = {-thick / 2 - 0.5, -full, full, thick / 2 + 0.5};
    const uint32_t light = paint(colour, alpha * std::min(1.0, thick)), none = paint(colour, 0);
    for (size_t i = 0; i + (closed ? 0 : 1) < count; i++) {
        const size_t k = (i + 1) % count;
        const auto at = [&](size_t which, double side, uint32_t tint) -> beyond::Vertex {
            return {float(path[which].x + aside[which].x * side), float(path[which].y + aside[which].y * side), tint, p.u, p.v};
        };
        for (int band = 0; band < 3; band++) {
            const uint32_t from = band == 0 ? none : light, to = band == 2 ? none : light;
            auto* out = g_.quads(1, p.texture);
            out[0] = at(i, ends[band], from), out[1] = at(i, ends[band + 1], to), out[2] = at(k, ends[band + 1], to), out[3] = at(k, ends[band], from);
        }
    }
}

// The key fills 0.72 of its field. Its two ends keep their shape, and what lies between them is as wide as it has to be.
void Ink::key(std::string_view name, double left, double y, double across, double high, double alpha, unsigned tint) {
    const double letters = high * 0.50, words = wide(Face::kText, name, letters);
    const double side = high / 0.72, end = side * 96 / 72 * 0.5, outside = end - high / 2, middle = across - high;
    g_.set_shader(type_);
    const float edge[] = {float(side * 14 / 72), 0.05f};
    g_.set_uniform(g_.find_uniform(type_, "u_Edge"), edge, 2);
    const uint32_t colour = paint(tint, alpha);
    part(Sign::kKey, left - outside + end / 2, y, side, 0, colour, 0, 0.5);
    if (middle > 0) part(Sign::kKey, left + across / 2, y, side, 0, colour, 0.49, 0.51, middle / (0.02 * 2 * end));
    part(Sign::kKey, left + across + outside - end / 2, y, side, 0, colour, 0.5, 1);
    line(faces_[static_cast<size_t>(Face::kText)], name, letters, left + (across - words) / 2, std::round(y), paint(0x1c1612, alpha), 1e9);
    g_.set_shader(-1);
}

double Ink::button(Key key, double left, double y, double high, double alpha, unsigned tint) {
    if (!devices_.shows_controller()) {
        const std::string_view name = key_name(key);
        const double across = std::max(high, wide(Face::kText, name, high * 0.50) + high * 0.55);
        if (alpha > 0) this->key(name, left, y, across, high, alpha, tint);
        return across;
    }
    if (key == Key::kMove) {
        sign(Sign::kStick, left + high / 2, y, high / 0.88, 0, tint, alpha);
        return high;
    }
    // Those of the shoulders are flat, and their letters small. So they are drawn larger.
    const double across = high * (is_shoulder(key) ? 1.5 : 1), side = high * 4 / 3 * (is_shoulder(key) ? 1.25 : 1);
    if (alpha <= 0) return across;
    const int id = texture("buttons/" + button_name(key, devices_.controllers.kind(devices_.controller_in_hand())));
    const float delta = float(0.25 / side), step[] = {delta, delta};
    g_.set_shader(glyph_);
    g_.set_uniform(g_.find_uniform(glyph_, "u_Step"), step, 2);
    quad(id, left + across / 2 - side / 2, y - side / 2, side, side, paint(tint, alpha));
    g_.set_shader(-1);
    return across;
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
    return std::max(21.0, high * 16 / 11) * (is_shoulder(key) ? 1.25 : 1);
}

double Ink::hint(Key key, std::string_view word, double high) const {
    if (word.empty()) return key_width(key, high);
    return key_width(key, high) + 3 * high / 11 + width(word, high);
}

void Ink::hint(Key key, std::string_view word, double x, double y, double high, double alpha, double hold, unsigned colour) {
    const double wide = hint(key, word, high), size = key_width(key, high), cx = x - (wide - size) / 2;
    if (devices_.shows_controller()) {
        const auto kind = devices_.controllers.kind(devices_.controller_in_hand());
        const int id = texture("buttons/" + button_name(key, kind));
        const double side = size * 4 / 3;
        const float delta = float(0.25 / side), step[] = {delta, delta};
        g_.set_shader(glyph_);
        g_.set_uniform(g_.find_uniform(glyph_, "u_Step"), step, 2);
        quad(id, cx - side / 2, y - side / 2, side, side, paint(kCream, alpha));
        g_.set_shader(-1);
    } else {
        text(binding(key).name, cx, y, high * 0.86, kGold, alpha);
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
