// A film of a walk with the small one, from the camera of the game. She goes from place to place, and what the small one does comes from its rules alone:
//   small_walk OUT.mp4 x= y= (where she begins)  way=X:Y:SECONDS,... (where she goes, and how long she waits there)  or wander=SEED (dice say it)  pace= (0-1)
//   clock= (the hour, 0-1)  land=dry|awake  seed=  from= seconds= (of the walk)  wide= high=  alone=1 (without the small one)  lump=1 (it lies there dry, until she stands beside it)  only=1 (it says what happens, and there is no picture)
//   sound=1 (the film has the sound of the game, too, and OUT.wav lies beside it)
//   raft=SECONDS (she stands on one of leaves at x= y=, on the water, and it goes at that second)
//   other=SECONDS (from then on a second one lies beside it as a lump, and it pulls that one to the west. In the game nobody asks it to yet)
//   lift=1 (she stands at the spring and lifts the stone first, and a line says where the water is)
//   still=2,6.5 (pictures of these seconds as OUT-2.0.png, and no film)
// ffmpeg has to be there for a film. RECLAIM_FILES can be a copy of game/ with other bodies.
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "core/png.h"
#include "game/look/land_view.h"
#include "game/play/engine.h"
#include "game/rules/small_one.h"
#include "game/sound/sounds.h"
#include "game/sound/tape.h"
#include "game/tests/play.h"
#include "system/window.h"
#include "view/hero_body.h"

using namespace beyond;

namespace {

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

FILE* open_film(const std::string& path, const Size& size) {
    const std::string command = "ffmpeg -loglevel error -y -f rawvideo -pix_fmt rgba -s " + std::to_string(size.width) + "x" + std::to_string(size.height) + " -r 30 -i - -threads 4 -c:v libx264 -crf 27 -pix_fmt yuv420p -movflags +faststart \"" + path + "\"";
#ifdef _WIN32
    return _popen(command.c_str(), "wb");
#else
    return popen(command.c_str(), "w");
#endif
}
void close_film(FILE* film) {
#ifdef _WIN32
    _pclose(film);
#else
    pclose(film);
#endif
}

struct Showing {  // all that a picture needs
    Window window;
    Drawing drawing;
    std::unique_ptr<Engine> engine;
    std::unique_ptr<ShaderSet> shaders;
    std::unique_ptr<reclaim::LandView> view;
    Pixels picture;
    int canvas = 0;

    bool open(const Size& size, const reclaim::Rules& rules) {
        WindowSettings settings;
        settings.title = "Reclaim", settings.full_screen = false, settings.width = size.width, settings.height = size.height, settings.hidden = true;
        std::string error;
        if (!window.open(settings, error)) return printf("window: %s\n", error.c_str()), false;
        engine = std::make_unique<Engine>(make_game(), drawing);
        if (!drawing.start(engine->game, Window::find_function, error, true)) return printf("drawing: %s\n", error.c_str()), false;
        HeroBody::set_files(read_model);
        shaders = std::make_unique<ShaderSet>(drawing.graphics);
        view = std::make_unique<reclaim::LandView>(engine->world, drawing, *shaders);
        view->open(size, Quality::kFull);
        view->begin(rules);
        while (view->prepare(rules)) {}
        canvas = drawing.graphics.add_surface(size.width, size.height);
        picture = {size.width, size.height, std::vector<uint8_t>(static_cast<size_t>(size.width * size.height * 4))};
        return true;
    }
    void draw(const reclaim::Rules& rules) {
        const float wide = static_cast<float>(picture.width), high = static_cast<float>(picture.height);
        drawing.graphics.set_target(canvas);
        drawing.graphics.clear(0xff000000);
        drawing.graphics.set_view(0, 0, wide, high, {0, 0, picture.width, picture.height});
        view->draw(rules, {0, 0, wide, high});
        drawing.graphics.reset_target();
    }
    void read() {
        drawing.graphics.read(canvas, {0, 0, picture.width, picture.height}, picture.rgba.data());
        for (size_t at = 3; at < picture.rgba.size(); at += 4) picture.rgba[at] = 255;
    }
};

}  // namespace

