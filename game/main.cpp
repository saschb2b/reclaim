// Reclaim. A hidden run plays the same game with the engine's scripted controller or keyboard.
#include <cstdio>
#include <string>

#include "game/look/land_view.h"
#include "game/play/engine.h"
#include "game/play/trial.h"
#include "game/play/wick.h"
#include "system/clock.h"
#include "system/window.h"
#include "view/hero_body.h"

bool read_model(const std::string& path, std::vector<uint8_t>& to);

namespace {

using namespace beyond;

class Play {
public:
    Play(Window& window, Drawing& drawing, Engine& engine, Input& devices)
        : window_(window), draw_(drawing), devices_(devices), shaders_(drawing.graphics), view_(engine.world, drawing, shaders_) {}

    bool run(reclaim::Trial* trial);

private:
    void fit();
    void show();
    bool prepare(reclaim::Trial* trial);

    Window& window_;
    Drawing& draw_;
    Input& devices_;
    ShaderSet shaders_;
    reclaim::LandView view_;
    reclaim::Rules rules_;
    reclaim::Hand hand_;
    Clock clock_;
    Size size_{};
    int canvas_ = 0;
};

void Play::fit() {
    clock_.set_display(window_.refresh_rate());
    const Size size{std::max(1, window_.width()), std::max(1, window_.height())};
    if (canvas_ && size_ == size) return;
    size_ = size;
    Graphics& graphics = draw_.graphics;
    graphics.set_window(size.width, size.height);
    if (canvas_) graphics.resize_surface(canvas_, size.width, size.height);
    else canvas_ = graphics.add_surface(size.width, size.height);
}

// Keep the last picture. On a fast display the clock often wants to show it twice.
void Play::show() {
    Graphics& graphics = draw_.graphics;
    graphics.set_blending(false);
    draw_.surface(canvas_, 0, 0);
    graphics.set_blending(true);
    graphics.end_picture();
    window_.swap();
}

bool Play::prepare(reclaim::Trial* trial) {
    const double began = Clock::now();
    bool first = true;
    for (;;) {
        take_events(window_, devices_);
        if (window_.closing()) return false;
        if (window_.take_change() || first) fit();
        const double now = Clock::now();
        draw_.graphics.set_target(canvas_);
        reclaim::wick(draw_, size_.width * 0.5, size_.height * 0.52, size_.height / 720.0, now - began, first ? 0 : view_.done());
        draw_.graphics.reset_target();
        if (first && trial && !trial->picture(-1, rules_, draw_.graphics, canvas_, size_.width, size_.height)) return false;
        show();
        view_.open(size_, Quality::kFull);
        if (first) view_.begin(rules_);
        first = false;
        do {
            if (!view_.prepare(rules_)) {
                if (trial) printf("land ready in %.2f seconds\n", Clock::now() - began);
                clock_.interrupt();
                return true;
            }
        } while (Clock::now() - now < 0.018);
    }
}

bool Play::run(reclaim::Trial* trial) {
    constexpr double kStep = 1.0 / 60;
    rules_.start_home();
    if (!prepare(trial)) return !trial && window_.closing();
    int step = 0;
    for (;;) {
        take_events(window_, devices_);
        if (window_.closing()) return !trial;
        if (!trial && (!window_.visible() || !window_.focused())) {
            hand_ = {};
            clock_.interrupt();
            Clock::sleep(0.05);
            continue;
        }
        if (window_.take_change()) {
            fit();
            view_.open(size_, Quality::kFull);
            clock_.interrupt();
        }
        const int steps = trial ? 1 : clock_.steps(Clock::now());
        if (!steps) {
            if (clock_.rest() > 0) Clock::sleep(clock_.rest());
            else show();
            continue;
        }
        bool changed = false;
        for (int i = 0; i < steps; i++) {
            if (i) take_events(window_, devices_);
            devices_.begin_step(step);
            if (!trial && (!devices_.focused() || devices_.lost_controller())) {
                hand_ = {};
                clock_.interrupt();
                Clock::sleep(0.016);
                break;
            }
            const bool home = rules_.is_home();
            rules_.events.clear();
            rules_.step(kStep, hand_.read(devices_, rules_));
            hand_.feel(devices_, rules_);
            if (home != rules_.is_home() && !prepare(trial)) return !trial && window_.closing();
            view_.step(rules_, kStep);
            step++;
            changed = true;
            if (home != rules_.is_home()) break;
        }
        if (!changed) continue;
        Graphics& graphics = draw_.graphics;
        graphics.set_target(canvas_);
        graphics.clear(0xff000000);
        view_.draw(rules_, {0, 0, static_cast<float>(size_.width), static_cast<float>(size_.height)});
        graphics.reset_target();
        if (trial && !trial->picture(step - 1, rules_, graphics, canvas_, size_.width, size_.height)) return false;
        show();
        if (trial && step > trial->kLast) return trial->passed();
    }
}

}  // namespace

int main(int argc, char** argv) {
#ifdef RECLAIM_COMMIT
    if (argc == 2 && std::string(argv[1]) == "--version") return puts(RECLAIM_COMMIT) < 0 ? 1 : 0;
#endif
    const bool keys = argc == 3 && std::string(argv[1]) == "--keys";
    const bool scripted = keys || (argc == 3 && std::string(argv[1]) == "--pad");
    if (argc != 1 && !scripted) return fprintf(stderr, "reclaim [--pad|--keys FOLDER]\n"), 1;
    WindowSettings settings;
    settings.title = "Reclaim";
    settings.full_screen = false;
    settings.hidden = scripted;
    if (scripted) settings.width = 1280, settings.height = 720, settings.fixed = true;
    Window window;
    std::string error;
    if (!window.open(settings, error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    if (scripted) window.set_waiting(false);
    Drawing drawing;
    Engine engine(make_game(), drawing);
    bool ok = drawing.start(engine.game, Window::find_function, error);
    if (ok) {
        HeroBody::set_files(read_model);
        Input devices;
        devices.start(!scripted);
        devices.controllers.choose(ControllerFamily::kAutomatic, true);
        reclaim::Trial trial(scripted ? argv[2] : "");
        if (scripted) trial.start(devices, keys);
        ok = Play(window, drawing, engine, devices).run(scripted ? &trial : nullptr);
        devices.stop();
        drawing.stop();
    } else {
        window.show_message(error);
    }
    window.close();
    return ok ? 0 : 1;
}
