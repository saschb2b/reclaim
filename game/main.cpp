// Reclaim. A hidden run plays the same game with the engine's scripted controller or keyboard.
#include <cstdio>
#include <cstdlib>
#include <set>
#include <string>

#include "game/look/land_view.h"
#include "game/play/cost.h"
#include "game/play/engine.h"
#include "game/play/trial.h"
#include "game/play/journey.h"
#include "game/play/screen.h"
#include "system/clock.h"
#include "system/window.h"
#include "view/hero_body.h"

bool read_model(const std::string& path, std::vector<uint8_t>& to);

namespace {

using namespace beyond;

class Play {
public:
    Play(Window& window, Drawing& drawing, Engine& engine, Input& devices)
        : window_(window), draw_(drawing), devices_(devices), shaders_(drawing.graphics), view_(engine.world, drawing, shaders_), screen_(drawing.graphics, devices) {}

    bool run(reclaim::Trial* trial, bool story, bool keys);
    bool measure(reclaim::Cost& cost, int stride, const std::string& test);

private:
    void fit();
    void show();
    bool prepare(reclaim::Trial* trial, const reclaim::Rules& state, reclaim::Cost* cost = nullptr);
    bool picture(const reclaim::Rules& state, reclaim::Trial* before = nullptr);
    bool route(reclaim::Trial& trial, bool keys);

    Window& window_;
    Drawing& draw_;
    Input& devices_;
    ShaderSet shaders_;
    reclaim::LandView view_;
    reclaim::Screen screen_;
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

bool Play::prepare(reclaim::Trial* trial, const reclaim::Rules& state, reclaim::Cost* cost) {
    const double began = Clock::now();
    bool first = true;
    for (;;) {
        take_events(window_, devices_);
        if (window_.closing()) return false;
        if (window_.take_change() || first) fit();
        const double now = Clock::now();
        draw_.graphics.set_target(canvas_);
        screen_.ink.loading(size_.width, size_.height, now - began, first ? 0 : view_.done());
        draw_.graphics.reset_target();
        if (first && trial && !trial->picture(-1, rules_, draw_.graphics, canvas_, size_.width, size_.height)) return false;
        show();
        if (cost) cost->loading();
        view_.open(size_, Quality::kFull);
        if (first) view_.begin(state);
        first = false;
        do {
            if (!view_.prepare(state)) {
                if (trial) printf("land ready in %.2f seconds\n", Clock::now() - began);
                clock_.interrupt();
                return true;
            }
        } while (Clock::now() - now < 0.018);
    }
}

bool Play::picture(const reclaim::Rules& state, reclaim::Trial* before) {
    auto& graphics = draw_.graphics;
    graphics.set_target(canvas_);
    graphics.clear(0xff000000);
    view_.draw(state, {0, 0, static_cast<float>(size_.width), static_cast<float>(size_.height)});
    const bool saved = !before || before->save("before", graphics, canvas_, size_.width, size_.height);
    screen_.draw(state, view_, size_);
    graphics.reset_target();
    return saved;
}

bool Play::route(reclaim::Trial& trial, bool keys) {
    std::set<std::string> seen;
    bool home = true;
    const bool passed = reclaim::journey(devices_, keys, 7, [&](const reclaim::Rules& state, const reclaim::Input& input, int step) {
        take_events(window_, devices_);
        if (window_.closing()) return false;
        if (home != state.is_home() && !prepare(nullptr, state)) return false;
        home = state.is_home();
        view_.step(state, 1. / 60);
        screen_.step(state, input);
        if (step % 12 && !state.panel.open()) return true;
        const bool day = home && state.story.at == 2 && state.story.t > 7.8 && state.saying.there();
        if (!picture(state, day && !seen.count("day") ? &trial : nullptr)) return false;
        show();
        const auto save = [&](const char* name) {
            return !seen.insert(name).second || trial.save(name, draw_.graphics, canvas_, size_.width, size_.height);
        };
        if (home && screen_.speaking()) {
            if (screen_.above() && !save("above")) return false;
            if (day && !save("day")) return false;
            if (state.story.at == 6 && !save("evening")) return false;
        }
        if (home && state.story.at == 5 && state.caption.t > 1) return save("breath");
        if (home && state.story.at == 6 && screen_.quiet() && state.hint_t > 5.3) return save("light");
        if (state.hero.hp < reclaim::kHearts && !save("hurt")) return false;
        if (home && state.hold > 0.5) return save("step");
        if (!home && state.hold > 1.3) return save("stone");
        if (state.panel.kind == reclaim::Panel::kBind) return save(state.have[reclaim::kRoot] ? "root" : "wind");
        if (state.over && state.over_t >= 1) return save("garden");
        return true;
    });
    return passed && seen.size() == 10 + seen.count("hurt");
}

bool Play::measure(reclaim::Cost& cost, int stride, const std::string& test) {
    if (!cost.ready() || !screen_.ink.open()) return false;
    rules_.start_home();
    const double began = Clock::now();
    if (!prepare(nullptr, rules_, &cost)) return false;
    cost.note("load", rules_, 0, began);
    bool home = true;
    const auto frame = [&](const reclaim::Rules& state, const reclaim::Input& input, int step) {
        take_events(window_, devices_);
        if (window_.closing()) return false;
        const bool change = home != state.is_home();
        if (change) {
            const double start = Clock::now();
            if (!prepare(nullptr, state, &cost)) return false;
            cost.note("load", state, step, start);
            home = state.is_home();
        }
        const double start = Clock::now();
        view_.step(state, 1. / 60);
        screen_.step(state, input);
        if (change || step % stride == 0) {
            cost.begin();
            picture(state);
            show();
            cost.note("frame", state, step, start);
            if (step == 0) cost.first();
        }
        return true;
    };
    if (test == "start" || test == "kept") {
        rules_.step(1. / 60, {});
        if (!frame(rules_, {}, 0)) return false;
    } else if (test == "soak") {
        const double start = Clock::now();
        for (int step = 0; Clock::now() - start < 605; ++step) {
            rules_.events.clear();
            rules_.step(1. / 60, {});
            if (!frame(rules_, {}, step)) return false;
            Clock::sleep(start + (step + 1) / 60. - Clock::now());
        }
    } else if (!reclaim::journey(devices_, false, 7, frame)) return false;
    return cost.saved();
}

bool Play::run(reclaim::Trial* trial, bool story, bool keys) {
    if (!screen_.ink.open()) return false;
    constexpr double kStep = 1.0 / 60;
    rules_.start_home();
    if (!prepare(trial, rules_)) return !trial && window_.closing();
    if (story) return route(*trial, keys);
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
            const auto input = hand_.read(devices_, rules_);
            rules_.step(kStep, input);
            screen_.step(rules_, input);
            hand_.feel(devices_, rules_);
            if (home != rules_.is_home() && !prepare(trial, rules_)) return !trial && window_.closing();
            view_.step(rules_, kStep);
            step++;
            changed = true;
            if (home != rules_.is_home()) break;
        }
        if (!changed) continue;
        if (!picture(rules_)) return false;
        if (trial && !trial->picture(step - 1, rules_, draw_.graphics, canvas_, size_.width, size_.height)) return false;
        show();
        if (trial && step > trial->kLast) return trial->passed();
    }
}

}  // namespace

