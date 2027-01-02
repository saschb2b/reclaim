// The way along the edge of the hole (docs/THE-EDGE.md), as a small world of its own. The player's game knows nothing of it yet.
//
//   edge                                    walk there: as in the game, N for night or morning, Esc ends it
//   edge --still WIDE HIGH X Y CLOCK NAME … pictures as NAME.png. X and Y begin at the corner of rim.h, CLOCK is the day from 0 to 1
//   edge --film CLOCK SECONDS NAME          NAME.mp4 of the way from her gate
//   edge --time [small] [CLOCK [X Y]]       how long a picture takes, with the graphics chip, at the nose or at X Y: with and without the wider view, and with and without the deep. small: 1280 by 720 at the lowest quality
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "core/png.h"
#include "draw/drawing.h"
#include "game/look/land_view.h"
#include "game/look/the_deep.h"
#include "game/play/engine.h"
#include "game/play/hand.h"
#include "system/clock.h"
#include "system/real_files.h"
#include "system/window.h"
#include "view/hero_body.h"

bool read_model(const std::string& path, std::vector<uint8_t>& to);

namespace {
using namespace reclaim;
using beyond::Clock;
using beyond::TiltedCamera;

constexpr double kMorning = 0.07, kNight = 0.70, kStep = 1.0 / 60;

struct Trial {
    beyond::Graphics& graphics;
    LandView& view;
    const Line way = rim::way();
    Rules r{7};
    TheDeep deep;
    beyond::Quality quality = beyond::Quality::kFull;
    Point leads{0, 1};
    double near = 0;
    double made_in = 0;  // seconds for the deep
    bool is_usual = false;  // It sees no more than anywhere else in the game.
    double spread = 1.085;  // so much more than usual the camera sees at the edge
    static constexpr double kLower = 57;  // and so much more of that lies below her

