// Asleep in clay. Run bench to play. From a scratch folder use bench --film for bench.mp4 or --plan for yard.png.
#include <cstdio>

#include "core/png.h"
#include "draw/drawing.h"
#include "game/bench_walk.h"
#include "game/look/land_view.h"
#include "view/hero_body.h"
#include "game/play/engine.h"
#include "game/play/hand.h"
#include "game/play/ink.h"
#include "system/clock.h"
#include "system/window.h"

bool read_model(const std::string& path, std::vector<uint8_t>& to);

namespace {
using namespace reclaim;
using beyond::Clock;

constexpr int kWidth = 1536, kHeight = 512;

struct Clay {
    beyond::Drawing& draw;
    Ink ink;
    LandView& view;
    Rules still{7};

    // Use the camera of the game for the yard, the clay and the walks.
    void prepare(const Bench& b) {
        still = b.game;
        still.hero.x = 24, still.hero.y = 48;
        still.hearth_lit = true;
        // The camera needs to see a little of the path outside the gate. Continue the
        // last cell of each row for the picture alone, without moving the gate.
        Land& land = still.land;
        constexpr int extra = 16;
        const auto extend = [&](auto& cells, int width) {
            for (int end = static_cast<int>(cells.size()); end > 0; end -= width)
                cells.insert(cells.begin() + end, extra, cells[static_cast<size_t>(end - 1)]);
        };
        extend(land.solid, land.columns);
        extend(land.ground, land.columns);
        for (auto* cells : {&land.grass, &land.full, &land.depth, &land.when, &land.reed}) extend(*cells, land.columns);
        extend(land.high, land.columns + 1);
        land.columns += extra;
        land.width += extra * kCell;
        land.mark_shelter();
        still.fire.resize(land.cells());
        still.ash.resize(land.cells());
        still.tag.resize(land.cells());
        still.seen.resize(land.cells());
        view.open({kWidth, kHeight}, beyond::Quality::kFull);
        view.begin(still);
        while (view.prepare(still)) {}
    }

    Point project(double x, double y) const {
        const auto p = view.seen(x + Bench::kSeat.x, y + Bench::kSeat.y);
        return {p.x * kWidth, p.y * kHeight};
    }
    void oval(double x, double y, double a, double b, unsigned c, double alpha = 1) {
        draw.set_colour(static_cast<int>(((c & 255) << 16) | (c & 0xff00) | (c >> 16)));
        draw.set_alpha(alpha);
        const Point p = project(x, y);
        draw.ellipse(p.x - 2.2 * a, p.y - 2.2 * b, p.x + 2.2 * a, p.y + 2.2 * b, false);
        draw.set_alpha(1);
    }
    void line(double x, double y, double u, double v, double thick, unsigned colour) {
        draw.set_colour(static_cast<int>(((colour & 255) << 16) | (colour & 0xff00) | (colour >> 16)));
        const Point a = project(x, y), b = project(u, v);
        draw.pen({float(a.x), float(a.y), float(b.x), float(b.y)}, 0, 0, 1, 1, thick * 2.2);
    }
    void yard(const Bench& b, bool plan) {
        // Keep the bench in view even as she goes behind the house.
        const Hero& h = b.game.hero;
        view.step(still, 1. / 60);
        view.look_at(plan ? 482 : clamp(h.x, 356, 482), plan ? 248 : clamp(h.y - 14, 143, 321));
        view.draw(still, {0, 0, kWidth, kHeight});
        const Land& land = b.game.land;
        for (size_t i = 0; i < land.cells(); i++) {
            if (land.ground[i] != Ground::kStraw) continue;
            const Point p = land.middle(static_cast<int>(i));
            for (int s = 0; s < 6; s++) {
                const double u = p.x - Bench::kSeat.x - 4 + hash(p.x, p.y, s) * 8;
                const double v = p.y - Bench::kSeat.y - 4 + hash(p.y, p.x, s) * 8;
                if (std::abs(u) < 20 && v > -20 && v < 1) continue;  // the top of the bench
                line(u - 2, v, u + 2, v + 3 - 6 * hash(s, p.x), 0.7, s % 2 ? 0xffdd85 : 0xe7b344);
            }
        }
        // Split logs beside the way home, and two posts where the path enters the yard.
        for (int j = 0; j < 5; j++) for (int n = 0; n < 2; n++) {
            const double x = Bench::kWood.x - Bench::kSeat.x - 16 + j * 8;
            const double y = Bench::kWood.y - Bench::kSeat.y - n * 6;
            line(x, y - 10, x, y + 9, 8, 0x502e20);
            line(x, y - 10, x, y + 9, 6, 0x91603c);
            oval(x, y + 9, 3.5, 3, 0xd79c5d);
            oval(x, y + 9, 2, 1.7, 0xae6d3e);
        }
        for (double y : {10., 90.}) {
            line(494, y, 494, y - 22, 6, 0x543d2f);
            oval(494, y - 22, 3, 2, 0xd5a060);
        }
        for (int i = 0; i < 22; i++) {
            const double t = std::fmod(b.elapsed * 0.45 + i / 22., 1.);
            oval(198 - t * 80, -34 - t * 22 + std::sin(10 * t) * 2, 4 + 8 * t, 3 + 5 * t, 0xffebcc, (1 - t) * 0.41);
        }
        if (b.round >= Bench::kGrown) return;
        for (int i = 0; i < 50; i++) {
            const double t = std::fmod(5 * b.elapsed + i * 11., 78.);
            const double x = 502 - t * 8, y = 8 + hash(i, 7) * 91 + 2 * std::sin(t);
            line(x, y, x + 3, y + std::sin(t), 0.55, 0xffdf8a);
        }
    }

