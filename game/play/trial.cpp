#include "game/play/trial.h"

#include <cstdio>
#include <filesystem>

#include "core/png.h"
#include "game/bench_walk.h"
#include "system/clock.h"
#include "game/look/land_view.h"
#include "system/real_files.h"

namespace reclaim {

// Count the pictures with the same hand, before sending a single one. Play opens at step 96.
int opening_pictures(bool six, bool hat) {
    beyond::Input devices;
    devices.start(false);
    devices.controllers.add_script({{96, binding(Key::kUse).pad, 99}}, beyond::ControllerKind::kXbox);
    Bench yard;
    yard.open();
    FirstGame walk;
    Hand hand;
    auto& game = yard.game;
    int step = 0, skip = 0;
    for (; step < FirstGame::kLimit; ++step) {
        if (step > 96) press(devices, false, walk.press(yard));
        devices.begin_step(step);
        if (step <= 96) continue;
        game.events.clear();
        const auto input = hand.read(devices, game);
        if (game.at_bench) yard.play(input);
        else game.step(1. / 60, input);
        if (hat && game.talk.which == Talk::kCatchIt) skip = step / 2, hat = false;
        if (six && game.opening >= State::kTable) break;
        if (!six && game.talked[Talk::kHat] == Talk::steps_of(Talk::kHat)) break;
    }
    devices.stop();
    // The short clips stop before the new scene. The full film includes the last reply.
    return step / 2 - skip + (six ? 0 : 1);
}

// Walk in, look along the row, pour and start back.
Input Trial::at_lake(int step) const {
    Input in;
    if (step < 106) in.x = 1;
    if (step >= 492 && step < 504) in.x = -1;
    if ((step >= 568 && step < 580) || (drinker == 2 && step >= 640 && step < 652)) in.x = 1;
    in.act = step == pour_at();
    if (step >= walk_off() && step < walk_off() + 42) in.x = -1;
    return in;
}

bool Trial::yard_frame(beyond::Graphics& graphics, int canvas, beyond::Size size, double began) {
    const bool small = hat || sip;
    if (size.width != (small ? 1280 : 2560) || size.height != (small ? 720 : 1440)) return opening.end = Film::kSize, false;
    if (!film_out_) {
        const auto command = "ffmpeg -loglevel error -y -f rawvideo -pix_fmt rgba -s " + std::to_string(size.width) + "x" + std::to_string(size.height) + " -r 30 -i - -c:v libx264 -preset veryfast -threads 4 -crf 19 -pix_fmt yuv420p -movflags +faststart " + (sip ? "sip.mp4" : "asleep.partial.mp4");
#ifdef _WIN32
        film_out_ = _popen(command.c_str(), "wb");
#else
        film_out_ = popen(command.c_str(), "w");
#endif
        if (!film_out_) return opening.end = Film::kEncoder, false;
        std::setvbuf(film_out_, nullptr, _IONBF, 0);
        pixels_.resize(static_cast<size_t>(size.width * size.height * 4));
    }
    graphics.read(canvas, {0, 0, size.width, size.height}, pixels_.data());
    costs_.push_back((beyond::Clock::now() - began) * 1000);
    return opening.write(film_out_, pixels_.data(), pixels_.size());
}

bool Trial::finish_yard() {
    std::sort(costs_.begin(), costs_.end());
    if (FILE* f = std::fopen(path(sip ? "sip-time.txt" : "yard-time.txt").c_str(), "w")) {
        std::fprintf(f, "%zu pictures including readback. Half below %.2f ms. P99 %.2f ms.\n", costs_.size(), costs_[costs_.size() / 2], costs_[costs_.size() * 99 / 100]);
        std::fclose(f);
    }
    const bool saved = opening.close(film_out_);
    film_out_ = nullptr;
    return saved;
}

void Trial::start(beyond::Input& devices, bool keys, bool wait) {
    // Choose Play at 12. The second hand first walks out of reach, listens and comes back.
    first_ = wait ? 545 : 13;
    const int t = first_;
    std::vector<beyond::ScriptedPress> taps;
    const auto tap = [&](Key action, int start, int end) {
        const auto& b = binding(action);
        taps.push_back({start, keys ? b.script_key() : b.pad, end});
    };
    tap(Key::kUse, 12, 14);
    if (!push) {
        tap(Key::kSweep, t + 191, t + 194);
        tap(Key::kSweep, t + 213, t + 214);
        tap(Key::kStone, t + 234, t + 238);
    }
    if (keys) {
        if (wait) {
            tap(Key::kRight, 195, 255);
            tap(Key::kLeft, 640, 700);
        }
        tap(Key::kLeft, t + 178, t + 188);
        tap(Key::kLeft, t + 300, t + 328);
        devices.add_keys(taps);
    } else {
        devices.controllers.add_script(taps, beyond::ControllerKind::kXbox);
        std::vector<beyond::ScriptedPush> walk;
        if (wait) walk = {{195, 0, 1, 255}, {640, 0, -1, 700}};
        if (push) walk = {{210, 0, push / 100.0, 390}};
        else walk.insert(walk.end(), {{t + 178, 0, -1, t + 188}, {t + 300, 0, -1, t + 328}});
        devices.controllers.push_sticks(walk);
    }
}

bool Trial::picture(int step, const State& state, const LandView& view, bool sweep_sign, beyond::Graphics& graphics, int canvas, int width, int height) {
    if (push) {
        if (step < 210) return true;
        walked_ |= state.hero.moves;
        char name[32];
        std::snprintf(name, sizeof name, "walk-%03d", step - 210);
        return save(name, graphics, canvas, width, height);
    }
    if (step == 9) return state.time == 0 && save("title", graphics, canvas, width, height);
    if (sweep_sign && (first_ == 13 || step <= 630 || step > first_ + 207)) return false;
    if (step == last()) {
        for (const Swept& leaf : state.swept) {
            if (!leaf.gone && length(leaf.x - state.hero.x, leaf.y - state.hero.y) < 40)
                return save("quiet", graphics, canvas, width, height);
        }
        return false;
    }
    if (step == 630 && first_ > 13) return save("away", graphics, canvas, width, height);
    if (step == 718) return sweep_sign && save("near", graphics, canvas, width, height);
    if (step < first_) return true;
    step -= first_;
    if (step == 184) walked_ = state.hero.moves && state.hero.x < 365;
    for (const Event& event : state.events) {
        if (event.kind == Event::kLeaves && !swept_) {
            // The path goes west. A second pile must still be in sight ahead.
            for (const Swept& leaf : state.swept) {
                if (leaf.gone || leaf.x >= event.x) continue;
                const auto at = view.seen(leaf.x, leaf.y);
                if (at.x > 0 && at.x < 1 && at.y > 0 && at.y < 1) swept_ = true;
            }
            if (!swept_) return false;
        }
        if (event.kind == Event::kSweeps) {
            printf("step %d sweep\n", step);
            strokes_++;
        }
        if (event.kind == Event::kThrows) {
            printf("step %d throw\n", step);
            thrown_ = !state.shots.empty() && state.shots.back().kind == kThrow;
        }
    }
    const char* name = step == 184 ? "walk" : step == 201 ? "sweep" : step == 243 ? "stone" : nullptr;
    return !name || save(name, graphics, canvas, width, height);
}

bool Trial::save(const std::string& name, beyond::Graphics& graphics, int canvas, int width, int height) {
    beyond::Pixels picture{width, height, std::vector<uint8_t>(static_cast<size_t>(width * height * 4))};
    graphics.read(canvas, {0, 0, width, height}, picture.rgba.data());
    for (size_t i = 3; i < picture.rgba.size(); i += 4) picture.rgba[i] = 255;
    const auto png = beyond::write_png(picture);
    const std::string path = folder_ + "/" + name + ".png";
    FILE* const file = std::fopen(path.c_str(), "wb");
    if (!file) return false;
    const size_t written = std::fwrite(png.data(), 1, png.size(), file);
    return std::fclose(file) == 0 && written == png.size();
}

void Trial::pages(beyond::Input& devices, bool keys) {
    std::vector<beyond::ScriptedPress> presses;
    const auto tap = [&](int step, Key action) {
        const auto& b = binding(action);
        presses.push_back({step, keys ? b.script_key() : b.pad, step + 2});
    };
    tap(12, Key::kDown);
    tap(17, Key::kUse);  // Options
    for (const int step : {29, 33, 37}) tap(step, Key::kDown);
    tap(42, Key::kRight);
    tap(51, Key::kLeft);
    tap(62, Key::kDown);
    tap(68, Key::kUse);
    tap(77, Key::kUse);
    tap(90, Key::kBack);
    tap(97, Key::kDown);
    tap(102, Key::kUse);  // Controls
    tap(116, Key::kBack);
    tap(123, Key::kUp);
    tap(128, Key::kUp);
    tap(kBegins, Key::kUse);
    tap(kPauses, Key::kPause);
    tap(359, Key::kDown);
    tap(364, Key::kUse);  // Map
    tap(378, Key::kBack);
    tap(388, Key::kDown);
    tap(393, Key::kUse);  // Options
    tap(400, Key::kUp);
    for (const int step : {406, 412, 418}) tap(step, Key::kRight);  // the signs of the PlayStation
    tap(427, Key::kUp);
    tap(432, Key::kLeft);  // a little less sound
    tap(443, Key::kBack);
    tap(449, Key::kDown);
    tap(454, Key::kUse);  // Controls
    tap(469, Key::kBack);
    tap(475, Key::kDown);
    tap(480, Key::kUse);  // Back to title
    tap(495, Key::kBack);
    tap(kGoesOn, Key::kPause);
    if (keys) devices.add_keys(presses);
    else devices.controllers.add_script(presses, beyond::ControllerKind::kXbox);
}

bool Trial::page(int step, const Pages& menu, const State& state, beyond::Graphics& graphics, int canvas, int width, int height) {
    const auto shown = menu.page();
    if (step == 49 && menu.signs() != beyond::ControllerFamily::kNintendo) return false;
    if (step == 60 && menu.signs() != beyond::ControllerFamily::kAutomatic) return false;
    if (step == 73 && menu.vibrates()) return false;
    if (step == 85 && !menu.vibrates()) return false;
    if (step < kBegins && state.time != 0) return false;
    if (step == kPauses) paused_ = state.time;
    if (step >= kPauses && step < kGoesOn && (paused_ <= 0 || state.time != paused_)) return false;
    if (step == kPages && state.time <= paused_) return false;
    const auto take = [&](Pages::Page expected, const char* name) {
        return shown == expected && save(name, graphics, canvas, width, height);
    };
    switch (step) {
    case 9: return take(Pages::kHome, "start");
    case 27: return take(Pages::kOptions, "options");
    case 49: return take(Pages::kOptions, "signs");
    case 95: return shown == Pages::kHome;
    case 112: return take(Pages::kControls, "controls");
    case 341: return take(Pages::kPause, "fades");
    case 354: return take(Pages::kPause, "pause");
    case 374: return take(Pages::kMap, "map");
    case 386: return shown == Pages::kPause;
    case 403: return shown == Pages::kOptions;
    case 424: return menu.signs() == beyond::ControllerFamily::kPlayStation;
    case 440: return menu.options().sound == Options().sound - 1 && take(Pages::kOptions, "sound");
    case 465: return take(Pages::kControls, "playstation");
    case 491: return take(Pages::kLeave, "leave");
    default: return true;
    }
}

void Trial::resume(beyond::Input& devices, bool keys) {
    std::vector<beyond::ScriptedPress> presses;
    const auto tap = [&](int step, Key action) { presses.push_back({step, keys ? binding(action).script_key() : binding(action).pad, step + 2}); };
    tap(12, Key::kUse);  // Continue
    tap(38, Key::kPause);
    tap(60, Key::kUp);
    tap(68, Key::kUp);
    tap(76, Key::kUse);  // Back to title
    tap(90, Key::kDown);
    tap(98, Key::kUse);  // Leave
    tap(120, Key::kDown);
    tap(136, Key::kUse);  // New journey
    tap(156, Key::kBack);
    tap(172, Key::kUse);
    tap(186, Key::kUse);  // The answer that is chosen keeps the old one.
    tap(202, Key::kUse);
    tap(216, Key::kDown);
    tap(224, Key::kUse);
    if (keys) devices.add_keys(presses);
    else devices.controllers.add_script(presses, beyond::ControllerKind::kXbox);
}

bool Trial::again(int step, const Pages& menu, const Rules& state, beyond::Graphics& graphics, int canvas, int width, int height) {
    const auto shown = menu.page();
    const auto take = [&](Pages::Page expected, const char* name) { return shown == expected && save(name, graphics, canvas, width, height); };
    const auto is_there = [&](const char* name) {
        std::vector<uint8_t> file;
        return beyond::read_file(path(name), file) && file == old_;
    };
    switch (step) {
    case 11: return beyond::read_file(path("journey"), old_);
    case 50: return take(Pages::kPause, "resumed");
    case 115: return take(Pages::kHome, "title");
    case 132: return take(Pages::kHome, "new");
    case 150: return take(Pages::kLeave, "begin");
    case 168:
    case 198: return shown == Pages::kHome && is_there("journey");
    case 222: return shown == Pages::kLeave && is_there("journey");
    case 230: return shown == Pages::kPlay && state.is_home() && state.time < 1 && is_there("journey.old") && !is_there("journey");
    case 330: return take(Pages::kPlay, "begun");
    case kAgain: return state.is_home() && take(Pages::kPlay, "home");
    default: return true;
    }
}

// Its own journey, so that it needs no file from anywhere: on the heath, at that place and hour, and so far in the story
bool Trial::make_journey(double x, double y, double clock, int story) {
    std::error_code error;
    std::filesystem::create_directories(std::filesystem::u8path(folder_), error);
    Save save(folder_);
    Rules game;
    if (error || save.load(game) == Read::kDamaged) return false;
    game = Rules();
    game.start_heath();
    game.clock = clock;
    if (story == Away::kToTheFire) game.waits_for_okka = true;
    if (story == Away::kToTheStone) game.notes.rests = 1;
    if (story == Away::kAtTheStone) game.hero.x = kSpring.x, game.hero.y = kSpring.y + 40, game.remember();
    if (story >= Away::kWaterComes) game.bring_all_water(story == Away::kWaterComes ? 0.2 : kLongAgo), game.on[kWind] = kSweep;
    if (story >= Away::kOldAwake) game.have[kRoot] = true, game.on[kRoot] = kThrow, game.wake_old();
    if (story == Away::kOldRests) game.old.front().state = Beast::kRests, game.garden = 3;
    game.hero.x = x, game.hero.y = y, game.hero.safe = {x, y};
    game.place_pack();
    game.remember();
    return game.place_in_story() == story && game.fits(x, y, 5, Rules::kAsHero) && save.write(game);
}

void Trial::come_back(beyond::Input& devices) {
    devices.controllers.add_script({{12, binding(Key::kUse).pad, 14}}, beyond::ControllerKind::kXbox);
    devices.controllers.push_sticks({{kPushes, 0, 1, kStands + 10}});
}

bool Trial::came_back(int step, const Pages& menu, const Rules& state, beyond::Graphics& graphics, int canvas, int width, int height) {
    if (step == 40) printf("she %s\n", state.after_days.sits ? "sits" : "stands");
    if (step == 40) return menu.page() == Pages::kPlay && save("sits", graphics, canvas, width, height);
    if (step == kSaysIt) return save("says", graphics, canvas, width, height);
    if (step == kPushes) stood_ = {state.hero.x, state.hero.y};
    if (step == kPushes + 1) printf("she walked %.2f px with the first push\n", length(state.hero.x - stood_.x, state.hero.y - stood_.y));
    return step != kStands || (!state.after_days.sits && save("walks", graphics, canvas, width, height));
}

void Trial::controls(beyond::Input& devices) {
    const auto tap = [](int step, Key action) { return beyond::ScriptedPress{step, binding(action).pad, step + 2}; };
    devices.controllers.add_script({tap(12, Key::kDown), tap(20, Key::kDown), tap(28, Key::kUse)});
}

bool Trial::controls(int step, beyond::Input& devices, const Pages& menu, beyond::Graphics& graphics, int canvas, int width, int height, bool& done) {
    using beyond::Controllers;
    using beyond::ControllerKind;
    struct Hands { const char* name; ControllerKind kind; bool is_small; std::vector<int> held; double x, y; };
    static const std::vector<Hands> looks = [] {
        std::vector<Hands> all;
        for (const bool is_small : {false, true}) for (int i = 0; i < beyond::kControllerKinds; i++) all.push_back({is_small ? "small" : "kind", static_cast<ControllerKind>(i), is_small, {}, 0, 0});
        for (const auto kind : {ControllerKind::kXbox, ControllerKind::kPlayStation5, ControllerKind::kSteamDeck}) all.push_back({"held", kind, false, {3, 7}, 0.7, -0.6});
        for (const auto kind : {ControllerKind::kNintendo, ControllerKind::kPlayStation3, ControllerKind::kJoyCons}) all.push_back({"held", kind, false, {0, 5, 8, 12}, 0, 0});
        return all;
    }();
    done = false;
    if (step < kFirstLook) return true;
    if (menu.page() != Pages::kControls) return false;
    const int at = (step - kFirstLook) / kLook, now = (step - kFirstLook) % kLook, count = static_cast<int>(looks.size());
    if (at < count) {
        const Hands& look = looks[static_cast<size_t>(at)];
        if (now == 0) {
            std::vector<beyond::ScriptedPress> presses;
            for (const int button : look.held) presses.push_back({step + 2, button, step + kLook - 2});
            devices.controllers.add_script(std::move(presses), look.kind, look.is_small);
            if (look.x != 0) devices.controllers.push_sticks({{step + 2, 0, look.x, step + kLook - 2}, {step + 2, 1, look.y, step + kLook - 2}});
        }
        char name[32];
        std::snprintf(name, sizeof name, "%s-%02d", look.name, static_cast<int>(look.kind));
        return now != kLook - 5 || save(name, graphics, canvas, width, height);
    }
    // Three keys held down, and all of them let go again
    if (at == count && now == 0) {
        std::vector<beyond::ScriptedPress> presses;
        for (const Key key : {Key::kRun, Key::kUp, Key::kSweep}) presses.push_back({step + 2, binding(key).script_key(), step + kLook - 2});
        devices.add_keys(presses);
    }
    done = at > count && now == kLook - 5;
    return now != kLook - 5 || (!devices.shows_controller() && save(done ? "keys" : "keys-held", graphics, canvas, width, height));
}

void Trial::maps(beyond::Input& devices, bool keys) {
    std::vector<beyond::ScriptedPress> presses;
    const auto hold = [&](int step, Key action, int end) { presses.push_back({step, keys ? binding(action).script_key() : binding(action).pad, end}); };
    const auto tap = [&](int step, Key action) { hold(step, action, step + 2); };
    tap(12, Key::kUse);
    tap(40, Key::kMap);
    hold(130, Key::kNearer, 165);
    hold(175, Key::kFurther, 255);
    tap(262, Key::kMap);
    tap(276, Key::kMap);
    tap(288, Key::kBack);
    for (const int land : {kHomeMap, kWaterMap}) {
        tap(land + 10, Key::kMap);
        tap(land + 40, Key::kMap);
    }
    if (keys) {
        hold(70, Key::kLeft, 115);
        hold(70, Key::kDown, 94);
        devices.add_keys(presses);
    } else {
        devices.controllers.add_script(presses, beyond::ControllerKind::kXbox);
        devices.controllers.push_sticks({{70, 0, -1, 114}, {92, 1, 1, 113}});
    }
}

bool Trial::map(int step, const Pages& menu, const MapPage& map, const State& state, beyond::Graphics& graphics, int canvas, int width, int height) {
    const bool shown = menu.page() == Pages::kMap;
    if (step == 40) paused_ = state.time, stood_ = {state.hero.x, state.hero.y};
    // The game stands still behind it, and her feet feel nothing of what moves the map.
    if (step >= 40 && step < 262 && (!shown || state.time != paused_ || state.hero.x != stood_.x || state.hero.y != stood_.y)) return false;
    if (step == 262 || step == 288) return !menu.open();  // in the step of the press
    if (step == 276 || step == kHomeMap + 10 || step == kWaterMap + 10) return shown;
    const auto take = [&](bool is_right, const char* name) {
        if (!is_right) printf("step %d: the map is not as it has to be for %s: at %.0f, %.0f, %.2f near, \"%s\"\n", step, name, map.middle().x, map.middle().y, map.near(), map.named());
        return is_right && save(name, graphics, canvas, width, height);
    };
    switch (step) {
    case 43: return take(true, "fades");
    case 60: return take(length(map.middle().x - stood_.x, map.middle().y - stood_.y) < 1, "opens");
    case 128: return take(std::string(map.named()) == "The village", "village");
    case 170: return take(map.near() > 0.5, "near");
    case 258: return take(map.near() < 0.3, "far");
    case 272: return take(!shown && state.time > paused_, "back");
    case kHomeMap + 30: return take(shown, "home");
    case kWaterMap + 30: return take(shown, "water");
    default: return true;
    }
}

}  // namespace reclaim