int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0);
    if (argc < 2) return printf("small_walk OUT.mp4 key=value ...\n"), 1;
    std::map<std::string, std::string> given;
    for (int i = 2; i < argc; i++) {
        const std::string one = argv[i];
        const size_t at = one.find('=');
        if (at != std::string::npos) given[one.substr(0, at)] = one.substr(at + 1);
    }
    const auto number = [&](const char* key, double usual) { return given.count(key) ? std::atof(given[key].c_str()) : usual; };
    const std::string out = argv[1];
    const Size size{static_cast<int>(number("wide", 1280)), static_cast<int>(number("high", 960))};
    std::vector<int> stills;
    for (std::string left = given["still"]; !left.empty();) {
        const size_t end = left.find(',');
        stills.push_back(static_cast<int>(std::lround(std::atof(left.c_str()) * 60)));
        left = end == std::string::npos ? "" : left.substr(end + 1);
    }
    const bool is_told = given.count("only");
    const double pace = number("pace", 1);
    const int first = static_cast<int>(number("from", 0) * 60), last = first + static_cast<int>(number("seconds", 60) * 60);

    reclaim::Play play(static_cast<int32_t>(number("seed", 7)));
    play.start_heath(given["land"] == "awake");
    play.cut = {};
    if (given.count("clock")) {  // The wind and the pack are then as they are at that hour.
        play.sleep_until(number("clock", 0.2));
        while (play.cut.on()) play.press();
    }
    play.hero.x = number("x", 700), play.hero.y = number("y", 420), play.hero.sits = false;
    if (given.count("raft")) play.growth.push_back({reclaim::Growth::kRaft, play.hero.x, play.hero.y, 15, number("raft", 5) + number("from", 0), 14, 0, 0.35});
    else play.put_near(play.hero.x, play.hero.y);
    reclaim::SmallOne small;
    if (given.count("lump")) small.dry_out();
    reclaim::SmallOne other;
    Showing stage;
    reclaim::Sounds sounds;
    reclaim::Tape before, tape;
    const bool is_heard = given.count("sound") && !is_told && stills.empty();
    if (is_heard) sounds.make(), sounds.wait(), sounds.crust = {&small, reclaim::Figures::earth_on};
    FILE* const film = is_told || !stills.empty() ? nullptr : open_film(out, size);
    constexpr const char* kNames[] = {"keeps to her lee", "the wind will turn", "there", "something is wrong", "is in the ground", "is a lump of earth", "wakes", "gives", "sleeps", "pulls"};
    constexpr const char* kSays[] = {"I found you again", "I see something", "I am afraid", "all is well", "effort"};
    int step = 0, told = -1, said = 0;
    bool is_calm = false, is_open = false;
    play.drive = [&](reclaim::Input input) {
        if (step > last) return;
        input.x *= pace, input.y *= pace;
        play.events.clear();
        play.step(1.0 / 60, input);
        small.step(play, 1.0 / 60);
        const double t = (step - first) / 60.0;
        if (given.count("other") && !other.is_there && t >= number("other", 0)) {
            other.dry_out(), other.is_there = true, other.x = small.x + 16, other.y = small.y + 6;
            small.help(&other, {other.x - 200, other.y});
        }
        if (small.calls != said) said = small.calls, printf("%5.1f s: it says: %s\n", t, kSays[small.call]);
        if (small.does != told) printf("%5.1f s: %s, she is at %.0f %.0f, clock %.2f\n", t, kNames[told = small.does], play.hero.x, play.hero.y, play.clock);
        if (is_calm != (play.wind.phase == reclaim::Wind::kLull)) is_calm = !is_calm, printf("%5.1f s: the wind %s\n", t, is_calm ? "falls asleep" : "comes from the other side");
        if (!is_told && step >= first - 60) {
            if (!is_open) {
                if (!stage.open(size, play)) std::exit(1);
                if (!given.count("alone")) stage.view->go_with(&small, given.count("other") ? &other : nullptr);
                is_open = true;
            }
            stage.view->step(play, 1.0 / 60);
            if (is_heard) sounds.step(play, 1.0 / 60, static_cast<float>(step)), (step < first ? before : tape).step(sounds.mixer);
            const bool is_wanted = step >= first && (film ? step % 2 == 0 : std::find(stills.begin(), stills.end(), step - first) != stills.end());
            if (is_wanted || step % 10 == 0) stage.draw(play);  // The camera and the shadows want to keep up.
            if (is_wanted) stage.read();
            if (is_wanted && film) std::fwrite(stage.picture.rgba.data(), 1, stage.picture.rgba.size(), film);
            if (is_wanted && !film) {
                char name[24];
                std::snprintf(name, sizeof name, "-%04.1f.png", t);
                const std::vector<uint8_t> bytes = write_png(stage.picture);
                if (FILE* const file = std::fopen((out.substr(0, out.size() - 4) + name).c_str(), "wb")) std::fwrite(bytes.data(), 1, bytes.size(), file), std::fclose(file);
            }
        }
        step++;
    };
    if (given.count("lift")) {
        play.run(1);
        play.wait(6, [&] { return play.awake; }, reclaim::button(&reclaim::Input::hold));
        printf("%5.1f s: the stone is %s\n", (step - first) / 60.0, play.awake ? "up" : "still down");
        play.wait(30, [&] { return !play.cut.on(); });
        printf("%5.1f s: she is free\n", (step - first) / 60.0);
    }
    for (std::string left = given["way"]; !left.empty() && step <= last;) {
        const size_t end = left.find(',');
        double x = 0, y = 0, waits = 0;
        if (std::sscanf(left.c_str(), "%lf:%lf:%lf", &x, &y, &waits) >= 2) {
            const bool is_there = play.walk(x, y, false, false, 60);
            printf("%5.1f s: %s %.0f %.0f, %.3f days after the stone, %d hearts\n", (step - first) / 60.0, is_there ? "at" : "NOT at", play.hero.x, play.hero.y, play.wake, play.hero.hp);
            play.run(waits);
        }
        left = end == std::string::npos ? "" : left.substr(end + 1);
    }
    if (given.count("wander")) {
        uint32_t r = static_cast<uint32_t>(number("wander", 1)) * 7919u;
        const auto dice = [&] { r = r * 1103515245u + 12345u; return r / 4294967296.0; };
        while (step <= last) {
            const double a = dice() * reclaim::kTau, far = 90 + 200 * dice(), x = play.hero.x + std::cos(a) * far, y = play.hero.y + std::sin(a) * far, waits = 2 + 5 * dice();
            if (!play.fits(x, y, 8, reclaim::Rules::kAsHero)) {
                play.press();
                continue;
            }
            play.walk(x, y, true, false, 8), play.run(waits);
        }
    }
    while (step <= last) play.press();
    if (film) close_film(film);
    if (film && is_heard) {
        const std::string plain = out.substr(0, out.size() - 4), both = plain + "-both.mp4";
        if (!tape.save(plain + ".wav") || std::system(("ffmpeg -loglevel error -y -i \"" + out + "\" -i \"" + plain + ".wav\" -c:v copy -c:a aac -b:a 192k -shortest -movflags +faststart \"" + both + "\"").c_str()) != 0) return printf("the sound did not get into the film\n"), 1;
        std::filesystem::rename(both, out);
    }
    printf("she is at %.0f %.0f with %d hearts\n", play.hero.x, play.hero.y, play.hero.hp);
    if (!is_told) stage.view->close(), stage.window.close();  // in this order, as in shot.cpp
    return 0;
}
