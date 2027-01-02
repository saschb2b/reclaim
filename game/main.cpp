// Reclaim. A hidden run plays the same game with the engine's scripted controller or keyboard.
#include <cstdio>
#include <cstdlib>
#include <set>
#include <string>

#include "game/bench_walk.h"
#include "game/play/yard_props.h"
#include "game/look/figures.h"
#include "game/look/land_view.h"
#include "game/play/cost.h"
#include "game/play/engine.h"
#include "game/play/first.h"
#include "game/play/trial.h"
#include "game/play/stop.h"
#include "game/play/journey.h"
#include "game/play/map_page.h"
#include "game/play/screen.h"
#include "game/play/spoken.h"
#include "game/play/pages.h"
#include "game/sound/sounds.h"
#include "game/sound/speaker.h"
#include "game/sound/tape.h"
#include "system/clock.h"
#include "system/window.h"
#define SDL_MAIN_HANDLED
#include "system/program.h"
#include "core/log.h"
#include "system/real_files.h"
#include "view/hero_body.h"

bool read_model(const std::string& path, std::vector<uint8_t>& to);

namespace {

using namespace beyond;

class Play {
public:
    Play(Window& window, Drawing& drawing, Engine& engine, Input& devices, int arguments)
        : window_(window), draw_(drawing), devices_(devices), shaders_(drawing.graphics), view_(engine.world, drawing, shaders_), screen_(drawing.graphics, devices),
          pages_(window, drawing, devices, screen_.ink), map_(drawing, view_, screen_.ink, devices), speaker_(arguments) {}

    bool measure(reclaim::Cost& cost, int stride, const std::string& test);
    bool run(reclaim::Trial* trial, bool story, bool keys, bool pages, bool maps, const std::string& resume, bool lake);
    bool stand_on(reclaim::Trial& trial, bool home, bool water);

private:
    bool first_picture(Quality quality, const std::function<void(bool)>& shown);
    void page_land(const reclaim::Rules& state, bool title);
    void props(const reclaim::Rules& state);
    void fit();
    void show(reclaim::Cost* cost = nullptr);
    bool prepare(reclaim::Trial* trial, const reclaim::Rules& state, reclaim::Cost* cost = nullptr, bool title = false);
    bool picture(const reclaim::Rules& state, reclaim::Trial* before = nullptr);
    bool route(reclaim::Trial& trial, bool keys);
    bool talk(reclaim::Trial& trial);

