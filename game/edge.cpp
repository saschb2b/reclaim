// A trial in grey: does one stop at the edge of the hole by oneself (docs/THE-DEEP.md)? A small world of its own. The player's game knows nothing of it.
//
//   edge                                    walk there: as in the game, N for night or morning, Esc ends it
//   edge --still WIDE HIGH X Y CLOCK NAME … pictures as NAME.png. X and Y are places of the trial, CLOCK is the day from 0 to 1
//   edge --film CLOCK SECONDS NAME          NAME.mp4 of the way from her gate
//   edge --time                             how long a picture takes, with the graphics chip, at the edge with and without the deep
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
#include "system/window.h"
#include "view/hero_body.h"

bool read_model(const std::string& path, std::vector<uint8_t>& to);

namespace {
using namespace reclaim;
using beyond::Clock;
using beyond::TiltedCamera;

constexpr double kMorning = 0.07, kNight = 0.70, kStep = 1.0 / 60;
constexpr Point kBench{338, 366}, kHouseAt{470, 322};
constexpr double kBed = 2130;  // the column of the dead river

Point place(const Point& p) { return {TheDeep::kCorner.x + p.x, TheDeep::kCorner.y + p.y}; }
double bed_at(double y) { return kBed + 26 * std::sin((y - 420) / 120); }

// From her bench to the gate, five seconds over open ground, ten along the edge, and then up the dead river
Line make_way() {
    Line way{{372, 384}, {470, 388}, {560, 394}, {640, 400}, {800, 396}, {940, 392}, {1050, 396}};
    for (double x = 1100; x <= 2040; x += 20) way.push_back({x, TheDeep::coast(x) - 33 - 5 * std::sin(x / 70)});
    for (double y = 360; y >= -220; y -= 20) way.push_back({bed_at(y), y});
    return way;
}

double far_from(const Line& line, const Point& p) {
    double least = 1e9;
    for (size_t i = 1; i < line.size(); i++) {
        const Point a = line[i - 1], b = line[i], along{b.x - a.x, b.y - a.y};
        const double t = clamp(((p.x - a.x) * along.x + (p.y - a.y) * along.y) / (along.x * along.x + along.y * along.y), 0, 1);
        least = std::min(least, length(p.x - a.x - t * along.x, p.y - a.y - t * along.y));
    }
    return least;
}

Land make_land(const Line& way) {
    Land land;
    land.width = 2816, land.height = 2304;
    land.columns = land.width / kCell, land.rows = land.height / kCell;
    const size_t cells = static_cast<size_t>(land.columns * land.rows);
    land.solid.assign(cells, 0), land.ground.assign(cells, Ground::kBare);
    for (std::vector<float>* const one : {&land.grass, &land.full, &land.depth, &land.when, &land.reed}) one->assign(cells, 0);
    for (size_t i = 0; i < cells; i++) {
        const Point at = land.middle(static_cast<int>(i)), p{at.x - TheDeep::kCorner.x, at.y - TheDeep::kCorner.y};
        land.when[i] = 9;
        const double beyond = TheDeep::beyond(at.x, at.y), walked = far_from(way, p), aside = std::fabs(p.x - bed_at(p.y));
        const bool is_bed = p.y < 420 && aside < 42;
        if (beyond > -7) land.solid[i] = kSheer;
        else if (p.y < -330 || (p.y < 150 && aside > 42)) land.solid[i] = kThere;
        if (beyond > 0 || p.y < -400) continue;
        land.ground[i] = is_bed ? Ground::kSand : walked < 15 + 5 * noise(p.x / 20, p.y / 20, 3) ? Ground::kPath : Ground::kGrass;
        if (land.ground[i] != Ground::kGrass) continue;
        const double much = clamp(0.10 + 0.85 * noise(p.x / 70, p.y / 55, 21), 0.05, 0.85);
        land.full[i] = static_cast<float>(much * smooth(4, 26, -beyond) * smooth(14, 40, walked));
    }
    land.grass = land.full;
    const auto put = [&](Thing thing, double blocks) {
        const Point at = place({thing.x, thing.y});
        thing.x = at.x, thing.y = at.y;
        land.things.push_back(thing);
        if (blocks > 0) land.each(at.x, at.y, blocks, [&](int i, double, double) { land.solid[static_cast<size_t>(i)] = kThere; });
    };
    put({Thing::kHouse, kHouseAt.x, kHouseAt.y, 0, 110, 46, 0}, 0);
    for (size_t i = 0; i < cells; i++) {
        const Point at = land.middle(static_cast<int>(i));
        const double x = at.x - TheDeep::kCorner.x - kHouseAt.x, y = at.y - TheDeep::kCorner.y - kHouseAt.y;
        if (std::fabs(x) < 55 && y < 0 && y > -46) land.solid[i] = kThere;
    }
    put({Thing::kBench, kBench.x, kBench.y, 0, 0, 0, 0}, 10);
    // The low wall of loose stones, before the hole in the south-west
    for (double x = 210; x < 500; x += 8.5) put({Thing::kRock, x + 3 * hash(x, 1), TheDeep::coast(x) - 30 + 3 * hash(x, 2), 5.0 + 2.5 * hash(x, 3)}, 6);
    for (const double y : {366.0, 424.0}) put({Thing::kRock, 640, y, 7}, 6);  // her gate
    for (double y = 380; y > -260; y -= 26) for (const double side : {-1.0, 1.0}) {
        const double x = bed_at(y) + side * (47 + 8 * hash(y, side));
        if (TheDeep::beyond(TheDeep::kCorner.x + x, TheDeep::kCorner.y + y) < -16 && far_from(way, {x, y}) > 24) put({Thing::kRock, x, y + 9 * hash(side, y), 8 + 7 * hash(y, side, 5)}, 9);
    }
    land.mark_shelter();
    return land;
}

struct Trial {
    beyond::Graphics& graphics;
    LandView& view;
    const Line way = make_way();
    Rules r{7};
    TheDeep deep;
    Point leads{0, 1};
    double near = 0;
    double spread = 0.75;  // so much more than usual the camera sees at the edge
    static constexpr double kLower = 42;  // and so much more of that lies below her

