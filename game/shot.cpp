// Pictures of the land without a window that anybody sees: shot OUT.png key=value ...
//   q=2 (quality 0-3)  land=dry|awake|home  x= y= (where she is)  clock= (0-1, or how dark it is at home)  wake= (-1 to 1.5)
//   wind_on= root_on= (the skill that has that piece)  do=STEP:ACT,STEP:ACT (more than one act)
//   steps= (of the rules before the picture)  walk= (degrees, 0 is east)  act=sweep|stone|ember|roll  at= (in which of the steps)  wind= (degrees)  rain= wet=
//   wide= high= (of the picture)  more= (so many pictures, one every `every` steps, as OUT-1.png and so on)
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>

#include "core/png.h"
#include "game/look/land_view.h"
#include "script/memory.h"
#include "script/scripts.h"
#include "system/window.h"
#include "view/hero_body.h"
#include "world/world.h"

namespace beyond {
// What the engine's picture asks about a game. There is none here: no scripts, no rooms, no instances.
struct Engine {
    Engine(Game the_game, Drawing& drawing) : game(std::move(the_game)), scripts(memory, *this), world(game, memory, scripts, drawing) {}
    Game game;
    Memory memory;
    Scripts scripts;
    World world;
};
}  // namespace beyond

using namespace beyond;