int main(int argc, char** argv) {
#ifdef RECLAIM_COMMIT
    if (argc == 2 && std::string(argv[1]) == "--version") return puts(RECLAIM_COMMIT) < 0 ? 1 : 0;
#endif

    const std::string mode = argc > 1 ? argv[1] : "";
    const bool story = mode == "--story-pad" || mode == "--story-keys";
    const bool keys = mode == "--keys" || mode == "--story-keys";
    const bool small = argc == 4 && std::string(argv[3]) == "small";
    const bool cost = mode == "--cost" && argc == 6;
    const bool scripted = cost || ((story || keys || mode == "--pad") && (argc == 3 || small));
    if (argc != 1 && !scripted) return fprintf(stderr, "reclaim [--pad|--keys|--story-pad|--story-keys FOLDER [small] | --cost CSV HEIGHT STRIDE TEST]\n"), 1;
    WindowSettings settings;
    settings.title = "Reclaim";
    settings.full_screen = false;
    settings.hidden = scripted;
    if (scripted) settings.width = small ? 640 : 1280, settings.height = small ? 480 : 720, settings.fixed = true;
    if (cost) {
        const std::string test = argv[5];
        if (test != "frames" && test != "parts" && test != "soak" && test != "start" && test != "kept") return 1;
        settings.height = std::atoi(argv[3]);
        if (settings.height != 720 && settings.height != 1080 && settings.height != 1440 && settings.height != 0) return 1;
        settings.width = settings.height * 16 / 9;
    }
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
        if (cost) {
            reclaim::Cost log(argv[2], drawing.graphics, argv[5]);
            const int stride = std::atoi(argv[4]);
            ok = stride > 0 && Play(window, drawing, engine, devices).measure(log, stride, argv[5]);
        } else {
            if (scripted && !story) trial.start(devices, keys);
            ok = Play(window, drawing, engine, devices).run(scripted ? &trial : nullptr, story, keys);
        }
        devices.stop();
        drawing.stop();
    } else {
        window.show_message(error);
    }
    window.close();
    return ok ? 0 : 1;
}