    Trial(beyond::Graphics& g, LandView& v) : graphics(g), view(v) {
        r.start_heath();
        r.land = rim::make();
        r.wolves.clear(), r.sleepers.clear(), r.old.clear(), r.people.clear(), r.places.clear();
        r.dog = {};
        r.cut = {};
        r.at_bench = true;  // No story goes on here.
        r.fire.assign(r.land.cells(), 0), r.ash.assign(r.land.cells(), 0), r.tag.assign(r.land.cells(), 0), r.seen.assign(r.land.cells(), 0);
        stand(way.front());
    }
    void stand(const Point& p) {
        r.hero.x = p.x, r.hero.y = p.y, r.hero.dir = kPi / 2;
        leads = rim::outward(p.x, p.y);
        near = wanted();
    }
    double wanted() const { return smooth(210, 44, -rim::beyond(r.hero.x, r.hero.y)); }
    TiltedCamera::Sides room() const {  // the most of it, wherever the hole lies
        const double across = 398 * spread, down = 224 * spread;
        return {across, down * 0.5, across * 0.5, down + kLower};
    }
    void open(const beyond::Size& size) {
        view.slack = room();
        const double before = Clock::now();
        deep.open(graphics, size, beyond::is_full(quality) ? 2 : 1);
        made_in = Clock::now() - before;
        view.over_the_edge = [this](const beyond::Hour& hour) {
            deep.draw(view.camera(), hour, r.time);
            draw_straw(hour);
        };
        view.open(size, quality);
        view.set_clouds(0.5);
        view.begin(r);
        while (view.prepare(r)) {}
        lean();
    }
    void lean() {
        const double much = is_usual ? 0 : near, across = 398 * spread * much, down = 224 * spread * much;
        const double left = clamp(0.5 - 0.5 * leads.x, 0.5, 1), below = clamp(0.5 + 0.5 * leads.y, 0.5, 1);
        view.draw_back({across * left, down * (1 - below) - kLower * much, across * (1 - left), down * below + kLower * much});
    }
    void step(const Input& input) {
        const double clock = r.clock;
        r.step(kStep, input);
        r.clock = clock;
        // By day the hole draws the wind in. At night it comes up over the edge.
        const Point out = rim::outward(r.hero.x, r.hero.y);
        const double turn = r.is_night() ? -1 : 1, much = 1 - std::pow(0.97, 1);
        leads.x += (out.x - leads.x) * much, leads.y += (out.y - leads.y) * much;
        near += (wanted() - near) * 0.035;
        r.wind.a = std::atan2(turn * leads.y, turn * leads.x), r.wind.strong = r.is_night() ? 0.9 : 0.35;
        r.wind.phase = Wind::kBlows, r.wind.t = 0;
        view.step(r, kStep);
        lean();
    }
    void line(const Point& a, double low, const Point& b, double high, double thickness, uint32_t colour) {
        const beyond::Graphics::Plain plain = graphics.plain();
        const TiltedCamera::Point p = view.camera().project(a.x, a.y, low), q = view.camera().project(b.x, b.y, high);
        const double far = std::max(length(q.x - p.x, q.y - p.y), 1e-3), x = -(q.y - p.y) / far * thickness / 2, y = (q.x - p.x) / far * thickness / 2;
        beyond::Vertex* const corner = graphics.quads(1, plain.texture);
        const auto at = [&](double left, double top) { return beyond::Vertex{static_cast<float>(left), static_cast<float>(top), colour, plain.u, plain.v}; };
        corner[0] = at(p.x + x, p.y + y), corner[1] = at(q.x + x, q.y + y), corner[2] = at(q.x - x, q.y - y), corner[3] = at(p.x - x, p.y - y);
    }
    static uint32_t colour_of(const beyond::Hour& hour, double red, double green, double blue, double alpha) {
        const beyond::LightThere there = beyond::light_beside_noon(hour);
        const auto byte = [](double part) { return static_cast<uint32_t>(std::lrint(255 * clamp(part, 0, 1))); };
        const auto lit = [](double own, float key, float around) { return own * (0.55 * static_cast<double>(key) + 0.45 * static_cast<double>(around)); };
        return byte(alpha) << 24 | byte(lit(blue, there.key.blue, there.around.blue)) << 16 | byte(lit(green, there.key.green, there.around.green)) << 8 |
               byte(lit(red, there.key.red, there.around.red));
    }
    void draw_straw(const beyond::Hour& hour) {
        const bool is_night = r.is_night();
        const int all = is_night ? 130 : 22;
        for (int i = 0; i < all; i++) {
            const double lasts = is_night ? 2.2 + 1.6 * hash(i, 1) : 5 + 3 * hash(i, 1), at = r.time / lasts + hash(i, 2), round = std::floor(at);
            const double cell = 640;  // Each has a place of its own on the land, again and again, so none goes with her.
            const double own_x = hash(i, round, 3) * cell, own_y = hash(i, round, 4) * cell;
            Point p{own_x + cell * std::floor((r.hero.x - own_x) / cell + 0.5), own_y + cell * std::floor((r.hero.y - own_y) / cell + 0.5)};
            for (int n = 0; n < 5; n++) {
                const Point out = rim::outward(p.x, p.y);
                const double d = rim::beyond(p.x, p.y);
                p.x -= out.x * d, p.y -= out.y * d;
            }
            const Point out = rim::outward(p.x, p.y);
            struct Spot { Point at; double z; };
            const auto spot = [&](double t) {
                t = is_night ? clamp(t, 0, 1) : 1 - clamp(t, 0, 1);
                const double sways = 7 * std::sin(6 * t + i), d = lerp(34, -150 - 90 * hash(i, round, 5), t) ;
                const double z = d > 0 ? -210 * std::pow(d / 34, 1.4) + 14 : 14 + 16 * std::sin(std::min(1.0, -d / 90) * kPi) * hash(i, 6) - 13 * smooth(40, 170, -d);
                return Spot{{p.x + out.x * d - out.y * sways, p.y + out.y * d + out.x * sways}, z};
            };
            const double t = at - round;
            const Spot a = spot(t);
            // It tumbles, or it would look like rain.
            const double turns = (is_night ? 9 : 4) * r.time * (0.6 + 0.8 * hash(i, 7)) + 6 * i, long_ = 1.7 + 1.1 * hash(i, 8);
            const Point by{long_ * std::cos(turns), 0.8 * long_ * std::sin(turns)};
            line({a.at.x - by.x, a.at.y - by.y}, a.z, {a.at.x + by.x, a.at.y + by.y}, a.z + 2 * std::sin(1.7 * turns), 1.0, colour_of(hour, 0.95, 0.78, 0.46, 0.9 * smooth(0, 0.12, t) * smooth(1, 0.85, t)));
        }
    }
};

// Along the way, as somebody walks who looks ahead
Input walk(const Trial& trial, size_t& next) {
    const Point at{trial.r.hero.x, trial.r.hero.y};
    while (next < trial.way.size() && length(trial.way[next].x - at.x, trial.way[next].y - at.y) < 16) next++;
    if (next >= trial.way.size()) return {};
    const Point to{trial.way[next].x - at.x, trial.way[next].y - at.y};
    const double far = length(to.x, to.y);
    Input input;
    input.x = to.x / far, input.y = to.y / far;
    return input;
}

struct Order {
    enum Kind { kWalk, kStill, kFilm, kTime } kind = kWalk;
    double clock = kMorning, seconds = 20;
    Point at = rim::kNose;  // where the time is taken
    beyond::Size size{1920, 1080};
    beyond::Quality quality = beyond::Quality::kFull;
    std::string name;
    struct Still { double x, y, clock; std::string name; };
    std::vector<Still> stills;
};

bool run(beyond::World& world, beyond::Window& window, beyond::Drawing& drawing, beyond::Input& devices, const Order& order) {
    beyond::ShaderSet shaders(drawing.graphics);
    auto& g = drawing.graphics;
    const beyond::Size size = order.size;
    const beyond::Rectangle whole{0, 0, static_cast<float>(size.width), static_cast<float>(size.height)};
    LandView view(world, drawing, shaders);
    Trial trial(g, view);
    trial.r.clock = order.clock;
    trial.quality = order.quality;
    size_t next = 1;
    g.set_window(size.width, size.height);
    trial.open(size);
    const int canvas = g.add_surface(size.width, size.height);
    const auto draw = [&] {
        g.set_target(canvas);
        g.set_view(0, 0, whole.right, whole.bottom, {0, 0, size.width, size.height});
        view.draw(trial.r, whole);
        g.reset_target();
    };
    const auto settle = [&](int pictures) {
        for (int i = 0; i < pictures; i++) {
            trial.step({});
            draw();
            g.end_picture();
        }
    };
    beyond::Pixels picture{size.width, size.height, std::vector<uint8_t>(static_cast<size_t>(size.width) * static_cast<size_t>(size.height) * 4)};
    for (const Order::Still& still : order.stills) {
        trial.stand({rim::kCorner.x + still.x, rim::kCorner.y + still.y});
        trial.r.clock = still.clock;
        view.look_at(trial.r.hero.x, trial.r.hero.y);
        settle(45);
        draw();
        g.read(canvas, {0, 0, size.width, size.height}, picture.rgba.data());
        g.end_picture();
        for (size_t i = 3; i < picture.rgba.size(); i += 4) picture.rgba[i] = 255;
        const auto bytes = beyond::write_png(picture);
        FILE* const file = std::fopen((still.name + ".png").c_str(), "wb");
        if (!file) return false;
        const bool ok = std::fwrite(bytes.data(), 1, bytes.size(), file) == bytes.size();
        std::fclose(file);
        if (!ok) return false;
    }
    if (order.kind == Order::kStill) return true;
    if (order.kind == Order::kTime) {
        // In turns, so that whatever else the computer does disturbs both alike
        trial.stand(order.at);
        view.look_at(trial.r.hero.x, trial.r.hero.y);
        settle(60);
        constexpr const char* kViews[] = {"The usual view, without the deep", "The wide view, without the deep", "The wide view, with the deep"};
        std::vector<double> times[3];
        uint8_t one[4];
        const auto deep = view.over_the_edge;
        for (int i = 0; i < 2400; i++) {
            const int which = i / 50 % 3;
            trial.is_usual = !which;
            trial.step({});
            view.over_the_edge = which == 2 ? deep : nullptr;
            const double before = Clock::now();
            draw();
            g.read(canvas, {0, 0, 1, 1}, one);  // waits for the chip
            if (i % 50 >= 10) times[which].push_back((Clock::now() - before) * 1000);
            g.end_picture();
        }
        for (int i = 0; i < 3; i++) {
            std::sort(times[i].begin(), times[i].end());
            const auto at = [&](double part) { return times[i][static_cast<size_t>(part * static_cast<double>(times[i].size()))]; };
            std::printf("%s: a tenth below %.2f, median %.2f, P99 %.2f ms\n", kViews[i], at(0.1), at(0.5), at(0.99));
        }
        std::printf("The deep has %zu faces, made in %.0f ms.\n", trial.deep.quads(), 1000 * trial.made_in);
        return true;
    }
    settle(40);
    FILE* out = nullptr;
    if (order.kind == Order::kFilm) {
        const std::string command = "ffmpeg -loglevel error -y -f rawvideo -pix_fmt rgba -s " + std::to_string(size.width) + "x" + std::to_string(size.height) +
                                    " -r 60 -i - -c:v libx264 -threads 4 -preset fast -crf 19 -pix_fmt yuv420p -movflags +faststart " + order.name + ".mp4";
#ifdef _WIN32
        out = _popen(command.c_str(), "wb");
#else
        out = popen(command.c_str(), "w");
#endif
        if (!out) return false;
    }
    Hand hand;
    Clock clock;
    clock.set_speed(60);
    int step = 0;
    while (!window.closing()) {
        beyond::take_events(window, devices);
        const int steps = out ? 1 : clock.steps(Clock::now());
        if (!steps && clock.rest() > 0) { Clock::sleep(clock.rest()); continue; }
        for (int i = 0; i < steps; i++) {
            devices.begin_step(step++);
            if (devices.keyboard.pressed(27)) return true;
            if (devices.keyboard.pressed('N')) trial.r.clock = trial.r.is_night() ? kMorning : kNight;
            Input input = out ? walk(trial, next) : hand.read(devices, trial.r);
            input.sweep = input.stone = input.ember = input.act = false;
            trial.step(input);
        }
        draw();
        if (out) {
            g.read(canvas, {0, 0, size.width, size.height}, picture.rgba.data());
            g.end_picture();
            if (std::fwrite(picture.rgba.data(), 1, picture.rgba.size(), out) != picture.rgba.size() || step >= order.seconds * 60) break;
            continue;
        }
        g.set_blending(false);
        drawing.surface(canvas, 0, 0);
        g.set_blending(true);
        g.end_picture();
        window.swap();
    }
    if (!out) return true;
#ifdef _WIN32
    return !_pclose(out);
#else
    return !pclose(out);
#endif
}
}  // namespace

