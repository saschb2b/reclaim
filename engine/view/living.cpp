#include "view/living.h"

#include <algorithm>
#include <array>
#include <cmath>

#include "view/things.h"

#include "core/log.h"
#include "core/png.h"
#include "view/hero_shaders.h"
#include "view/shader_tools.h"
#include "view/shaders.h"

namespace beyond {

namespace {
constexpr float kDeep = 64;                                      // As for a hero (hero_figure.cpp): nothing is further from its middle,
constexpr double kAround = 0.34, kInside = 0.18, kApart = 0.7;   // how wide the lines are, and how much nearer something is that has one
constexpr int kGap = 2, kStep = 256;                             // pixels between two of them, and the steps in which their piece of the page grows

int read_texture(Graphics& graphics, const std::string& name, const char* what) {
    std::vector<uint8_t> file;
    Pixels picture;
    if (!HeroBody::read_file("models/living/" + name + what, file) || !read_png({file.data(), file.size()}, picture)) return 0;
    const bool is_large = picture.width > 256;  // The small one of all clay has no detail that could flicker, and a smaller one would mix its colours.
    const int texture = graphics.add_texture(picture);
    if (is_large) graphics.add_smaller(texture);
    return texture;
}
}  // namespace

bool LivingKind::open(Graphics& graphics, const std::string& name, int rows) {
    constexpr int kSmall = 540;  // as for a hero
    close(graphics);
    std::vector<uint8_t> file;
    std::string error = "its file is missing";
    if (!graphics.has_depths()) error = "this device has no depths";
    else if (HeroBody::read_file("models/living/" + name + ".glb", file) && body.read({file.data(), file.size()}, error)) {
        body.keep_skin(rows <= kSmall);
        colour = read_texture(graphics, name, "-colour.png"), shape = read_texture(graphics, name, "-shape.png");
        if (!colour) colour = read_texture(graphics, "clay", "-colour.png");
        if (!shape) shape = read_texture(graphics, "clay", "-shape.png");
        if (colour && shape) mesh = graphics.add_mesh(body.corners.data(), body.corners.size() / 4);
        else error = "its pictures are missing";
        body.corners = {};
    }
    if (!mesh) log_line("%s cannot be drawn: %s", name.c_str(), error.c_str()), close(graphics);
    return is_there();
}

void LivingKind::close(Graphics& graphics) {
    for (int* const texture : {&colour, &shape}) {
        if (*texture) graphics.remove_texture(*texture);
        *texture = 0;
    }
    if (mesh) graphics.remove_block(mesh);
    mesh = 0;
    body = {};
}

void LivingPage::close() {
    for (int* const texture : {&seen_[0], &seen_[1]}) {
        if (*texture) graphics_.remove_texture(*texture);
        *texture = 0;
    }
    all_.clear();
    made_wide_ = made_high_ = wide_ = high_ = 0;
}

void LivingPage::lay(const std::vector<Stand>& stands, const TiltedCamera& camera, int fine, int wide) {
    constexpr double kAside = 24, kAbove = 40, kBelow = 60;  // As on the page of figures: their shadows reach so far.
    all_.clear();
    next_ = 0, fine_ = fine, rows_ = 1 / camera.upright();
    const int before = wide_ == 0 ? 0 : high_;
    wide_ = wide;
    for (const Stand& stand : stands) {
        if (!stand.living) continue;
        const Living& living = *stand.living;
        One one{living.kind, {}, {}, living.size, {}, {}, {}, 0, 0, 0, 0, {}};
        const HeroBody& body = living.kind->body;
        const double turned = -(living.turned + (camera.is_around() ? camera.turn() : 0)) * 3.14159265358979 / 180, level = camera.sine(), high = camera.cosine();
        one.right = {std::cos(turned), 0, -std::sin(turned)}, one.eye = {std::sin(turned) * level, high, std::cos(turned) * level}, one.up = cross(one.eye, one.right);
        body.bend(living.pose, bent_, {});
        one.sizes = body.turns(living.pose, {}, one.turns);
        double left = 0, top = 0, right = 0, low = 0;
        for (size_t i = 0; i < body.bones.size(); i++) {
            const HeroBody::Bone& bone = body.bones[i];
            if (bone.low[0] > bone.high[0]) continue;
            for (int corner = 0; corner < 8; corner++) {
                const float at[3] = {bone.at[0] + (corner & 1 ? bone.high : bone.low)[0], bone.at[1] + (corner & 2 ? bone.high : bone.low)[1], bone.at[2] + (corner & 4 ? bone.high : bone.low)[2]};
                const float* const row = &bent_[12 * i];
                const auto moved = [&](int k) { return static_cast<double>((row[4 * k] * at[0] + row[4 * k + 1] * at[1] + row[4 * k + 2] * at[2] + row[4 * k + 3]) * living.size); };
                const Vector place{moved(0), moved(1), moved(2)};
                const double across = dot(place, one.right), down = -dot(place, one.up) * rows_;
                left = std::min(left, across), right = std::max(right, across), top = std::min(top, down), low = std::max(low, down);
            }
        }
        one.left = static_cast<int>(std::floor(left)) - 1, one.top = static_cast<int>(std::floor(top)) - 1;
        one.width = static_cast<int>(std::floor(right)) + 2 - one.left, one.height = static_cast<int>(std::floor(low)) + 2 - one.top;
        const double x = stand.middle, y = stand.spot.foot;
        if (x + one.left < camera.last_column(kAside) && x + one.left + one.width > camera.first_column(kAside) && y + one.top < camera.south() + kAbove && y + low > camera.north() - kBelow) {
            one.cell.width = one.width * fine, one.cell.height = one.height * fine;
            wide_ = std::max(wide_, one.cell.width + kGap);
        }
        all_.push_back(std::move(one));
    }
    int x = 0, y = kGap, row = 0;
    for (One& one : all_) {
        if (one.cell.width == 0) continue;
        if (x + one.cell.width + kGap > wide_) x = 0, y += row + kGap, row = 0;
        one.cell.x = x, one.cell.y = y;
        x += one.cell.width + kGap, row = std::max(row, one.cell.height);
    }
    const int needed = row > 0 ? (y + row + kGap + kStep - 1) / kStep * kStep : 0;
    high_ = needed > 0 ? std::max(needed, before) : 0;
}

void LivingPage::give(Stand& stand, int top, float feet) {
    const One& one = all_[next_++];
    if (one.cell.width == 0) return;
    stand.figure = {{one.cell.x, one.cell.y + top, one.cell.width, one.cell.height}, static_cast<float>(stand.middle) + static_cast<float>(one.left), feet + static_cast<float>(one.top), fine_, 1, true};
}

void LivingPage::add_shaders() {
    if (shaders_[0] >= 0) return;
    const std::string first = kPrecision, sloped = "#define SLOPES\n";
    texts_ = {first + kHeroVertex, first + kHeroFragment, first + sloped + kHeroVertex, first + sloped + kHeroFragment, first + kPlainVertex, first + kHeroPaintFragment, first + kHeroShapeFragment};
    shaders_[kColours] = graphics_.add_shader("colours of the living", texts_[0], texts_[1]);
    shaders_[kSlopes] = graphics_.add_shader("surface of the living", texts_[2], texts_[3]);
    shaders_[kPaint] = graphics_.add_shader("the living on their page", texts_[4], texts_[5]);
    shaders_[kShape] = graphics_.add_shader("shape of the living on their page", texts_[4], texts_[6]);
}

void LivingPage::draw_bodies(int surface, Shader shader) {
    graphics_.set_target(surface);
    graphics_.set_view(0, 0, 1, 1, {0, 0, made_wide_, made_high_});
    graphics_.clear(0);
    graphics_.clear_depth();
    graphics_.set_depth(Graphics::kTested | Graphics::kHiding);
    graphics_.set_shader(shaders_[shader]);
    graphics_.set_filter(true);
    const auto uniform = [&](const char* name) { return graphics_.find_uniform(graphics_.shader(), name); };
    const int bones = uniform("Bones"), grows = uniform("Grows"), grown = uniform("Grown");
    for (const One& one : all_) {
        if (one.cell.width == 0) continue;
        graphics_.set_view(static_cast<float>(one.left), static_cast<float>(one.top), static_cast<float>(one.width), static_cast<float>(one.height), one.cell);
        graphics_.set_uniform(bones, one.turns.data(), one.turns.size());
        const float size = one.sizes.all * one.size;
        const auto put_way = [&](const char* name, const Vector& way, float more) { put(graphics_, name, {static_cast<float>(way.x) * size, static_cast<float>(way.y) * size, static_cast<float>(way.z) * size, more}); };
        put_way("Right", one.right, 0);
        put_way("Up", one.up, static_cast<float>(rows_));
        put_way("Eye", one.eye, 1 / kDeep);
        std::array<float, 8> more{};
        std::array<float, 2> which{};
        for (size_t i = 0; i < which.size(); i++) {
            const HeroBody::Sizes::Grown& large = one.sizes.grown[i];
            std::copy_n(one.kind->body.bones[static_cast<size_t>(large.bone)].at, 3, more.begin() + static_cast<std::ptrdiff_t>(4 * i));
            more[4 * i + 3] = large.more, which[i] = static_cast<float>(large.bone);
        }
        graphics_.set_uniform(grows, more.data(), more.size());
        graphics_.set_uniform(grown, which.data(), which.size());
        uint32_t quads = 0;
        for (const HeroBody::Part& part : one.kind->body.parts) quads += part.quads;
        graphics_.draw_mesh(one.kind->mesh, 0, quads, shader == kColours ? one.kind->colour : one.kind->shape);
    }
    graphics_.set_depth(0);
    graphics_.set_filter(false);
    graphics_.reset_target();
}

void LivingPage::finish(int to, Shader shader, int top, int painted) {
    graphics_.set_target(to);
    graphics_.set_shader(shaders_[shader]);
    const float across = 1 / static_cast<float>(made_wide_), down = 1 / static_cast<float>(made_high_), page = 1 / static_cast<float>(graphics_.width(to)), rows = 1 / static_cast<float>(graphics_.height(to));
    const float around = static_cast<float>(std::max(kAround * fine_, 1.0)), inside = static_cast<float>(std::max(kInside * fine_, 0.8));
    put(graphics_, "Lines", {around * across, around * down, inside * across, inside * down});
    put(graphics_, "Step", static_cast<float>(kApart / (2 * static_cast<double>(kDeep))));
    put(graphics_, "Flash", 0.0f);
    put_texture(graphics_, "Slopes", seen_[1], 0);
    put_texture(graphics_, "Depths", depths_[0], 0);
    if (painted) {
        put_texture(graphics_, "Painted", painted, 0);
        put(graphics_, "OnPage", {0, static_cast<float>(top) * rows, page / across, rows / down});
    }
    put_part(graphics_, seen_[0], {0, static_cast<float>(top), static_cast<float>(wide_), static_cast<float>(top + high_)}, {0, 0, static_cast<float>(wide_) * across, static_cast<float>(high_) * down});
    graphics_.set_shader(-1);
    graphics_.reset_target();
}

void LivingPage::draw(int colours, int shapes, int top) {
    if (high_ == 0) return;
    add_shaders();
    if (made_wide_ != wide_ || made_high_ != high_) {
        made_wide_ = wide_, made_high_ = high_;
        for (int i = 0; i < 2; i++) {
            if (seen_[i]) graphics_.remove_texture(seen_[i]);
            seen_[i] = graphics_.add_surface(wide_, high_);
            depths_[i] = graphics_.add_depth(seen_[i]);
        }
    }
    const bool blending = graphics_.blending();
    graphics_.set_blending(false);
    draw_bodies(seen_[0], kColours);
    draw_bodies(seen_[1], kSlopes);
    finish(colours, kPaint, top, 0);
    if (shapes) finish(shapes, kShape, top, colours);
    graphics_.set_blending(blending);
}

}  // namespace beyond