    void person(double x, double y, double dir, double phase, bool gran, bool hat, bool tree, bool ear) {
        const double lean = tree ? (phase < 0.5 ? -4 : 4) : 0;
        oval(x + 2, y + 3, 10, 4, 0x3f261c, 0.46);
        for (int side : {-1, 1}) {
            const double stride = 3 * std::cos(kTau * phase) * side;
            oval(x + side * 3 + stride * std::cos(dir), y + stride * std::sin(dir) - (tree && side * lean < 0 ? 6 : 0), 2.6, 2, 0x432e29);
        }
        x += lean;
        oval(x, y - 5, 7, 7, gran ? 0x364b55 : 0x823f27);
        oval(x - 1, y - 7, 6, 6, gran ? 0x527778 : 0xd05e2d);
        if (gran) line(x + 4, y - 7, x + (tree ? 21 : 8), y + (tree ? -15 : 2), 1.8, 0x523624);
        oval(x, y - 12, 5, 5, 0xeab380);
        oval(x + 4 * std::cos(dir), y - 11 + 3 * std::sin(dir), 2, 1.7, 0xf5c591);
        if (hat) {
            oval(x, y - 13, 10, 5, 0x724422);
            oval(x, y - 14, 10, 4.5, 0xe6a24c);
            oval(x, y - 16, 6, 4, 0x91482d);
            oval(x, y - 18, 5.7, 4.2, 0xffc56b);
        } else oval(x - 1, y - 15, 5.6, 3.3, gran ? 0xe4ddbb : 0x542a22);
        if (ear) {
            const double ex = x + 10 * std::cos(dir), ey = y - 11 + 6 * std::sin(dir);
            oval(ex, ey, 3.5, 4.5, 0x7d4726);
            oval(ex, ey, 3, 4, 0xffab7a);
        }
    }
    void picture(const Bench& b, bool plan) {
        yard(b, plan);
        const auto& h = b.game.hero;
        const double x = h.x - Bench::kSeat.x, y = h.y - Bench::kSeat.y;
        const bool swapped = b.round >= Bench::kSwapped;
        const double dir = b.ear.left > 0 ? std::atan2(b.ear.at.y - Bench::kSeat.y, b.ear.at.x - b.gran.x) : kPi;
        person(b.gran.x - Bench::kSeat.x, b.gran.y - Bench::kSeat.y, dir, b.creep.phase, true, !swapped && !b.peeking, b.creep.watched, b.ear.left > 0);
        person(x, y, h.dir, h.walked / Hero::kCycle, false, swapped && !b.creep.watched, !swapped && !h.moves && b.ear.left > 0, false);
        if (h.sweep > 0) line(x, y - 4, x + 23 * std::cos(h.dir), y + 23 * std::sin(h.dir), 3, 0xf2d597);
        for (const auto& shot : b.game.shots) oval(shot.x - Bench::kSeat.x, shot.y - Bench::kSeat.y, 2, 2, 0x403736);
        if (plan) {
            const auto route = [&](const Line& points, unsigned colour) {
                for (size_t i = 1; i < points.size(); i++) line(points[i-1].x, points[i-1].y, points[i].x, points[i].y, 2, colour);
                for (const Point& p : points) oval(p.x, p.y, 2.2, 2.2, colour);
            };
            route({{484, 16}, {195, 16}}, 0xff8569);
            route({{494, 10}, {494, -72}, {182, -72}, {182, -26}, {-42, -26}, {-42, 0}, {-30, 0}}, 0x96fff1);
            route({{494, 22}, {494, 74}, {-42, 74}, {-42, 0}, {-30, 0}}, 0xffdd85);
            const auto label = [&](const char* title, double left, double top) {
                const Point p = project(left, top);
                ink.text(title, p.x, p.y, 13);
            };
            label("With the wind", 323, 5);
            label("Jam.", 195, 5);
            label("By the house", 335, -82);
            label("Round the straw", 260, 86);
            label("Wood pile", 70, 38);
            label("Gate", 464, 34);
            return;
        }
        const char* const age[] = {"Six", "Twelve", "Grown", "Gran's turn", "Together"};
        ink.text(age[b.round], 124, 49, 18);
        if (!b.line.empty()) ink.text(b.line, kWidth / 2., kHeight - 36, 23);
        if (b.round == Bench::kDone) ink.hint(Key::kUse, "Again", kWidth - 180, kHeight - 36, 16, 1);
    }
};

Input play(const Bench& b, BenchWalk& hand) {
    if (b.back) return {b.back < 1 ? -1. : 0., 0};
    if (b.round == Bench::kSix && !b.catches) return b.elapsed < 1 ? Input{} : Input{-1, 0};
    if (b.round == Bench::kDone || b.elapsed < 0.8) return {};
    return hand.press(b, b.round == Bench::kSix ? BenchWalk::kSweepOnce : b.round == Bench::kTwelve ?
                      BenchWalk::kThrowAtWood : b.round == Bench::kGrown ? BenchWalk::kRacket : BenchWalk::kTurn);
}

bool run(beyond::World& world, beyond::Window& window, beyond::Drawing& drawing, beyond::Input& devices, bool film, bool plan) {
    beyond::ShaderSet shaders(drawing.graphics);
    LandView view(world, drawing, shaders);
    Clay clay{drawing, Ink(drawing.graphics, devices), view};
    if (!clay.ink.open()) return false;
    auto& g = drawing.graphics;
    g.set_window(kWidth, kHeight);
    const int canvas = g.add_surface(kWidth, kHeight);
    beyond::Pixels picture{kWidth, kHeight, std::vector<uint8_t>(kWidth * kHeight * 4)};
    FILE* out = nullptr;
    if (film) {
        const char* command = "ffmpeg -loglevel error -y -f rawvideo -pix_fmt rgba -s 1536x512 -r 30 -i - -c:v libx264 -threads 4 -crf 20 -pix_fmt yuv420p -movflags +faststart bench.mp4";
#ifdef _WIN32
        out = _popen(command, "wb");
#else
        out = popen(command, "w");
#endif
        if (!out) return false;
    }
    Bench b;
    clay.prepare(b);
    for (int i = 0; i < 12; i++) {
        g.set_target(canvas);
        g.set_view(0, 0, kWidth, kHeight, {0, 0, kWidth, kHeight});
        clay.yard(b, plan);
        g.reset_target();
        g.end_picture();
    }
    BenchWalk hands;
    Hand hand;
    Clock clock;
    clock.set_speed(60);
    int step = 0;
    std::vector<double> times;
    while (!window.closing()) {
        beyond::take_events(window, devices);
        const int steps = film || plan ? 1 : clock.steps(Clock::now());
        if (!steps && clock.rest() > 0) { Clock::sleep(clock.rest()); continue; }
        for (int i = 0; i < steps; i++) {
            devices.begin_step(step++);
            if (devices.keyboard.pressed(27)) return true;
            const auto before = b.round;
            if (!plan) b.step(film ? play(b, hands) : hand.read(devices, b.game));
            if (before != b.round) hands = {};
        }
        if (film && step % 2) continue;
        const double before = Clock::now();
        g.set_target(canvas);
        g.set_view(0, 0, kWidth, kHeight, {0, 0, kWidth, kHeight});
        clay.picture(b, plan);
        g.reset_target();
        if (film || plan) {
            g.read(canvas, {0, 0, kWidth, kHeight}, picture.rgba.data());
            g.end_picture();
            if (film) times.push_back((Clock::now() - before) * 1000);
            if (plan) {
                for (size_t i = 3; i < picture.rgba.size(); i += 4) picture.rgba[i] = 255;
                auto bytes = beyond::write_png(picture);
                FILE* file = std::fopen("yard.png", "wb");
                if (!file) return false;
                const bool ok = std::fwrite(bytes.data(), 1, bytes.size(), file) == bytes.size();
                std::fclose(file);
                return ok;
            }
            if (std::fwrite(picture.rgba.data(), 1, picture.rgba.size(), out) != picture.rgba.size()) break;
            if ((b.round == Bench::kDone && b.elapsed > 2) || step > 3000) break;
        } else {
            g.set_blending(false);
            drawing.surface(canvas, 0, 0);
            g.set_blending(true);
            g.end_picture();
            window.swap();
        }
    }
    if (!film) return true;
    std::sort(times.begin(), times.end());
    if (!times.empty()) std::printf("%zu pictures including readback. Half below %.2f ms.\n", times.size(), times[times.size() / 2]);
#ifdef _WIN32
    const int result = _pclose(out);
#else
    const int result = pclose(out);
#endif
    return !result && b.round == Bench::kDone;
}
}  // namespace

int main(int argc, char** argv) {
    const bool film = argc == 2 && std::string(argv[1]) == "--film";
    const bool plan = argc == 2 && std::string(argv[1]) == "--plan";
    beyond::WindowSettings settings;
    settings.title = "Reclaim - Asleep";
    settings.full_screen = false, settings.hidden = film || plan, settings.fixed = true;
    settings.width = kWidth, settings.height = kHeight;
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
        ok = run(engine.world, window, drawing, devices, film, plan);
        devices.stop();
        drawing.stop();
    }
    window.close();
    return ok ? 0 : 1;
}