    Window& window_;
    Drawing& draw_;
    Input& devices_;
    ShaderSet shaders_;
    reclaim::LandView view_;
    reclaim::Screen screen_;
    reclaim::Pages pages_;
    reclaim::MapPage map_;
    reclaim::Sounds sounds_;
    reclaim::Speaker speaker_;  // closes before the sounds go
    bool still_ = false, first_ready_ = false;
    reclaim::Bench bench_;
    reclaim::Rules& rules_ = bench_.game;
    reclaim::Rules poster_;
    reclaim::SmallOne small_;
    const bool goes_along_ = std::getenv("RECLAIM_SMALL_ONE") != nullptr;  // The chick, to try out. Without that word it is not there.
    reclaim::Hand hand_;
    Clock clock_;
    Size size_{};
    int canvas_ = 0;
    double drift_ = 0;
};

void Play::fit() {
    clock_.set_display(window_.refresh_rate());
    const Size size{std::max(1, window_.width()), std::max(1, window_.height())};
    if (canvas_ && size_ == size) return;
    size_ = size;
    still_ = false;
    Graphics& graphics = draw_.graphics;
    graphics.set_window(size.width, size.height);
    if (canvas_) graphics.resize_surface(canvas_, size.width, size.height);
    else canvas_ = graphics.add_surface(size.width, size.height);
}

// Keep the last picture. On a fast display the clock often wants to show it twice.
void Play::show(reclaim::Cost* cost) {
    Graphics& graphics = draw_.graphics;
    graphics.set_blending(false);
    draw_.surface(canvas_, 0, 0);
    graphics.set_blending(true);
    graphics.end_picture();
    if (cost) cost->sent();
    window_.swap();
    if (cost) cost->mark("Swap");
}

bool Play::prepare(reclaim::Trial* trial, const reclaim::Rules& state, reclaim::Cost* cost, bool title) {
    const double began = Clock::now();
    bool first = true;
    for (;;) {
        take_events(window_, devices_);
        if (window_.closing()) return false;
        if (window_.take_change() || first) fit();
        const double now = Clock::now();
        if (first) map_.close();
        draw_.graphics.set_target(canvas_);
        if (first && trial) reclaim::first_still(draw_.graphics, screen_.ink, size_.width, size_.height);
        else screen_.ink.loading(size_.width, size_.height, now - began, first ? 0 : view_.done());
        draw_.graphics.reset_target();
        if (first && trial && !trial->save("loading", draw_.graphics, canvas_, size_.width, size_.height)) return false;
        show();
        if (cost) cost->loading();
        view_.open(size_, cost ? cost->quality : Quality::kFull, state.at_bench);
        if (first) view_.begin(state);
        first = false;
        do {
            if (!view_.prepare(state, title) && !map_.prepare(state)) {
                if (trial) printf("land ready in %.2f seconds\n", Clock::now() - began);
                clock_.interrupt();
                return true;
            }
        } while (Clock::now() - now < 0.018);
    }
}

// Even after linking, the driver can stop for seconds on the first draw.
bool Play::first_picture(Quality quality, const std::function<void(bool)>& shown) {
    fit();
    const auto work = [&](const std::atomic<bool>& stop, std::atomic<bool>& drawing) {
        view_.open(size_, quality, rules_.at_bench);
        view_.begin(rules_);
        while (!stop && view_.prepare(rules_, true)) {}
        while (!stop && map_.prepare(rules_)) {}
        if (stop) return;
        drawing = true;
        page_land(rules_, true);
        pages_.remember(canvas_);
        draw_.graphics.end_picture();
        uint8_t pixel[4];
        draw_.graphics.read(pages_.land(size_.width, size_.height), {0, 0, 1, 1}, pixel);
        first_ready_ = true;
    };
    return reclaim::first_view(window_, devices_, draw_.graphics, screen_.ink, work, shown);
}

void Play::props(const reclaim::Rules& state) {
    if (!state.at_bench && state.opening != reclaim::State::kRiver) return;
    if (!pages_.open() || pages_.page() == reclaim::Pages::kHome)
        drift_ = std::fmod(drift_ + std::cos(state.wind.a) * state.wind.strong, 560.);
    const auto was = draw_.graphics.settings();
    draw_.graphics.set_view(0, 0, float(size_.width), float(size_.height), {0, 0, size_.width, size_.height});
    reclaim::YardProps{draw_, view_, size_.width, size_.height, size_.width * view_.magnification() / view_.camera().width()}.show(state, drift_);
    draw_.graphics.set_settings(was);
}

void Play::page_land(const reclaim::Rules& state, bool title) {
    if (title && state.at_bench) {
        view_.step(state, 1. / 60);
    } else if (title && pages_.continuing) {
        view_.step(state, 1. / 60);
        view_.look_at(reclaim::clamp(state.hero.x - 62, 215, state.land.width - 215),
                      reclaim::clamp(state.hero.y - 20, 130, state.land.height - 130));
    } else if (title) {
        if (!still_ || !poster_.is_home()) {
            poster_ = state;
            poster_.cut = {};
            poster_.hero.x = 301;
            poster_.hero.y = 248;
            poster_.hero.dir = 2.05;
            poster_.people.clear();
        }
        // The wind can move her coat and the meadow without starting the tale.
        poster_.time += 1. / 60;
        view_.step(poster_, 1. / 60);
        view_.look_at(246, 191);
    }
    draw_.graphics.set_target(pages_.land(size_.width, size_.height));
    view_.draw(title && !pages_.continuing && !state.at_bench ? poster_ : state, {0, 0, float(size_.width), float(size_.height)});
    props(state);
    draw_.graphics.reset_target();
    still_ = true;
}

bool Play::picture(const reclaim::Rules& state, reclaim::Trial* before) {
    auto& graphics = draw_.graphics;
    if (pages_.page() == reclaim::Pages::kMap) {
        pages_.remember(canvas_);
        const auto was = graphics.settings();
        graphics.set_target(canvas_);
        map_.draw(state, size_.width, size_.height);
        graphics.reset_target();
        graphics.set_settings(was);
        pages_.fade(canvas_);
        return true;
    }
    if (pages_.open()) {
        const bool title = pages_.page() == reclaim::Pages::kHome;
        if ((title && !first_ready_) || !still_) page_land(state, title);
        first_ready_ = false;
        pages_.draw(canvas_, state);
        return true;
    }
    if (still_ && state.is_home() && state.time == 0) view_.look_at(state.hero.x, state.hero.y - 10);
    still_ = false;
    pages_.remember(canvas_);
    graphics.set_target(canvas_);
    graphics.clear(0xff000000);
    view_.draw(screen_.meadow.shown(state), {0, 0, static_cast<float>(size_.width), static_cast<float>(size_.height)});
    props(state);
    const bool saved = !before || before->save("before", graphics, canvas_, size_.width, size_.height);
    screen_.draw(state, view_, size_);
    graphics.reset_target();
    pages_.fade(canvas_);
    return saved;
}

// Both scenes of the talk, 30 pictures a second. The words must never leave the page or cover whoever speaks. Some pictures are there without words, too (tools/pages/contrast.py).
bool Play::talk(reclaim::Trial& trial) {
    int frame = 0;
    using reclaim::Spoken;
    constexpr const char* kNames[] = {"yard", "heath", "okka", "away", "others", "rows-day", "rows-fire"};
    for (const int place : {Spoken::kYard, Spoken::kHeath, Spoken::kOkka, Spoken::kAway, Spoken::kOthers, Spoken::kDay, Spoken::kFire}) {
        const bool rows = place >= Spoken::kDay;
        if (rows != trial.rows || (!rows && (place >= Spoken::kOkka) != trial.okka)) continue;
        Spoken scene(rules_, static_cast<Spoken::Place>(place), trial.night);
        if (!prepare(nullptr, rules_)) return false;
        const char* const name = kNames[place];
        frame = 0;
        std::string saved;
        for (int step = 0;; step++) {
            take_events(window_, devices_);
            if (window_.closing()) return false;
            devices_.begin_step(step);
            reclaim::Input input;
            const bool goes_on = scene.step(screen_.voices, input);
            screen_.step(rules_, input);
            view_.step(rules_, 1. / 60);
            if (scene.jumped()) view_.look_at(rules_.hero.x, rules_.hero.y - 10);
            if (!goes_on) break;
            if (step > 3000) return false;
            if (step % 2) continue;
            if (rows) {  // one still of each line, and every picture is asked
                const auto& voices = screen_.voices;
                if (!picture(rules_)) return false;
                show();
                if (!voices.now().there()) continue;
                if (voices.covers()) return printf("%s: the words cover somebody: %s\n", name, voices.now().text.c_str()), false;
                if (voices.now().t < 2 || voices.now().text == saved) continue;
                saved = voices.now().text;
                char file[32];
                std::snprintf(file, sizeof file, "%s-%d-%d", name, ++frame, voices.rows());
                if (!trial.save(file, draw_.graphics, canvas_, size_.width, size_.height)) return false;
                continue;
            }
            const bool bare = step % 60 == 0;
            if (!picture(rules_, bare ? &trial : nullptr)) return false;
            show();
            char file[32];
            if (bare) {
                std::snprintf(file, sizeof file, "bare-%s-%04d.png", name, frame);
                std::rename(trial.path("before.png").c_str(), trial.path(file).c_str());
            }
            std::snprintf(file, sizeof file, "%s-%04d", name, frame++);
            if (!trial.save(file, draw_.graphics, canvas_, size_.width, size_.height)) return false;
            const auto& voices = screen_.voices;
            const reclaim::PageSize page(size_.width, size_.height);
            const auto& box = voices.box();
            const double edge = reclaim::kEdge * page.s - 1;
            if (voices.now().there() && (box.left < edge || box.right > page.w - edge || box.top < 0 || box.bottom > page.h || box.meets(voices.body())))
                return printf("%s %d: the words stand wrong: %s\n", name, frame - 1, voices.now().text.c_str()), false;
        }
        printf("%s has %d pictures\n", name, frame);
        if (frame < (rows ? 4 : 200)) return false;
    }
    return true;
}

bool Play::route(reclaim::Trial& trial, bool keys) {
    pages_.skip();  // Nobody steps the pages from here on, so a page that fades would stay on every picture.
    if (trial.talks) return talk(trial);
    if (trial.turns) {
        reclaim::Cost timing(trial.path("picture-time.csv").c_str(), draw_.graphics, "frames");
        if (!timing.ready()) return false;
        return reclaim::turns(devices_, rules_, [&](const reclaim::Rules& state, const reclaim::Input& press, int step) {
            take_events(window_, devices_);
            if (window_.closing()) return false;
            const double start = Clock::now();
            timing.begin();
            screen_.step(state, press);
            view_.step(state, 1. / 60);
            if (!picture(state)) return false;
            show(&timing);
            timing.note("frame", state, step, start);
            const auto& eye = view_.camera();
            const auto& h = state.hero;
            printf("turn %d %.17g %.17g %.17g %.17g %.17g %.17g %.17g\n", step, h.x, h.y, h.dir, h.stride, h.roll,
                   eye.x + eye.sides().left + Scene::kWidth / 2., eye.y + eye.sides().top + Scene::kHeight / 2.);
            if (!trial.film || step % 2) return true;
            char name[32];
            std::snprintf(name, sizeof name, "turn-%04d", step / 2);
            return trial.save(name, draw_.graphics, canvas_, size_.width, size_.height);
        });
    }
    if (trial.buttons) {
        using reclaim::Key;
        Key shown = Key::kUse;
        int until = 0;
        return reclaim::run_to_fenna(devices_, rules_, [&](const reclaim::Rules& state, const reclaim::Input& press, int step) {
            take_events(window_, devices_);
            if (window_.closing()) return false;
            screen_.step(state, press);
            view_.step(state, 1. / 60);
            if (press.act || press.roll || press.sweep) {
                shown = press.roll ? Key::kRoll : press.sweep ? Key::kSweep : Key::kUse;
                until = step + 24;
            }
            if (step % 2) return true;
            if (!picture(state)) return false;
            draw_.graphics.set_target(canvas_);
            const auto sign = [&](Key key, int at) { screen_.ink.hint(key, binding(key).verb, at, 48, 21, 1); };
            if (press.run) sign(Key::kRun, 95);
            if (step < until) sign(shown, press.run ? 275 : 95);
            draw_.graphics.reset_target();
            show();
            char name[32];
            std::snprintf(name, sizeof name, "buttons-%04d", step / 2);
            return trial.save(name, draw_.graphics, canvas_, size_.width, size_.height);
        });
    }
    std::set<std::string> seen;
    int evening = 0;
    const char* const of_heath = trial.visit == reclaim::EveningRun::kGrounds ? "heath" : trial.visit == reclaim::EveningRun::kBlows ? "blows" : trial.visit == reclaim::EveningRun::kSnores ? "snores" : trial.visit == reclaim::EveningRun::kDry ? "dry" : trial.visit == reclaim::EveningRun::kHills ? "hills" : nullptr;
    const bool on_heath = of_heath;
    bool filmed = false;
    reclaim::Tape tape;
    if (trial.sound) sounds_.wait();
    constexpr int kHold = 150;  // 2.5 seconds per move in the film
    int frames[reclaim::kPieces] = {}, left = 0;
    bool home = true;
    const bool passed = reclaim::journey(devices_, keys, 7, [&](const reclaim::Rules& state, const reclaim::Input& input, int step) {
        take_events(window_, devices_);
        if (window_.closing()) return false;
        if (home != state.is_home() && !prepare(nullptr, state)) return false;
        home = state.is_home();
        screen_.step(state, input);
        view_.step(screen_.meadow.shown(state), 1. / 60);
        // The film with its sound begins when the wind is about to turn. Both begin with the same step.
        if (trial.sound) {
            sounds_.step(state, 1. / 60, static_cast<float>(view_.steps()));
            filmed = filmed || on_heath || state.story.at >= 2;
            if (filmed) tape.step(sounds_.mixer);
            else sounds_.mixer.advance(1. / 60);
        }
        const bool choice = state.panel.kind == reclaim::Panel::kBind && screen_.meadow.age() == 16;
        if (trial.film && state.panel.kind == reclaim::Panel::kBind && (input.sweep || input.stone || input.ember || input.roll)) left = kHold;
        const bool frame = left > 0 && left-- % 2 == 0;
        const bool at_fire = trial.visit != reclaim::EveningRun::kAll && !on_heath && state.story.at >= 6;
        const bool film = trial.sound ? filmed && tape.steps() % 2 == 1 : trial.visit == reclaim::EveningRun::kStay && at_fire && step % 2 == 0;
        if (step % 12 && !choice && !frame && !film) return true;
        const bool day = home && state.story.at == 2 && state.story.t > 7.2 && state.saying.there();
        if (!picture(state, day && !seen.count("day") ? &trial : nullptr)) return false;
        show();
        const auto save = [&](const char* name) {
            return !seen.insert(name).second || trial.save(name, draw_.graphics, canvas_, size_.width, size_.height);
        };
        if (film) {
            char name[32];
            std::snprintf(name, sizeof name, "%s-%04d", of_heath ? of_heath : "evening", evening++);
            if (!trial.save(name, draw_.graphics, canvas_, size_.width, size_.height)) return false;
        }
        if (at_fire) {
            if (state.autumn && !state.cut.on()) return save("autumn");
            if (state.wrap == 1) return save("under");
            if (state.story.phase == reclaim::State::Story::kAgain) return save("twitch");
            if (state.hearth_lit && state.story.t > 10) return save("smoke");
            return true;
        }
        if (frame) {
            const auto piece = reclaim::choosing(state.panel);
            char name[32];
            std::snprintf(name, sizeof name, "%s-%03d", piece == reclaim::kWind ? "wind" : "root", frames[piece]++);
            if (!trial.save(name, draw_.graphics, canvas_, size_.width, size_.height)) return false;
        }
        if (home && screen_.voices.speaking() && screen_.voices.now().who >= 0) {
            if (day && !save("day")) return false;
            if (state.story.at == 6 && !save("evening")) return false;
        }
        if (home && state.story.at == 5 && state.caption.t > 1) return save("breath");
        if (home && state.story.at == 6 && screen_.voices.quiet() && state.hint_t > 5.3) return save("light");
        if (state.hero.hp < reclaim::kHearts && !save("hurt")) return false;
        if (home && state.hold > 0.5) return save("step");
        if (!home && state.hold > 1.3) return save("stone");
        if (choice) {
            const auto piece = reclaim::choosing(state.panel);
            constexpr const char* names[][4] = {{"wind", "rider", "sparks", "glide"}, {"thicket", "root", "lilies", "bridge"}};
            return save(names[piece][static_cast<reclaim::Skill>(state.on[piece])]);
        }
        if (state.over && state.over_t >= 1) return save("garden");
        return true;
    }, trial.film ? kHold : 19, trial.visit);
    if (trial.sound && !tape.save(trial.path(std::string(of_heath ? of_heath : "evening") + ".wav"))) return false;
    if (on_heath) return passed && evening > 300;
    if (trial.visit != reclaim::EveningRun::kAll) {
        return passed && seen.count("autumn") && seen.count(trial.visit == reclaim::EveningRun::kRun ? "smoke" : "under") &&
               (trial.visit != reclaim::EveningRun::kTwitch || seen.count("twitch"));
    }
    if (trial.film) for (int count : frames) if (count != kHold * 2) return false;
    return passed && seen.size() == 15 + seen.count("hurt");
}

bool Play::measure(reclaim::Cost& cost, int stride, const std::string& test) {
    if (!cost.ready() || !screen_.ink.open()) return false;
    const bool paired = test.rfind("pair-", 0) == 0;
    const std::string place = paired ? test.substr(5) : "";
    const bool start_away = paired && place != "walk" && place != "yard";
    rules_.start_home();
    const double began = Clock::now();
    const bool launch = test == "start" || test == "kept";
    const bool behind = launch && first_picture(cost.quality, [&](bool notice) { cost.loading(notice); });
    if (!start_away && !behind && !prepare(nullptr, rules_, &cost, launch)) return false;
    if (window_.closing()) return false;
    if (!start_away) cost.note("load", rules_, 0, began);
    if (launch) {
        const double start = Clock::now();
        devices_.begin_step(0);
        pages_.step(0, false);
        picture(rules_);
        show();
        cost.note("frame", rules_, 0, start);
        cost.first();
        return cost.saved();
    }
    pages_.skip();
    if (test == "frames") view_.after = [&](const char* name) { cost.mark(name); };
    bool home = true, was_home = true;
    double x = 0, y = 0;
    const auto frame = [&](const reclaim::Rules& state, const reclaim::Input& input, int step) {
        // The last picture has finished on the chip. Change turns before starting the next clock.
        if ((paired && step % 30 == 0) || (test == "paired" && step % 180 == 0)) {
            std::printf("turn %d\n", step);
            std::fflush(stdout);
            if (std::getchar() != '+') return false;
        }
        take_events(window_, devices_);
        if (window_.closing()) return false;
        bool moved = true;
        if (paired) {
            const bool yard = state.is_home();
            moved = !step || yard != was_home || x != state.hero.x || y != state.hero.y;
            x = state.hero.x, y = state.hero.y, was_home = yard;
            const bool here = place == "walk" || (yard ? place == "yard" :
                place == "heath" || place == (state.awake ? "awake" : "dry") ||
                (place == "lake" && state.awake && reclaim::kLake.inside(x, y) >= -60));
            if (!here) return true;
        }
        const bool change = home != state.is_home();
        if (change) {
            const double start = Clock::now();
            if (!prepare(nullptr, state, &cost)) return false;
            cost.note("load", state, step, start);
            home = state.is_home();
        }
        const bool draws = moved && (change || step % stride == 0);
        const double start = Clock::now();
        if (draws) cost.begin();
        screen_.step(state, input);
        view_.step(screen_.meadow.shown(state), 1. / 60);
        if (draws) {
            cost.mark("View step");
            picture(state);
            cost.mark("Interface");
            show(&cost);
            cost.note("frame", state, step, start);
        }
        return true;
    };
    if (test == "soak") {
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

// For the pictures of the map: a land through which she has walked
bool Play::stand_on(reclaim::Trial& trial, bool home, bool water) {
    if (home) rules_.start_home();
    else rules_.start_heath(water);
    constexpr reclaim::Point kDry[] = {{30, 620}, {250, 830}, {560, 960}, {420, 850}, {640, 700}, {760, 560}, {1010, 420}, {1230, 380}, {1010, 560}, {770, 640}};
    constexpr reclaim::Point kWet[] = {{1230, 380}, {1500, 430}, {1750, 500}, {1500, 850}, {1200, 1000}, {900, 1050}, {620, 560}, {1000, 250}, {720, 640}};
    reclaim::Point from = kDry[0];
    const auto go = [&](const reclaim::Point& to) {
        for (int i = 1; i <= 24; i++) rules_.hero.x = from.x + (to.x - from.x) * i / 24, rules_.hero.y = from.y + (to.y - from.y) * i / 24, rules_.remember();
        from = to;
    };
    if (!home) for (const reclaim::Point& to : kDry) go(to);
    if (water) for (const reclaim::Point& to : kWet) go(to);
    return prepare(&trial, rules_);
}

// The same ticks empty the bottle in the picture and at the ear.
static void hear_lake(reclaim::Sounds& sounds, const reclaim::Rules& state, const reclaim::LandView& view) {
    using S = reclaim::LastSip;
    using Note = reclaim::Sounds::Small;
    const auto& sip = state.sip;
    if (sip.phase == S::kAway) {
        sounds.lake = {}, sounds.crust = {};
        return;
    }
    const int which = sip.given() ? sip.at : 0;
    sounds.crust = {&view.lump(which), reclaim::Figures::earth_on};
    const int tick = sip.ticks;
    sounds.lake.hard = 1;
    sounds.lake.hat = !state.hero.sits ? 0 : sip.phase == S::kKneel ? reclaim::smooth(60, 114, tick) : 1;
    const int step = static_cast<int>(std::round(state.time * 60));
    if (!state.hero.sits && step % 43 == 15) sounds.hear(Note::kCrumb, S::place((step / 43) % 3), S::middle.y, state);
    if (sip.phase == S::kKneel && tick == 286) sounds.hear(Note::kCork, state.hero.x, state.hero.y, state);
    if (sip.phase != S::kPour) return;
    const auto hear = [&](Note note) { sounds.hear(note, S::place(which), S::middle.y, state); };
    if (tick == S::stream) hear(Note::kSip);
    if (tick == S::drops[0]) hear(Note::kDrop1);
    if (tick == S::drops[1]) hear(Note::kDrop2);
    if (tick == S::drops[2]) hear(Note::kDrop3);
}

bool Play::run(reclaim::Trial* trial, bool story, bool keys, bool pages, bool maps, const std::string& resume, bool lake) {
    if (!screen_.ink.open()) return false;
    constexpr double kStep = 1.0 / 60;
    reclaim::Save save(trial ? resume : reclaim::Save::folder(lake));
    reclaim::Options options;
    if (!trial || !resume.empty()) {
        using reclaim::Read;
        const auto read = save.options(options);
        pages_.settings_failed = read != Read::kEmpty && read != Read::kReady;
        if (trial) options.full = false;
        if (read == Read::kReady) pages_.apply(options);
        pages_.journey = save.load(rules_);
        pages_.continuing = pages_.journey == Read::kReady;
        const bool away = trial && trial->away;
        if (pages_.continuing) rules_.come_back(away ? reclaim::Away::kLong : save.days_away());
        pages_.unsaved = save.blocked();
    }
    if (!trial || trial->sound || trial->asleep || trial->sip) sounds_.make();
    sounds_.set_volume(options.sound);
    sounds_.seen = &view_.snorer();
    if (lake) {
        if (!pages_.continuing) rules_.start_sip();
        pages_.skip();
        screen_.resume(rules_);
    } else if (trial && (trial->buttons || trial->turns)) {
        rules_.start_heath();
        if (trial->turns) rules_.hero.x = 480, rules_.hero.y = 700, rules_.hero.dir = 0;
    }
    else if (!pages_.continuing && trial && !trial->asleep && !pages) rules_.start_home();
    else if (!pages_.continuing) bench_.open();
    else if (rules_.opening != reclaim::State::kJourney && rules_.opening != reclaim::State::kRiver) bench_.open(rules_.opening);
    else screen_.resume(rules_);
    if (!lake && goes_along_) small_.dry_out(), view_.go_with(&small_), sounds_.crust = {&small_, reclaim::Figures::earth_on};
    bool playing = lake;
    const auto keep = [&] {
        if (!trial && playing) pages_.unsaved = !save.write(rules_);
    };
    if (!lake && !trial && first_picture(Quality::kFull, {})) {
        if (window_.closing()) return true;
        clock_.interrupt();
    } else if (maps ? !stand_on(*trial, false, false) : !prepare(trial, rules_, nullptr, (!trial || pages) && !lake)) return !trial && window_.closing();
    if (lake) view_.look_at(rules_.hero.x, rules_.hero.y - 10);
    if (!trial) speaker_.open(sounds_.mixer);
    if (story && trial->visit == reclaim::EveningRun::kAll) return route(*trial, keys);
    reclaim::FirstGame walk;
    reclaim::Tape yard_sound;
    bool before_hat = trial && trial->hat;
    if (trial && (trial->asleep || trial->sip)) sounds_.wait();
    const int context = window_.context();
    int step = 0;
    for (;;) {
        take_events(window_, devices_);
        if (window_.closing()) {
            keep();
            if (trial) trial->opening.end = reclaim::Film::kWindow;
            if (trial || !window_.closed_by_player() || !playing) return !trial;
            window_.stay();
            pages_.ask();
        }
        if (trial && trial->asleep && !trial->opening.context(window_.has_context() && window_.context() == context)) return false;
        if (!trial && (!window_.visible() || !window_.focused())) {
            hand_ = {};
            clock_.interrupt();
            sounds_.mixer.sleep();
            Clock::sleep(0.05);
            continue;
        }
        sounds_.mixer.wake();
        if (window_.take_change()) {
            fit();
            map_.close();
            view_.open(size_, Quality::kFull, rules_.at_bench);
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
            if (trial && trial->sip) reclaim::press(devices_, false, trial->at_lake(step));
            if (trial && trial->asleep && playing) reclaim::press(devices_, false, walk.press(bench_));
            devices_.begin_step(step);
            if (!trial && !devices_.focused()) {
                hand_ = {};
                clock_.interrupt();
                Clock::sleep(0.016);
                break;
            }
            const bool was_open = pages_.open(), was_map = pages_.page() == reclaim::Pages::kMap;
            const auto action = pages_.step(step, rules_.panel.open());
            if (pages_.page() != reclaim::Pages::kMap) map_.close();
            else if (was_map) map_.step(kStep);
            else {
                const double began = Clock::now();
                map_.open(rules_);
                if (trial) {
                    if (!picture(rules_)) return false;
                    uint8_t pixel[4];
                    draw_.graphics.read(canvas_, {0, 0, 1, 1}, pixel);  // when it is really there
                    printf("the map opens in %.1f ms\n", (Clock::now() - began) * 1000);
                }
            }
            if (!trial && !(options == pages_.options())) {
                options = pages_.options();
                pages_.settings_failed = !save.write(options);
                sounds_.set_volume(options.sound);
            }
            if (!was_open && pages_.open()) keep();
            if (was_open && !pages_.open()) {
                if (!playing && rules_.is_home() && !view_.room_ready()) {
                    reclaim::first_room(window_, devices_, draw_.graphics, screen_.ink, view_);
                    if (window_.closing()) return true;
                    clock_.interrupt();
                }
                if (!playing && pages_.continuing) {
                    const auto more = reclaim::LandView::ahead_of(rules_);
                    view_.look_at(rules_.hero.x + more.x, rules_.hero.y - 10 + more.y);
                }
                playing = true;
            }
            if (action == reclaim::Pages::kQuit) return !trial;
            if (action == reclaim::Pages::kTitle) {
                playing = false;
                still_ = false;
                rules_.events.clear();
            }
            if (action == reclaim::Pages::kNew) {
                const bool can = save.set_aside();
                pages_.begin(can);
                if (can) {
                    rules_ = reclaim::Rules();
                    bench_.open();
                    small_ = {}, small_.dry_out();
                    screen_.begin();
                    if (!prepare(nullptr, rules_)) return !trial && window_.closing();
                    // Whoever switches off now finds the new journey, and not an empty title.
                    pages_.unsaved = !save.write(rules_);
                    playing = true;
                }
            }
            if (was_open || pages_.open()) {
                hand_ = {};
                sounds_.rest(kStep);
                changed = true;
                step++;
                continue;
            }
            const bool home = rules_.is_home(), yard = rules_.at_bench;
            rules_.events.clear();
            const auto input = hand_.read(devices_, rules_);
            if (rules_.at_bench) bench_.play(input);
            else rules_.step(kStep, input);
            if (goes_along_) small_.step(rules_, kStep);
            if (!trial && save.due(rules_)) keep();
            screen_.step(rules_, input);
            if (pages_.vibrates()) hand_.feel(devices_, rules_);
            if ((home != rules_.is_home() || yard != rules_.at_bench) && !prepare(trial, rules_)) return !trial && window_.closing();
            view_.step(screen_.meadow.shown(rules_), kStep);
            if (lake) hear_lake(sounds_, rules_, view_);
            sounds_.step(rules_, kStep, static_cast<float>(view_.steps()));
            step++;
            changed = true;
            if (home != rules_.is_home()) break;
        }
        // The short film still plays all the way from the title, with the same hand and the same mixer.
        if (before_hat && rules_.talk.which == reclaim::Talk::kCatchIt) {
            yard_sound = {};
            before_hat = false;
        }
        if (trial && trial->six && rules_.opening >= reclaim::State::kTable) {
            if (before_hat || !trial->finish_yard()) return false;
            if (!yard_sound.save(trial->path("asleep.wav"))) return trial->opening.end = reclaim::Film::kSound, false;
            return true;
        }
        if (trial && (trial->asleep || trial->sip)) yard_sound.step(sounds_.mixer);
        else speaker_.update(sounds_.mixer, steps * kStep);
        if (before_hat) {
            if (step > reclaim::FirstGame::kLimit) return false;
            continue;
        }
        if (!changed) continue;
        if (story && !pages_.open()) return route(*trial, keys);
        if (trial && (((trial->asleep || trial->sip) && step % 2) || (trial->away && !trial->is_shown(step)))) continue;
        const double began = Clock::now();
        if (!picture(rules_)) return false;
        if (trial && trial->sip) {
            if (!trial->yard_frame(draw_.graphics, canvas_, size_, began)) return false;
            if (step == trial->sip_steps())
                return trial->finish_yard() && yard_sound.save(trial->path("sip.wav")) && rules_.sip.phase == reclaim::LastSip::kSeen && rules_.sip.at == trial->drinker && rules_.hero.x < reclaim::LastSip::knees.x - 20;
            show();
            continue;
        }
        if (trial && trial->asleep) {
            if (step == 90 || step == 120) {
                for (auto point : {reclaim::Bench::kGate, reclaim::Bench::kSeat}) {
                    const auto seen = view_.seen(point.x, point.y);
                    if (seen.x < 0.035 || seen.x > 0.965 || seen.y < 0.15 || seen.y > 0.9) return false;
                }
            }
            if (rules_.talk.on() && !rules_.talk.across() && !rules_.under_brim() && rules_.at_bench && rules_.talk.t > 2 && rules_.talk.which != reclaim::Talk::kMyTurn) {
                const auto& other = rules_.people.at(static_cast<size_t>(rules_.talk.who));
                const auto middle = view_.seen((rules_.hero.x + other.x) / 2, (rules_.hero.y + other.y) / 2);
                if (std::abs(middle.x - 0.5) > 0.09 || view_.magnification() < 1.4) {
                    std::fprintf(stderr, "Talk %d at step %d, centre %.2f, scale %.2f\n", rules_.talk.which, step, middle.x, view_.magnification());
                    return false;
                }
            }
            if (trial->six && screen_.voices.now().there()) {
                const auto& voice = screen_.voices;
                if (voice.rows() > 4) return false;
                if (voice.now().t < 2. / 60) std::printf("Step %d, %d rows: %s\n", step, voice.rows(), voice.now().text.c_str());
            }
            if (!trial->yard_frame(draw_.graphics, canvas_, size_, began)) return false;
            show();
            const bool told = !trial->six && rules_.talked[reclaim::Talk::kHat] == reclaim::Talk::steps_of(reclaim::Talk::kHat);
            if (told || step > reclaim::FirstGame::kLimit) {
                if (!trial->finish_yard() || !told) return false;
                if (!yard_sound.save(trial->path("asleep.wav"))) return trial->opening.end = reclaim::Film::kSound, false;
                return true;
            }
            continue;
        }
        if (trial && trial->shows_controls) {
            bool done = false;
            if (!trial->controls(step - 1, devices_, pages_, draw_.graphics, canvas_, size_.width, size_.height, done)) return false;
            if (done) return true;
        } else if (pages) {
            if (!resume.empty()) {
                if (!pages_.continuing) return false;
                if (step == 10 && !trial->save("continue", draw_.graphics, canvas_, size_.width, size_.height)) return false;
                if (trial->away) {
                    if (!trial->came_back(step, pages_, rules_, draw_.graphics, canvas_, size_.width, size_.height)) return false;
                    if (step > trial->kStands) return true;
                    show();
                    continue;
                }
                if (!trial->again(step, pages_, rules_, draw_.graphics, canvas_, size_.width, size_.height)) return printf("the second journey ends at step %d\n", step), false;
                if (step > trial->kAgain) return true;
                show();
                continue;
            }
            if (step == 10 && !trial->save("yard", draw_.graphics, pages_.land(size_.width, size_.height), size_.width, size_.height)) return false;
            if (!trial->page(step - 1, pages_, rules_, draw_.graphics, canvas_, size_.width, size_.height)) return false;
            if (step > trial->kPages) return !pages_.open();
        } else if (maps) {
            if (!trial->map(step - 1, pages_, map_, rules_, draw_.graphics, canvas_, size_.width, size_.height)) return printf("the trial of the map ends at step %d\n", step - 1), false;
            if (step == trial->kHomeMap && !stand_on(*trial, true, false)) return false;
            if (step == trial->kWaterMap && !stand_on(*trial, false, true)) return false;
            if (step > trial->kMaps) return true;
        } else if (trial && !trial->picture(step - 1, rules_, view_, screen_.sweep_sign(), draw_.graphics, canvas_, size_.width, size_.height)) return false;
        show();
        if (trial && !trial->shows_controls && !pages && !maps && step > trial->last()) return trial->passed();
    }
}

}  // namespace

static int play(int argc, char** argv, reclaim::Film& film) {
    beyond::begin_program();
#ifdef RECLAIM_COMMIT
    if (argc == 2 && std::string(argv[1]) == "--version") return puts(RECLAIM_COMMIT) < 0 ? 1 : 0;
#endif

    const std::string mode = argc > 1 ? argv[1] : "";
    using reclaim::EveningRun;
    const auto visit = mode == "--stay" ? EveningRun::kStay : mode == "--heard" ? EveningRun::kMorning : mode == "--heard-heath" ? EveningRun::kGrounds : mode == "--heard-blows" ? EveningRun::kBlows : mode == "--heard-dry" ? EveningRun::kDry : mode == "--heard-hills" ? EveningRun::kHills : mode == "--heard-snores" ? EveningRun::kSnores : mode == "--run" ? EveningRun::kRun : mode == "--twitch" ? EveningRun::kTwitch : EveningRun::kAll;
    const bool turns = mode == "--turns" || mode == "--turn-film";
    const bool story = turns || mode == "--buttons" || mode == "--talk" || mode == "--talk-night" || mode == "--talk-okka" || mode == "--talk-rows" || visit != EveningRun::kAll || mode == "--pieces" || mode == "--story-pad" || mode == "--story-keys";
    const bool away = mode == "--away", resume = away || mode == "--resume" || mode == "--resume-keys";
    const bool pages = mode == "--pages" || mode == "--pages-keys" || resume;
    const bool maps = mode == "--map" || mode == "--map-keys", controls = mode == "--controls";
    const bool wait = mode == "--wait-pad" || mode == "--wait-keys";
    const bool keys = mode == "--wait-keys" || mode == "--pages-keys" || mode == "--resume-keys" || mode == "--map-keys" || mode == "--keys" || mode == "--story-keys";
    const std::string size = argc == 4 || (away && argc == 8) ? argv[3] : "";
    const bool small = size == "small", large = size == "large", huge = size == "huge";
    const int push = mode == "--walk" && argc == 4 ? std::atoi(argv[3]) : 0;
    const bool walk = push > 0 && push <= 100;
    const bool cost = mode == "--cost" && (argc == 6 || argc == 7);
    const bool hat = mode == "--asleep" && argc == 4 && std::string(argv[3]) == "hat";
    const bool six = hat || (mode == "--asleep" && argc == 4 && std::string(argv[3]) == "six");
    const bool tussock = mode == "--sip" && argc == 4 && std::string(argv[3]) == "tussock";
    const bool sip = tussock || (mode == "--sip" && argc == 3);
    const bool lake = (mode == "--last-sip" && argc == 2) || sip;
    const bool scripted = six || cost || walk || sip || (mode == "--asleep" && argc == 3) || ((story || keys || pages || maps || controls || wait || mode == "--pad") && (argc == 3 || small || large || huge));
    if (argc != 1 && !scripted && !lake) return fprintf(stderr, "reclaim [--last-sip | --sip FOLDER [tussock] | --asleep|--pad|--keys|--wait-pad|--wait-keys|--story-pad|--story-keys|--buttons|--turns|--turn-film|--talk|--talk-night|--talk-okka|--talk-rows|--stay|--run|--twitch|--heard|--heard-heath|--heard-blows|--heard-snores|--heard-dry|--heard-hills|--pieces|--pages|--pages-keys|--map|--map-keys|--controls|--resume|--resume-keys FOLDER [small|large|huge] | --away FOLDER small|large|huge X Y CLOCK STORY | --walk FOLDER PERCENT | --cost CSV HEIGHT STRIDE TEST]\n"), 1;
    WindowSettings settings;
    settings.title = "Reclaim";
    settings.full_screen = false;
    const bool start = cost && (std::string(argv[5]) == "start" || std::string(argv[5]) == "kept");
    settings.hidden = scripted && !start;
    if (settings.hidden) settings.width = small ? 640 : large ? 1920 : huge ? 2560 : 1280, settings.height = small ? 480 : large ? 1080 : huge ? 1440 : 720, settings.fixed = true;
    if (mode == "--asleep") {
        if (!hat) settings.width = 2560, settings.height = 1440;
        film.wanted = reclaim::opening_pictures(six, hat);
    }
    if (cost) {
        const std::string test = argv[5];
        if (test != "frames" && test != "paired" && test != "pair-walk" && test != "pair-yard" && test != "pair-heath" && test != "pair-dry" && test != "pair-awake" && test != "pair-lake" && test != "parts" && test != "soak" && !start) return 1;
        settings.height = std::atoi(argv[3]);
        if (!start && settings.height != 720 && settings.height != 1080 && settings.height != 1440) return 1;
        if (start && settings.height != 0) return 1;
        settings.width = settings.height * 16 / 9;
    }
    Window window;
    std::string error;
    if (!window.open(settings, error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    if (settings.hidden) window.set_waiting(false);
    Drawing drawing;
    Engine engine(make_game(), drawing);
    bool ok = drawing.start(engine.game, Window::find_function, error);
    if (ok) {
        HeroBody::set_files(read_model);
        Input devices;
        devices.start(!settings.hidden);
        devices.controllers.choose(ControllerFamily::kAutomatic, true);
        reclaim::Trial trial(scripted ? argv[2] : "", film);
        trial.film = mode == "--pieces" || mode == "--turn-film";
        trial.sound = mode == "--heard" || mode == "--heard-heath" || mode == "--heard-blows" || mode == "--heard-snores" || mode == "--heard-dry" || mode == "--heard-hills";
        trial.buttons = mode == "--buttons";
        trial.talks = mode == "--talk" || mode == "--talk-night" || mode == "--talk-okka" || mode == "--talk-rows", trial.night = mode == "--talk-night", trial.okka = mode == "--talk-okka", trial.rows = mode == "--talk-rows";
        trial.turns = turns;
        trial.sip = sip, trial.drinker = tussock ? 1 : 2;
        trial.asleep = mode == "--asleep", trial.six = six, trial.hat = hat;
        trial.push = push;
        trial.away = away;
        trial.shows_controls = controls;
        if (cost) {
            reclaim::Cost log(argv[2], drawing.graphics, argv[5]);
            if (argc == 7) {
                const int quality = std::atoi(argv[6]);
                if (quality < 0 || quality >= kQualities) return 1;
                log.quality = static_cast<Quality>(quality);
            }
            const int stride = std::atoi(argv[4]);
            ok = stride > 0 && (start || (window.width() == settings.width && window.height() == settings.height)) &&
                 Play(window, drawing, engine, devices, argc).measure(log, stride, argv[5]);
        } else {
            trial.visit = visit;
            if (trial.sip) devices.controllers.add_script({}, beyond::ControllerKind::kXbox);
            else if (trial.asleep) devices.controllers.add_script({{96, reclaim::binding(reclaim::Key::kUse).pad, 99}}, beyond::ControllerKind::kXbox);
            else if (visit != EveningRun::kAll) devices.controllers.add_script({{12, reclaim::binding(reclaim::Key::kUse).pad, 14}}, beyond::ControllerKind::kXbox);
            else if (away) ok = argc == 8 && trial.make_journey(std::atof(argv[4]), std::atof(argv[5]), std::atof(argv[6]), std::atoi(argv[7])), trial.come_back(devices);
            else if (resume) trial.resume(devices, keys);
            else if (pages) trial.pages(devices, keys);
            else if (maps) trial.maps(devices, keys);
            else if (trial.talks) devices.controllers.add_script({{0, reclaim::binding(reclaim::Key::kUse).pad, 1}}, beyond::ControllerKind::kXbox);
            else if (controls) trial.controls(devices);
            else if (scripted && !story) trial.start(devices, keys, wait);
            ok = ok && Play(window, drawing, engine, devices, argc).run(scripted ? &trial : nullptr, story, keys, pages, maps, resume ? argv[2] : "", lake);
        }
        devices.stop();
        drawing.stop();
    } else {
        window.show_message(error);
    }
    window.close();
    return ok ? 0 : 1;
}

int main(int argc, char** argv) {
    beyond::find_console();
    reclaim::Film film;
    const int args = argc - (argc > 1 && std::string(argv[argc - 1]).find("--writing=") == 0 ? 1 : 0);
    if ((args == 3 || (args == 4 && (std::string(argv[3]) == "hat" || std::string(argv[3]) == "six"))) && std::string(argv[1]) == "--asleep") {
        int code = film.record(argc, argv, play);
        std::string error;
        if (!code && !beyond::rename_file("asleep.partial.mp4", "asleep.mp4", error)) {
            film.end = reclaim::Film::kEncoder;
            code = 1;
        }
        return film.report("asleep.txt", code);
    }
    const bool player = argc == 1;
    std::string folder = player ? reclaim::Save::folder() : argc > 2 && std::string(argv[1]) != "--cost" ? std::string(argv[2]) + "/" : "./";
    reclaim::StopNote note;
    if (player && !folder.empty()) {
#ifdef RECLAIM_COMMIT
        note.open(folder + "stopped.txt", RECLAIM_COMMIT);
#else
        note.open(folder + "stopped.txt", "local build");
#endif
    }
    const int code = play(argc, argv, film);
    beyond::end_program();
    if (code) {
        const std::string line = std::string(player ? "Playing" : "Testing the game") + " stopped, exit " + std::to_string(code) + ".\n";
        std::fputs(line.c_str(), stderr);
        if (!player) {
            std::string error;
            beyond::write_quickly(folder + "stopped.txt", {reinterpret_cast<const uint8_t*>(line.data()), line.size()}, error);
        }
    }
    if (player) note.close(code);
    return code;
}
