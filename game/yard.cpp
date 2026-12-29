// Asleep in clay. Run bench to play. From a scratch folder use bench --film for bench.mp4 or --plan for yard.png.
#include <cstdio>

#include "core/png.h"
#include "draw/drawing.h"
#include "game/bench_walk.h"
#include "game/play/engine.h"
#include "game/play/hand.h"
#include "game/play/ink.h"
#include "system/clock.h"
#include "system/window.h"

namespace {
using namespace reclaim;
using beyond::Clock;

constexpr int kWidth = 1152, kHeight = 648;
constexpr unsigned kSoil = 0xb78356;
double X(double x) { return 540 + x * 3; }
double Y(double y) { return 324 + y * 3; }

struct Clay {
    beyond::Drawing& draw;
    Ink ink;
    void oval(double x, double y, double a, double b, unsigned c, double alpha = 1) {
        draw.set_colour(static_cast<int>(((c & 255) << 16) | (c & 0xff00) | (c >> 16)));
        draw.set_alpha(alpha);
        draw.ellipse(X(x - a), Y(y - b), X(x + a), Y(y + b), false);
        draw.set_alpha(1);
    }
    void block(double x, double y, double w, double h, unsigned c) { ink.block(X(x), Y(y), w * 3, h * 3, c, 1); }
    void line(double x, double y, double u, double v, double thick, unsigned colour) {
        draw.set_colour(static_cast<int>(((colour & 255) << 16) | (colour & 0xff00) | (colour >> 16)));
        draw.pen({float(X(x)), float(Y(y)), float(X(u)), float(Y(v))}, 0, 0, 1, 1, thick * 3);
    }
    void yard(const Bench& b) {
        const auto& g = b.game;
        draw.clear(0x33472d);
        block(-160, -96, 344, 192, b.round >= Bench::kGrown ? 0x8e7358 : kSoil);
        for (int i = 0; i < 620; i++) {
            const double x = hash(i, 1) * 344 - 160, y = hash(i, 2) * 192 - 96;
            oval(x, y, 0.6 + hash(i, 3) * 2, 0.6, i % 2 ? 0x633f32 : 0xe9b968, 0.20);
        }
        // The narrow end of the shed opens on the gate.
        for (int i = 0; i < 55; i++) {
            const double y = -96 + i * 3.5;
            if (std::abs(y) > 20) block(180, y, 7, 3, 0x68452e);
        }
        for (double y : {-20., 20.}) {
            oval(181, y, 5, 5, 0x543d2f);
            oval(180, y - 1, 4, 4, 0xd5a060);
        }
        // Wood, hay and the goat's trough.
        block(-94, 44, 161, 34, 0x785238);
        for (int i = 0; i < 4; i++) {
            block(-96, 40 + i * 8, 160, 8, 0x513627);
            for (int j = 0; j < 5; j++) {
                block(-96 + j * 32, 40 + i * 8, 31, 7, i % 2 ? 0x92613c : 0xae7542);
                block(-95 + j * 32, 40 + i * 8, 30, 1, 0xdfa769);
            }
        }
        for (int y : {-64, -40, 16}) for (int x : {8, 36}) {
            block(x, y, 28, 24, 0x845326);
            block(x, y, 27, 22, 0xdca448);
            for (int i = 0; i < 19; i++) block(x + hash(i, y) * 16, y + hash(i, x) * 21, 10, 0.6, 0xedc166);
            for (int j : {6, 20}) block(x + j, y, 1.4, 22, 0x936a3e);
        }
        block(-80, -56, 48, 96, 0x63442d);
        block(-77, -53, 42, 89, 0xc49958);
        for (int i = 0; i < 256; i++) {
            const double x = -76 + hash(i, 12) * 36, y = -52 + hash(i, 14) * 83;
            line(x, y, x + 5, y + hash(i, 8) * 4, 0.7, 0xf3cb71);
        }
        // The goat beside the straw.
        oval(-99, -13, 16, 9, 0x503428, 0.4);
        oval(-101, -16, 15, 8, 0xe6d6aa);
        oval(-86, -15, 7, 7, 0x624436);
        for (int side : {-1, 1}) {
            oval(-86, -15 + 7 * side, 4, 2, 0xd4ba8a);
            oval(-83, -15 + 3 * side, 1, 1, 0x1e1a15);
        }
        for (int y = -64; y < 24; y += 8) {
            block(-13, y, 2, 9, 0x5d422f);
            oval(-12 + 1.5 * std::sin(y), y + 3, 4, 5, y % 16 ? 0x4c612d : 0x667835);
            oval(-13, y + 2, 2, 3, 0x879649);
        }
        block(-8, -64, 16, 80, 0x56372b);
        for (int x : {-7, 0}) block(x, -64, 6, 79, 0xba7950);
        for (int x = -32; x < 8; x += 8) for (int y = -64; y < 40; y += 8) {
            const size_t i = static_cast<size_t>(g.land.at(x + 352, y + 224));
            if (g.land.solid[i] || g.land.ground[i] != Ground::kStraw) continue;
            for (int s = 0; s < 10; s++) {
                const double u = x + hash(x, y, s) * 8, v = y + hash(y, x, s) * 8;
                line(u - 2, v, u + 2, v + 3 - 6 * hash(s, x), 0.9, s % 2 ? 0xffdd85 : 0xf4bf51);
            }
        }
        // The fire and what goes with its smoke.
        oval(134, 54, 12, 8, 0x4f372e);
        oval(134, 52, 8, 5, 0xe96826);
        oval(133, 50, 4, 5 + std::sin(12 * b.elapsed), 0xffce52);
        for (int i = 0; i < 18; i++) {
            const double t = std::fmod(b.elapsed * 0.45 + i / 18., 1.);
            oval(134 - t * 80, 48 - t * 22 + std::sin(10 * t) * 2, 4 + 8 * t, 3 + 5 * t, 0xffebcc, (1 - t) * 0.41);
        }
        for (int i = 0; i < 32; i++) {
            const double t = std::fmod(5 * b.elapsed + i * 11., 34.);
            const double x = 186 - t * 8, y = -90 + hash(i, 7) * 172 + 2 * std::sin(t);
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
        if (ear) oval(x + 6 * std::cos(dir), y - 11 + 5 * std::sin(dir), 3, 4, 0xffab7a);
    }
    void picture(const Bench& b, bool plan) {
        yard(b);
        const auto& h = b.game.hero;
        const double x = h.x - 352, y = h.y - 224;
        const bool swapped = b.round >= Bench::kSwapped;
        const double dir = b.ear.left > 0 ? std::atan2(b.ear.at.y - 224, b.ear.at.x - b.gran.x) : kPi;
        person(b.gran.x - 352, b.gran.y - 224, dir, b.creep.phase, true, !swapped && !b.peeking, b.creep.watched, b.ear.left > 0);
        person(x, y, h.dir, h.walked / Hero::kCycle, false, swapped && !b.creep.watched, !swapped && !h.moves && b.ear.left > 0, false);
        if (h.sweep > 0) line(x, y - 4, x + 23 * std::cos(h.dir), y + 23 * std::sin(h.dir), 3, 0xf2d597);
        for (const auto& shot : b.game.shots) oval(shot.x - 352, shot.y - 224, 2, 2, 0x403736);
        if (plan) {
            const auto route = [&](const Line& points, unsigned colour) {
                for (size_t i = 1; i < points.size(); i++) line(points[i-1].x, points[i-1].y, points[i].x, points[i].y, 2, colour);
                for (const Point& p : points) oval(p.x, p.y, 2.2, 2.2, colour);
            };
            route({{161, 0}, {60, 0}, {28, 0}}, 0xff8569);
            route({{168, -8}, {168, -80}, {-24, -80}, {-24, 28}, {-7, 28}}, 0x96fff1);
            ink.text("With the wind", X(107), Y(-10), 14);
            ink.text("Round by the straw", X(53), Y(-87), 14);
            ink.text("Beans", X(-35), Y(-67), 12);
            ink.text("Wood pile", X(-24), Y(56), 14);
            ink.text("Gate", X(164), Y(14), 12);
            return;
        }
        const char* const age[] = {"Six", "Twelve", "Grown", "Gran's turn", "Together"};
        ink.text(age[b.round], 124, 49, 18);
        if (!b.line.empty()) ink.text(b.line, kWidth / 2., 576, 23);
        if (b.round == Bench::kDone) ink.hint(Key::kUse, "Again", 980, 589, 16, 1);
    }
};

Input play(const Bench& b, BenchWalk& hand) {
    if (b.back) return {b.back < 1 ? -1. : 0., 0};
    if (b.round == Bench::kSix && !b.catches) return b.elapsed < 1 ? Input{} : Input{-1, 0};
    if (b.round == Bench::kDone || b.elapsed < 0.8) return {};
    return hand.press(b, b.round == Bench::kSix ? BenchWalk::kSweepOnce : b.round == Bench::kTwelve ?
                      BenchWalk::kThrowAtWood : b.round == Bench::kGrown ? BenchWalk::kRacket : BenchWalk::kTurn);
}

bool run(beyond::Window& window, beyond::Drawing& drawing, beyond::Input& devices, bool film, bool plan) {
    Clay clay{drawing, Ink(drawing.graphics, devices)};
    if (!clay.ink.open()) return false;
    auto& g = drawing.graphics;
    g.set_window(kWidth, kHeight);
    const int canvas = g.add_surface(kWidth, kHeight);
    beyond::Pixels picture{kWidth, kHeight, std::vector<uint8_t>(kWidth * kHeight * 4)};
    FILE* out = nullptr;
    if (film) {
        const char* command = "ffmpeg -loglevel error -y -f rawvideo -pix_fmt rgba -s 1152x648 -r 30 -i - -c:v libx264 -crf 20 -pix_fmt yuv420p -movflags +faststart bench.mp4";
#ifdef _WIN32
        out = _popen(command, "wb");
#else
        out = popen(command, "w");
#endif
        if (!out) return false;
    }
    Bench b;
    BenchWalk hands;
    Hand hand;
    Clock clock;
    clock.set_speed(60);
    int step = 0;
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
        g.set_target(canvas);
        clay.picture(b, plan);
        g.reset_target();
        if (film || plan) {
            g.read(canvas, {0, 0, kWidth, kHeight}, picture.rgba.data());
            g.end_picture();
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
        ok = run(window, drawing, devices, film, plan);
        devices.stop();
        drawing.stop();
    }
    window.close();
    return ok ? 0 : 1;
}