namespace {

Game make_game() {
    Game game;
    game.general.name = "reclaim";
    game.general.display_name = "Reclaim";
    game.general.steps_per_second = 60;
    Game::Texture page;
    page.width = page.height = 64;
    page.patches.push_back({0, 0, Pixels{64, 64, std::vector<uint8_t>(64 * 64 * 4, 255)}});
    game.textures.push_back(page);
    return game;
}

double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

bool read_model(const std::string& path, std::vector<uint8_t>& to) {
    const char* const folder = std::getenv("RECLAIM_FILES");
    FILE* const file = std::fopen((std::string(folder ? folder : "game") + "/" + path).c_str(), "rb");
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
    if (argc < 2) return printf("shot OUT.png key=value ...\n"), 1;
    std::map<std::string, std::string> given;
    for (int i = 2; i < argc; i++) {
        const std::string one = argv[i];
        const size_t at = one.find('=');
        if (at != std::string::npos) given[one.substr(0, at)] = one.substr(at + 1);
    }
    const auto number = [&](const char* key, double usual) { return given.count(key) ? std::atof(given[key].c_str()) : usual; };
    const auto word = [&](const char* key, const char* usual) { return given.count(key) ? given[key] : std::string(usual); };
    const Quality quality = static_cast<Quality>(static_cast<int>(number("q", 2)));
    const Size size{static_cast<int>(number("wide", 1280)), static_cast<int>(number("high", 720))};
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
    HeroBody::set_files(read_model);

    reclaim::Rules rules;
    const std::string land = word("land", "dry");
    if (land == "home") rules.start_home();
    else rules.start_heath(land == "awake");
    if (given.count("clock")) (rules.is_home() ? rules.dark : rules.clock) = number("clock", 0);
    if (given.count("wake")) rules.wake = number("wake", 0), rules.awake = true;
    if (given.count("wind")) rules.wind.a = rules.wind.to = number("wind", 0) * reclaim::kPi / 180;
    rules.rain = number("rain", rules.rain), rules.wet = number("wet", rules.wet);
    if (given.count("rain")) rules.clouds = std::max(rules.clouds, rules.rain);
    if (given.count("x")) rules.hero.x = number("x", 0), rules.hero.y = number("y", 0);
    rules.hero.dir = number("walk", 90) * reclaim::kPi / 180;
    rules.cut = {};
    const auto skill_of = [](const std::string& name) { return name == "sweep" ? reclaim::kSweep : name == "stone" ? reclaim::kThrow : name == "ember" ? reclaim::kEmber : reclaim::kRoll; };
    if (given.count("wind_on")) rules.have[reclaim::kWind] = true, rules.on[reclaim::kWind] = static_cast<int8_t>(skill_of(word("wind_on", "")));
    if (given.count("root_on")) rules.have[reclaim::kRoot] = true, rules.on[reclaim::kRoot] = static_cast<int8_t>(skill_of(word("root_on", "")));
    if (given.count("list")) {
        for (const reclaim::Thing& thing : rules.land.things) printf("%d %.0f %.0f size %.2f look %.2f\n", static_cast<int>(thing.kind), thing.x, thing.y, thing.r, thing.look);
        return 0;
    }

    double begun = now();
    ShaderSet shaders(graphics);
    reclaim::LandView view(engine.world, drawing, shaders);
    view.open(size, quality);
    printf("opened in %.2f s\n", now() - begun);
    begun = now();
    view.begin(rules);
    int portions = 0;
    double longest = 0;
    for (double last = now(); view.prepare(rules); portions++, last = now()) longest = std::max(longest, now() - last);
    printf("the land in %.2f s, %d portions, the longest %.2f\n", now() - begun, portions, longest);

    const int canvas = graphics.add_surface(size.width, size.height);
    const auto draw = [&] {
        graphics.set_target(canvas);
        graphics.clear(0xff000000);
        graphics.set_view(0, 0, static_cast<float>(size.width), static_cast<float>(size.height), {0, 0, size.width, size.height});
        view.draw(rules, {0, 0, static_cast<float>(size.width), static_cast<float>(size.height)});
        graphics.reset_target();
        uint8_t pixel[4];
        graphics.read(canvas, {0, 0, 1, 1}, pixel);  // waits for the graphics chip
    };
    const auto save = [&](const std::string& path) {
        Pixels picture{size.width, size.height, std::vector<uint8_t>(static_cast<size_t>(size.width * size.height * 4))};
        graphics.read(canvas, {0, 0, size.width, size.height}, picture.rgba.data());
        for (size_t at = 3; at < picture.rgba.size(); at += 4) picture.rgba[at] = 255;
        const std::vector<uint8_t> png = write_png(picture);
        FILE* const file = std::fopen(path.c_str(), "wb");
        std::fwrite(png.data(), 1, png.size(), file);
        std::fclose(file);
    };
    const int steps = static_cast<int>(number("steps", 30)), at = static_cast<int>(number("at", steps - 8)), more = static_cast<int>(number("more", 0)), every = static_cast<int>(number("every", 30));
    const std::string act = word("act", ""), out = argv[1];
    std::map<int, std::string> acts;
    acts[at] = act;
    for (std::string left = word("do", ""); !left.empty();) {
        const size_t end = left.find(','), colon = left.find(':');
        if (colon != std::string::npos) acts[std::atoi(left.c_str())] = left.substr(colon + 1, end == std::string::npos ? end : end - colon - 1);
        left = end == std::string::npos ? "" : left.substr(end + 1);
    }
    const bool is_still = given.count("clock") && !given.count("runs");
    double spent = 0, most = 0;
    for (int step = 0; step < steps + more * every; step++) {
        reclaim::Input pressed;
        if (given.count("walk") && step >= static_cast<int>(number("from", 0))) pressed.x = std::cos(rules.hero.dir), pressed.y = std::sin(rules.hero.dir);
        if (const auto now_done = acts.find(step); now_done != acts.end()) {
            const std::string& what = now_done->second;
            pressed.sweep = what == "sweep", pressed.stone = what == "stone", pressed.ember = what == "ember", pressed.roll = what == "roll";
        }
        const double hour = rules.clock, wake = rules.wake, wet = rules.wet, rain = rules.rain, clouds = rules.clouds;
        rules.step(1.0 / 60, pressed);
        if (is_still) rules.clock = hour;
        if (given.count("wake") && !given.count("runs")) rules.wake = wake;
        if (given.count("rain") || given.count("wet")) rules.wet = wet, rules.rain = rain, rules.clouds = clouds;
        view.step(rules, 1.0 / 60);
        rules.events.clear();
        const double before = now();
        draw();
        spent += now() - before;
        if (step > 4) most = std::max(most, now() - before);
        if (step == steps - 1) save(out);
        if (step >= steps && (step - steps) % every == every - 1) save(out.substr(0, out.size() - 4) + "-" + std::to_string((step - steps) / every + 1) + ".png");
    }
    printf("she is at %.0f %.0f\n", rules.hero.x, rules.hero.y);
    printf("%d pictures, %.1f ms each, the longest after the fifth %.1f\n", steps + more * every, spent / (steps + more * every) * 1000, most * 1000);
    window.close();
    return 0;
}
