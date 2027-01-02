// Pictures of the map without a window that anybody sees: map_shot FOLDER/BEGIN key=value ...
//   land=dry|awake  passes= (seconds of the game before it opens)  days= (since the stone was lifted, up to 3.9)  clock= (0-1)  been= (where she has been)  view= (pictures)
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>

#include "core/png.h"
#include "game/look/land_map.h"
#include "game/play/engine.h"
#include "system/window.h"

using namespace beyond;

namespace {

double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

void write_file(const std::string& path, const std::vector<uint8_t>& bytes) {
    FILE* const file = std::fopen(path.c_str(), "wb");
    if (!file) return void(printf("cannot write %s\n", path.c_str()));
    std::fwrite(bytes.data(), 1, bytes.size(), file);
    std::fclose(file);
}

bool read_file(const std::string& path, std::vector<uint8_t>& to) {
    FILE* const file = std::fopen(path.c_str(), "rb");
    if (!file) return false;
    std::fseek(file, 0, SEEK_END);
    to.resize(static_cast<size_t>(std::ftell(file)));
    std::rewind(file);
    const bool is_read = std::fread(to.data(), 1, to.size(), file) == to.size();
    std::fclose(file);
    return is_read;
}

}  // namespace

int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0);
    if (argc < 2) return printf("map_shot FOLDER/BEGIN key=value ...\n"), 1;
    std::map<std::string, std::string> given;
    for (int i = 2; i < argc; i++) {
        const std::string one = argv[i];
        const size_t at = one.find('=');
        if (at != std::string::npos) given[one.substr(0, at)] = one.substr(at + 1);
    }
    const auto number = [&](const char* key, double usual) { return given.count(key) ? std::atof(given[key].c_str()) : usual; };
    const Size size{static_cast<int>(number("wide", 1920)), static_cast<int>(number("high", 1080))};
    Window window;
    Drawing drawing;
    WindowSettings settings;
    settings.title = "Reclaim";
    settings.full_screen = false;
    settings.width = size.width, settings.height = size.height;
    settings.hidden = true;
    std::string error;
    if (!window.open(settings, error)) return printf("window: %s\n", error.c_str()), 1;
    Engine engine(make_game(), drawing);
    if (!drawing.start(engine.game, Window::find_function, error, true)) return printf("drawing: %s\n", error.c_str()), 1;
    Graphics& graphics = drawing.graphics;
    const char* const kept = std::getenv("RECLAIM_KEPT");
    if (kept) {
        std::vector<uint8_t> programs;
        if (!read_file(kept, programs)) programs.clear();
        graphics.keep_programs(std::move(programs), "shot", true);
    }
    reclaim::Rules rules;
    rules.start_heath(given["land"] == "awake" && !given.count("days"));
    rules.clock = number("clock", 0.33);
    if (given.count("days")) rules.bring_all_water(number("days", 0));
    rules.cut = {};

    ShaderSet shaders(graphics);
    reclaim::LandView view(engine.world, drawing, shaders);
    view.open(size, Quality::kFull);
    view.begin(rules);
    double begun = now();
    while (view.prepare(rules)) {}
    printf("the land in %.2f s\n", now() - begun);
    for (int i = 0; i < 5; i++) view.step(rules, 1.0 / 60);

    // been=X:Y,X:Y,... the way that she has gone
    rules.seen.assign(rules.land.cells(), 0);
    const auto look = [&](double x, double y) { rules.hero.x = x, rules.hero.y = y, rules.remember(); };
    const reclaim::Point stands{rules.hero.x, rules.hero.y};
    const std::string been = given["been"];
    double from_x = -1, from_y = -1;
    for (size_t at = 0; at < been.size();) {
        double x = 0, y = 0;
        if (std::sscanf(been.c_str() + at, "%lf:%lf", &x, &y) != 2) break;
        const int parts = from_x < 0 ? 1 : 24;
        for (int i = 1; i <= parts; i++) look(from_x < 0 ? x : from_x + (x - from_x) * i / parts, from_x < 0 ? y : from_y + (y - from_y) * i / parts);
        from_x = x, from_y = y;
        at = std::min(been.find(',', at), been.size() - 1) + 1;
    }
    if (been.empty()) std::fill(rules.seen.begin(), rules.seen.end(), uint8_t{1});
    rules.hero.x = stands.x, rules.hero.y = stands.y;
    reclaim::LandMap map(drawing, view);
    const auto wait = [&](int canvas) {
        uint8_t pixel[4];
        graphics.read(canvas, {0, 0, 1, 1}, pixel);
    };
    const int canvas = graphics.add_surface(size.width, size.height);
    // The picture of the game before the map and after it: that has to be the same one.
    const auto play = [&](const char* when) {
        const Rectangle all{0, 0, static_cast<float>(size.width), static_cast<float>(size.height)};
        begun = now();
        graphics.set_target(canvas);
        graphics.clear(0xff000000);
        graphics.set_view(0, 0, all.right, all.bottom, {0, 0, size.width, size.height});
        view.draw(rules, all);
        graphics.reset_target();
        std::vector<uint8_t> pixels(static_cast<size_t>(size.width * size.height * 4));
        graphics.read(canvas, {0, 0, size.width, size.height}, pixels.data());
        printf("%s: a picture of the game in %.1f ms\n", when, (now() - begun) * 1000);
        return pixels;
    };
    play("the first");
    for (int i = 0; i < 40; i++) play("then");
    // The day goes on, as in the game, and the shadows of each piece of the land follow it as soon as they can.
    for (int i = 0; i < number("passes", 0) * 60; i++) {
        rules.clock += 1.0 / 60 / reclaim::kDay;
        view.step(rules, 1.0 / 60);
        graphics.set_target(canvas);
        view.draw(rules, {0, 0, static_cast<float>(size.width), static_cast<float>(size.height)});
        graphics.reset_target();
    }
    const std::vector<uint8_t> usual = play("before the map"), again = play("once more");
    const auto differ = [&](const std::vector<uint8_t>& one, const std::vector<uint8_t>& other) {
        size_t count = 0;
        for (size_t at = 0; at < one.size(); at++) count += std::abs(one[at] - other[at]) > 2;
        return count;
    };
    for (int i = 0; i < 3; i++) {
        begun = now();
        map.begin(rules, {rules.land.width / 2.0, rules.land.height / 2.0});
        const double ready = now();
        double longest = 0;
        int tiles = 1;
        for (double last = now(); map.step(); tiles++, last = now()) longest = std::max(longest, now() - last);
        wait(canvas);
        printf("the map in %.1f ms: %.1f to begin, %d tiles, the longest %.1f\n", (now() - begun) * 1000, (ready - begun) * 1000, tiles, longest * 1000);
    }
    const std::vector<uint8_t> after = play("after the map"), later = play("and then");
    printf("numbers that differ: %zu between two pictures of the game, %zu after the map, %zu one picture later\n", differ(usual, again), differ(usual, after), differ(usual, later));
    // view=NAME:WIDE:HIGH:X:Y:NEAR,... one picture for each
    for (size_t at = 0; at < given["view"].size();) {
        char name[64] = "";
        int wide = 0, high = 0;
        double x = 0, y = 0, near = 1;
        if (std::sscanf(given["view"].c_str() + at, "%63[^:]:%d:%d:%lf:%lf:%lf", name, &wide, &high, &x, &y, &near) != 6) break;
        graphics.resize_surface(canvas, wide, high);
        const auto draw = [&] {
            graphics.set_target(canvas);
            graphics.set_view(0, 0, static_cast<float>(wide), static_cast<float>(high), {0, 0, wide, high});
            map.draw({x, y}, near, {wide, high});
            graphics.reset_target();
        };
        draw(), wait(canvas);
        begun = now();
        for (int i = 0; i < 50; i++) draw();
        wait(canvas);
        printf("%s: %.2f ms for a picture of it\n", name, (now() - begun) * 1000 / 50);
        Pixels picture{wide, high, std::vector<uint8_t>(static_cast<size_t>(wide * high * 4))};
        graphics.read(canvas, {0, 0, wide, high}, picture.rgba.data());
        write_file(std::string(argv[1]) + name + ".png", write_png(picture));
        at = std::min(given["view"].find(',', at), given["view"].size() - 1) + 1;
    }
    if (const std::vector<uint8_t>* const programs = kept ? graphics.programs_to_keep() : nullptr) write_file(kept, *programs);
    window.close();
    return 0;
}