int main(int argc, char** argv) {
    Order order;
    const std::string what = argc > 1 ? argv[1] : "";
    if (what == "--still" && argc >= 8 && argc % 4 == 0) {
        order.kind = Order::kStill, order.size = {std::atoi(argv[2]), std::atoi(argv[3])};
        for (int i = 4; i < argc; i += 4) order.stills.push_back({std::atof(argv[i]), std::atof(argv[i + 1]), std::atof(argv[i + 2]), argv[i + 3]});
    } else if (what == "--film" && argc == 5) {
        order.kind = Order::kFilm, order.clock = std::atof(argv[2]), order.seconds = std::atof(argv[3]), order.name = argv[4];
    } else if (what == "--time") {
        order.kind = Order::kTime;
        int i = 2;
        if (i < argc && !std::strcmp(argv[i], "small")) order.size = {1280, 720}, order.quality = beyond::Quality::kSmallest, i++;
        if (i < argc) order.clock = std::atof(argv[i++]);
        if (i + 1 < argc) order.at = {rim::kCorner.x + std::atof(argv[i]), rim::kCorner.y + std::atof(argv[i + 1])};
    } else if (argc > 1) {
        return std::fprintf(stderr, "edge, edge --still WIDE HIGH X Y CLOCK NAME, edge --film CLOCK SECONDS NAME, or edge --time\n"), 2;
    }
    beyond::WindowSettings settings;
    settings.title = "Reclaim - The edge";
    settings.full_screen = false, settings.hidden = order.kind != Order::kWalk, settings.fixed = true;
    settings.width = order.size.width, settings.height = order.size.height;
    beyond::Window window;
    std::string error;
    if (!window.open(settings, error)) return std::fprintf(stderr, "%s\n", error.c_str()), 1;
    if (settings.hidden) window.set_waiting(false);
    beyond::Drawing drawing;
    beyond::Engine engine(beyond::make_game(), drawing);
    bool ok = drawing.start(engine.game, beyond::Window::find_function, error);
    if (ok) {
        beyond::Input devices;
        devices.start(!settings.hidden);
        devices.controllers.choose(beyond::ControllerFamily::kAutomatic, true);
        beyond::HeroBody::set_files(read_model);
        // RECLAIM_KEPT=FILE keeps what the driver has made of the shaders, as for `shot`.
        const char* const kept = std::getenv("RECLAIM_KEPT");
        if (kept) {
            std::vector<uint8_t> programs;
            if (!beyond::read_file(kept, programs)) programs.clear();
            drawing.graphics.keep_programs(std::move(programs), "edge", true);
        }
        ok = run(engine.world, window, drawing, devices, order);
        if (const std::vector<uint8_t>* const programs = kept ? drawing.graphics.programs_to_keep() : nullptr) beyond::write_file(kept, {programs->data(), programs->size()}, error);
        devices.stop();
        drawing.stop();
    }
    window.close();
    return ok ? 0 : 1;
}
