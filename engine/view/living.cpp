#include "view/living.h"

#include <algorithm>
#include <array>
#include <cmath>

#include "view/meadow.h"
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
    if (grass_) graphics_.remove_block(grass_);
    grass_ = 0, room_ = 0;
    all_.clear();
    made_wide_ = made_high_ = wide_ = high_ = 0;
}

void LivingPage::lay(const std::vector<Stand>& stands, const TiltedCamera& camera, int fine, int wide) {
    constexpr double kAside = 24, kAbove = 40, kBelow = 60;  // As on the page of figures: their shadows reach so far.
    all_.clear();
    cards_.clear();
    next_ = 0, fine_ = fine, rows_ = 1 / camera.upright();
    const int before = wide_ == 0 ? 0 : high_;
    wide_ = wide;
    for (const Stand& stand : stands) {
        if (!stand.living) continue;
        const Living& living = *stand.living;
        One one{living.kind, {}, {}, living.size, {}, {}, {}, 0, 0, 0, 0, {}, std::clamp(living.line, 0.0f, 1.0f), living.in_ground ? living.buried : -1000.0f, {}, {living.earth[0], living.earth[1], living.earth[2], living.cracks}, 0, 0, 0, {}};
        for (size_t i = 0; i < living.holds.size(); i++) one.holds[i] = living.holds[i].is_there() ? &living.holds[i] : nullptr;
        for (size_t i = 0; i < std::min(living.gaps.size(), Living::kGaps); i++) std::copy_n(living.gaps[i].at, 3, &one.gaps[4 * i]), one.gaps[4 * i + 3] = living.gaps[i].wide;
        const HeroBody& body = living.kind->body;
        const double turned = -(living.turned + (camera.is_around() ? camera.turn() : 0)) * 3.14159265358979 / 180, level = camera.sine(), high = camera.cosine();
        one.right = {std::cos(turned), 0, -std::sin(turned)}, one.eye = {std::sin(turned) * level, high, std::cos(turned) * level}, one.up = cross(one.eye, one.right);
        body.bend(living.pose, bent_, {});
        one.sizes = body.turns(living.pose, {}, one.turns);
        double left = 0, top = 0, right = 0, low = 0;
        const auto make_room = [&](const Vector& at) {
            const Vector place = at * static_cast<double>(living.size);
            const double across = dot(place, one.right), down = -dot(place, one.up) * rows_;
            left = std::min(left, across), right = std::max(right, across), top = std::min(top, down), low = std::max(low, down);
        };
        for (size_t i = 0; i < body.bones.size(); i++) {
            const HeroBody::Bone& bone = body.bones[i];
            if (bone.low[0] > bone.high[0]) continue;
            for (int corner = 0; corner < 8; corner++) {
                const float at[3] = {bone.at[0] + (corner & 1 ? bone.high : bone.low)[0], bone.at[1] + (corner & 2 ? bone.high : bone.low)[1], bone.at[2] + (corner & 4 ? bone.high : bone.low)[2]};
                const float* const row = &bent_[12 * i];
                const auto moved = [&](int k) { return static_cast<double>(row[4 * k] * at[0] + row[4 * k + 1] * at[1] + row[4 * k + 2] * at[2] + row[4 * k + 3]); };
                make_room({moved(0), moved(1), moved(2)});
            }
        }
        for (const Living::Holds* const held : one.holds) {  // However it is turned, it stays within this ball.
            if (!held) continue;
            const HeroBody::Bone& bone = held->kind->body.bones[static_cast<size_t>(held->part)];
            double reach = 0;
            for (int k = 0; k < 3; k++) reach += std::pow(std::max(std::fabs(static_cast<double>(bone.low[k])), std::fabs(static_cast<double>(bone.high[k]))), 2);
            reach = std::sqrt(reach);
            const Vector at{static_cast<double>(held->at[0]), static_cast<double>(held->at[1]), static_cast<double>(held->at[2])};
            for (const Vector& way : {one.right, one.up}) make_room(at + way * reach), make_room(at - way * reach);
        }
        one.left = static_cast<int>(std::floor(left)) - 1, one.top = static_cast<int>(std::floor(top)) - 1;
        one.width = static_cast<int>(std::floor(right)) + 2 - one.left, one.height = static_cast<int>(std::floor(low)) + 2 - one.top;
        const double x = stand.middle, y = stand.spot.foot;
        if (x + one.left < camera.last_column(kAside) && x + one.left + one.width > camera.first_column(kAside) && y + one.top < camera.south() + kAbove && y + low > camera.north() - kBelow) {
            one.cell.width = one.width * fine, one.cell.height = one.height * fine;
            wide_ = std::max(wide_, one.cell.width + kGap);
            if (!body.tufts.empty()) plant(one, stand, camera);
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

// What grows on it stands upright as the meadow does, whichever way its bones lie. On what leans it is shorter, and hangs to that side, and from what lies upside down nothing grows.
void LivingPage::plant(One& one, const Stand& stand, const TiltedCamera& camera) {
    constexpr double kFeet = 2, kLeast = 0.12, kHides = 0.25;
    // What grows on it is what grows on dry land, but not the same on any two.
    enum OnIt { kGrass, kHeather, kShort, kLong, kCoarse, kEars, kKinds };
    const auto grows = static_cast<OnIt>(stand.living->number % kKinds);
    const double hue = 0.68 + 0.13 * std::fmod(stand.living->number * 0.618, 1.0);
    int tufts = 0;
    const HeroBody& body = one.kind->body;
    const Vector south = cross(one.right, {0, 1, 0});
    std::vector<MeadowCard> behind, before;
    // A ball for what hangs on each bone, so that nothing grows through what is nearer to the eye
    struct Ball {
        Vector at;
        double half;
        int bone;
    };
    std::vector<Ball> balls;
    for (size_t i = 0; i < body.bones.size(); i++) {
        const HeroBody::Bone& bone = body.bones[i];
        if (bone.low[0] > bone.high[0]) continue;
        const float* const row = &bent_[12 * i];
        float middle[3], wide[3];
        for (int k = 0; k < 3; k++) middle[k] = bone.at[k] + (bone.low[k] + bone.high[k]) / 2, wide[k] = (bone.high[k] - bone.low[k]) / 2;
        const auto moved = [&](int k) { return static_cast<double>(row[4 * k] * middle[0] + row[4 * k + 1] * middle[1] + row[4 * k + 2] * middle[2] + row[4 * k + 3]); };
        balls.push_back({{moved(0), moved(1), moved(2)}, static_cast<double>(wide[0] + wide[1] + wide[2]) / 3, static_cast<int>(i)});
    }
    const auto is_covered = [&](const Vector& at, const HeroBody::Tuft& tuft) {
        return std::any_of(balls.begin(), balls.end(), [&](const Ball& ball) {
            if (ball.bone == tuft.bone || (tuft.part > 0 && ball.bone == tuft.other)) return false;
            const Vector way = ball.at - at;
            const double nearer = dot(way, one.eye), aside = std::hypot(dot(way, one.right), dot(way, one.up));
            return nearer > ball.half * 0.8 && aside < ball.half * 0.9;
        });
    };
    const auto is_missing = [&](const HeroBody::Tuft& tuft) {
        constexpr float kEdge = 1.2f;
        for (size_t i = 0; i < one.gaps.size() && one.gaps[i + 3] > 0; i += 4) {
            if (std::hypot(tuft.at[0] - one.gaps[i], tuft.at[1] - one.gaps[i + 1], tuft.at[2] - one.gaps[i + 2]) < one.gaps[i + 3] + kEdge) return true;
        }
        return false;
    };
    // It is combed in the same place as the meadow around it (Heavy in meadow_shaders.h).
    const Living& living = *stand.living;
    const auto combs = [&](const Vector& at) { return std::clamp((static_cast<double>(living.presses) + 12 - std::hypot(at.x, at.z - static_cast<double>(living.ahead))) / 10, 0.0, 1.0); };
    for (const HeroBody::Tuft& tuft : body.tufts) {
        if (is_missing(tuft)) continue;
        const auto turned = [&](const float (&of)[3], bool moves) {
            const auto by = [&](int bone) {
                const float* const row = &bent_[12 * static_cast<size_t>(bone)];
                const auto part = [&](int k) { return static_cast<double>(row[4 * k] * of[0] + row[4 * k + 1] * of[1] + row[4 * k + 2] * of[2] + (moves ? row[4 * k + 3] : 0.0f)); };
                return Vector{part(0), part(1), part(2)};
            };
            const double other = static_cast<double>(tuft.part);
            return tuft.part > 0 ? by(tuft.bone) * (1 - other) + by(tuft.other) * other : by(tuft.bone);
        };
        const Vector at = turned(tuft.at, true), way = turned(tuft.way, false);
        const double size = static_cast<double>(one.size);
        const double combed = combs(at * size), east = static_cast<double>(living.combs[0]) * combed, much = std::hypot(east, static_cast<double>(living.combs[1]) * combed);
        if (way.y < kLeast || (one.ground > -1 && at.y < static_cast<double>(one.ground) - 0.5)) continue;
        MeadowCard card;
        card.kind = MeadowCard::kStraw;
        card.x = stand.middle + stand.spot.aside + dot(at, one.right) * size, card.y = stand.spot.y - kFeet * camera.upright() / camera.cosine() + dot(at, south) * size, card.z = stand.spot.z + at.y * size;
        card.wide = static_cast<double>(tuft.wide), card.high = static_cast<double>(tuft.high) * std::min(1.0, 0.25 + 0.85 * way.y), card.count = tuft.count;
        card.high *= 1 - 0.35 * std::min(much, 1.0);
        card.lean = std::clamp(dot(way, one.right) * card.high * 0.7 + east * card.high * 0.9, -MeadowCard::kFarthest, MeadowCard::kFarthest);
        const double flat = static_cast<double>(living.lain) * std::clamp(static_cast<double>(tuft.at[0]) / 4 + 0.5, 0.0, 1.0);
        card.high *= 1 - 0.74 * flat, card.lean *= 1 + 0.8 * flat;
        card.number = static_cast<double>(tuft.number), card.hue = hue;
        const bool blooms = tufts++ % 5 < (grows == kHeather ? 3 : grows == kEars ? 1 : 0);
        if (grows == kShort) card.high *= 0.72;
        else if (grows == kLong) card.high *= 1.2, card.wide *= 0.85;
        else if (grows == kCoarse) card.high *= 0.9, card.wide *= 1.4;
        else if (blooms) card.count = 2, card.wide *= 0.5;
        std::vector<MeadowCard>& to = dot(way, one.eye) < kHides || (one.line > 0 && is_covered(at + way * 2.0, tuft)) ? behind : before;
        to.push_back(card);
        if (!blooms) continue;
        // Bells of heather along a twig, or the pale ears of a grass
        for (int bell = 0; bell < 3; bell++) {
            const double part = 1 - (grows == kHeather ? 0.22 : 0.12) * bell;
            MeadowCard bloom = card;
            bloom.kind = MeadowCard::kPetals, bloom.count = 1;
            bloom.x += card.lean * part * part + (bell - 1) * 0.6, bloom.y += 0.1, bloom.high = card.high * part, bloom.lean = 0;
            bloom.wide = grows == kHeather ? 0.62 : 0.42, bloom.hue = grows == kHeather ? 0.6 + 0.2 * card.number : 0.3, bloom.light = 0.8 + 0.08 * bell;
            to.push_back(bloom);
        }
    }
    one.first = static_cast<uint32_t>(cards_.size() / 4), one.behind = static_cast<uint32_t>(behind.size()), one.before = static_cast<uint32_t>(before.size());
    for (std::vector<MeadowCard>* const some : {&behind, &before}) {
        std::stable_sort(some->begin(), some->end(), [](const MeadowCard& a, const MeadowCard& b) { return a.y < b.y; });
        for (const MeadowCard& card : *some) card.add_to(cards_);
    }
}

void LivingPage::give(Stand& stand, int top, float feet) {
    const One& one = all_[next_++];
    if (one.cell.width == 0) return;
    stand.figure = {{one.cell.x, one.cell.y + top, one.cell.width, one.cell.height}, static_cast<float>(stand.middle) + static_cast<float>(one.left), feet + static_cast<float>(one.top), fine_, 1, true};
    stand.grass = {one.first, one.behind, one.before};
}

void LivingPage::add_shaders() {
    if (shaders_[0] >= 0) return;
    const std::string first = kPrecision, sloped = "#define SLOPES\n", ground = "#define GROUND\n";
    texts_ = {first + ground + kHeroVertex, first + ground + kHeroFragment, first + ground + sloped + kHeroVertex, first + ground + sloped + kHeroFragment, first + kPlainVertex, first + kHeroPaintFragment, first + kHeroShapeFragment};
    shaders_[kColours] = graphics_.add_shader("colours of the living", texts_[0], texts_[1]);
    shaders_[kSlopes] = graphics_.add_shader("surface of the living", texts_[2], texts_[3]);
    shaders_[kPaint] = graphics_.add_shader("the living on their page", texts_[4], texts_[5]);
    shaders_[kShape] = graphics_.add_shader("shape of the living on their page", texts_[4], texts_[6]);
}

void LivingPage::ask_for(std::vector<int>& programs, bool shapes) {
    add_shaders();
    for (const Shader shader : {kColours, kSlopes, kPaint}) programs.push_back(shaders_[shader]);
    if (shapes) programs.push_back(shaders_[kShape]);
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
    const int bones = uniform("Bones"), grows = uniform("Grows"), grown = uniform("Grown"), gaps = uniform("Gaps"), earth = uniform("Earth");
    for (const One& one : all_) {
        if (one.cell.width == 0) continue;
        graphics_.set_view(static_cast<float>(one.left), static_cast<float>(one.top), static_cast<float>(one.width), static_cast<float>(one.height), one.cell);
        graphics_.set_uniform(bones, one.turns.data(), one.turns.size());
        put(graphics_, "Ground", one.ground);
        graphics_.set_uniform(gaps, one.gaps.data(), one.gaps.size());
        graphics_.set_uniform(earth, one.earth.data(), one.earth.size());
        const float size = one.sizes.all * one.size;
        const auto put_way = [&](const char* name, const Vector& way, float more) { put(graphics_, name, {static_cast<float>(way.x) * size, static_cast<float>(way.y) * size, static_cast<float>(way.z) * size, more}); };
        put_way("Right", one.right, 0);
        put_way("Up", one.up, static_cast<float>(rows_));
        put_way("Eye", one.eye, 1 / kDeep);
        std::array<float, 12> more{};
        std::array<float, 3> which{};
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
        for (const Living::Holds* const held : one.holds) {
            if (held) draw_held(*held, shader);
        }
    }
    graphics_.set_depth(0);
    graphics_.set_filter(false);
    graphics_.reset_target();
}

// On the same piece of the page and with the same depths, right after the one who holds it. So Right, Up and Eye stay as they are.
void LivingPage::draw_held(const Living::Holds& held, Shader shader) {
    const LivingKind& kind = *held.kind;
    const size_t bone = static_cast<size_t>(held.part);
    HeroPose pose = kind.body.at_rest();
    pose.bones[bone].turn = held.turn;
    std::copy_n(held.at, 3, pose.bones[bone].at);
    std::vector<float> turns;
    kind.body.turns(pose, {}, turns);
    const auto uniform = [&](const char* name) { return graphics_.find_uniform(graphics_.shader(), name); };
    graphics_.set_uniform(uniform("Bones"), turns.data(), turns.size());
    const std::array<float, 4 * Living::kGaps> none{};
    graphics_.set_uniform(uniform("Gaps"), none.data(), none.size());
    const std::array<float, 12> nothing_grows{};
    graphics_.set_uniform(uniform("Grows"), nothing_grows.data(), nothing_grows.size());
    for (const HeroBody::Part& part : kind.body.parts) {
        if (part.name == kind.body.bones[bone].name) graphics_.draw_mesh(kind.mesh, part.first, part.quads, shader == kColours ? kind.colour : kind.shape);
    }
}

void LivingPage::finish(int to, Shader shader, int top, int painted) {
    graphics_.set_target(to);
    graphics_.set_shader(shaders_[shader]);
    const float across = 1 / static_cast<float>(made_wide_), down = 1 / static_cast<float>(made_high_), page = 1 / static_cast<float>(graphics_.width(to)), rows = 1 / static_cast<float>(graphics_.height(to));
    const float around = static_cast<float>(std::max(kAround * fine_, 1.0)), inside = static_cast<float>(std::max(kInside * fine_, 0.8));
    put(graphics_, "Step", static_cast<float>(kApart / (2 * static_cast<double>(kDeep))));
    put(graphics_, "Flash", 0.0f);
    put(graphics_, "Lit", 0.42f);
    put_texture(graphics_, "Slopes", seen_[1], 0);
    put_texture(graphics_, "Depths", depths_[0], 0);
    if (painted) {
        put_texture(graphics_, "Painted", painted, 0);
        put(graphics_, "OnPage", {0, static_cast<float>(top) * rows, page / across, rows / down});
    }
    const auto put_lines = [&](float much) { put(graphics_, "Lines", {around * across * much, around * down * much, inside * across * much, inside * down * much}); };
    const auto put_piece = [&](const Area& of) {
        const float left = static_cast<float>(of.x), up = static_cast<float>(of.y), right = left + static_cast<float>(of.width), low = up + static_cast<float>(of.height);
        put_part(graphics_, seen_[0], {left, static_cast<float>(top) + up, right, static_cast<float>(top) + low}, {left * across, up * down, right * across, low * down});
    };
    put_lines(1);
    put_piece({0, 0, wide_, high_});
    if (shader == kPaint) {  // Those with less of a line once more, each by itself
        for (const One& one : all_) {
            if (one.cell.width > 0 && one.line < 1) put_lines(one.line), put_piece(one.cell);
        }
    }
    graphics_.set_shader(-1);
    graphics_.reset_target();
}

void LivingPage::draw(int colours, int shapes, int top) {
    if (high_ == 0) return;
    if (const size_t count = cards_.size() / 4; count > room_) {
        constexpr size_t kMore = 128;
        if (grass_) graphics_.remove_block(grass_);
        room_ = (count / kMore + 1) * kMore;
        cards_.resize(4 * room_);
        grass_ = graphics_.add_loose_mesh(cards_.data(), room_);
    } else if (count > 0) {
        graphics_.change_mesh(grass_, 0, cards_.data(), count);
    }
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