    Trial(beyond::Graphics& g, LandView& v) : graphics(g), view(v) {
        r.start_heath();
        r.land = make_land(way);
        r.wolves.clear(), r.sleepers.clear(), r.old.clear(), r.people.clear(), r.places.clear();
        r.dog = {};
        r.cut = {};
        r.at_bench = true;  // No story goes on here.
        r.fire.assign(r.land.cells(), 0), r.ash.assign(r.land.cells(), 0), r.tag.assign(r.land.cells(), 0), r.seen.assign(r.land.cells(), 0);
        stand(way.front());
    }
    void stand(const Point& p) {
        const Point at = place(p);
        r.hero.x = at.x, r.hero.y = at.y, r.hero.dir = kPi / 2;
        leads = TheDeep::outward(at.x, at.y);
        near = wanted();
    }
    double wanted() const { return smooth(190, 45, -TheDeep::beyond(r.hero.x, r.hero.y)); }
    TiltedCamera::Sides room() const {  // the most of it, wherever the hole lies
        const double across = 398 * spread, down = 224 * spread;
        return {across, down * 0.5, across * 0.5, down + kLower};
    }
    void open(const beyond::Size& size) {
        view.slack = room();
        view.over_the_edge = [this](const beyond::Hour& hour) {
            deep.draw(graphics, view.camera(), hour, r.time);
            draw_rope(hour);
            draw_straw(hour);
        };
        view.open(size, beyond::Quality::kFull);
        view.begin(r);
        while (view.prepare(r)) {}
        lean();
    }
    void lean() {
        const double across = 398 * spread * near, down = 224 * spread * near;
        const double left = clamp(0.5 - 0.5 * leads.x, 0.5, 1), below = clamp(0.5 + 0.5 * leads.y, 0.5, 1);
        view.draw_back({across * left, down * (1 - below) - kLower * near, across * (1 - left), down * below + kLower * near});
    }
    void step(const Input& input) {
        const double clock = r.clock;
        r.step(kStep, input);
        r.clock = clock;
        // By day the hole draws the wind in. At night it comes up over the edge.
        const Point out = TheDeep::outward(r.hero.x, r.hero.y);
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
    // From her bench over the wall, and down to a bell that nobody has seen yet
    void draw_rope(const beyond::Hour& hour) {
        const Point out = TheDeep::outward(place(kBench).x, place(kBench).y), from = place({kBench.x - 12, kBench.y + 2});
        constexpr struct { double far, z; } kRope[] = {{0, 9}, {10, 4}, {17, 6}, {24, 11}, {30, 9}, {40, 1}, {47, -3}};
        const uint32_t colour = colour_of(hour, 0.86, 0.76, 0.56, 1);
        for (size_t i = 1; i < std::size(kRope); i++) {
            const auto at = [&](size_t n) { return Point{from.x + out.x * kRope[n].far, from.y + out.y * kRope[n].far}; };
            line(at(i - 1), kRope[i - 1].z, at(i), kRope[i].z, 1.4, colour);
        }
    }
    void draw_straw(const beyond::Hour& hour) {
        const bool is_night = r.is_night();
        const int all = is_night ? 130 : 34;
        for (int i = 0; i < all; i++) {
            const double lasts = is_night ? 2.2 + 1.6 * hash(i, 1) : 5 + 3 * hash(i, 1), at = r.time / lasts + hash(i, 2), round = std::floor(at);
            const double cell = 640;  // Each has a place of its own on the land, again and again, so none goes with her.
            const double own_x = hash(i, round, 3) * cell, own_y = hash(i, round, 4) * cell;
            Point p{own_x + cell * std::floor((r.hero.x - own_x) / cell + 0.5), own_y + cell * std::floor((r.hero.y - own_y) / cell + 0.5)};
            for (int n = 0; n < 5; n++) {
                const Point out = TheDeep::outward(p.x, p.y);
                const double d = TheDeep::beyond(p.x, p.y);
                p.x -= out.x * d, p.y -= out.y * d;
            }
            const Point out = TheDeep::outward(p.x, p.y);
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
            const double turns = (is_night ? 9 : 4) * r.time * (0.6 + 0.8 * hash(i, 7)) + 6 * i, long_ = 2.6 + 1.6 * hash(i, 8);
            const Point by{long_ * std::cos(turns), 0.8 * long_ * std::sin(turns)};
            line({a.at.x - by.x, a.at.y - by.y}, a.z, {a.at.x + by.x, a.at.y + by.y}, a.z + 2 * std::sin(1.7 * turns), 1.5, colour_of(hour, 1.3, 1.1, 0.7, 0.9 * smooth(0, 0.12, t) * smooth(1, 0.85, t)));
        }
    }
};

// Along the way, as somebody walks who looks ahead
Input walk(const Trial& trial, size_t& next) {
    const Point at{trial.r.hero.x - TheDeep::kCorner.x, trial.r.hero.y - TheDeep::kCorner.y};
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
    beyond::Size size{1920, 1080};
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
    size_t next = 3;
    if (order.kind == Order::kFilm) trial.stand(trial.way[3]);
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
        trial.stand({still.x, still.y});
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
        trial.stand({1490, 508});
        view.look_at(trial.r.hero.x, trial.r.hero.y);
        settle(60);
        std::vector<double> times[2];
        uint8_t one[4];
        const auto deep = view.over_the_edge;
        for (int i = 0; i < 2000; i++) {
            trial.step({});
            view.over_the_edge = i % 2 ? deep : nullptr;
            const double before = Clock::now();
            draw();
            g.read(canvas, {0, 0, 1, 1}, one);  // waits for the chip
            times[i % 2].push_back((Clock::now() - before) * 1000);
            g.end_picture();
        }
        for (const int i : {0, 1}) {
            std::sort(times[i].begin(), times[i].end());
            std::printf("%s the deep: a tenth below %.2f, median %.2f, P99 %.2f ms\n", i ? "With" : "Without", times[i][100], times[i][500], times[i][990]);
        }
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
    } else if (what == "--time" && argc == 2) {
        order.kind = Order::kTime;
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
        ok = run(engine.world, window, drawing, devices, order);
        devices.stop();
        drawing.stop();
    }
    window.close();
    return ok ? 0 : 1;
}
