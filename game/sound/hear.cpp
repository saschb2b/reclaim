// Writes what one hears into files. It never opens the sound device.
//
//   hear FOLDER             every sound alone, NAME.wav
//   hear OUT.wav stay       the last evening as the script of a player goes through it (game/play/journey.h), without a picture. Also `run` and `twitch`, `heath` for a walk over each ground, `blows` for a short fight, and `snores` for the way up to the sleeping pack
//   hear OUT.wav hills      dusk at the camp: who sits at the fire hears five hills pass, and one that is late
#include <chrono>
#include <cstdio>
#include <cstring>

#include "game/play/journey.h"
#include "game/sound/sounds.h"
#include "game/sound/tape.h"
#include "view/wind.h"

using namespace reclaim;

namespace {
using Time = std::chrono::steady_clock;
double since(Time::time_point start) { return std::chrono::duration<double, std::milli>(Time::now() - start).count(); }

int each(const std::string& folder) {
    double all = 0;
    for (int which = 0; which < kSoundings; which++) {
        const auto start = Time::now();
        const auto file = wav(make_sound(which));
        const double took = since(start);
        all += took;
        char name[64];
        std::snprintf(name, sizeof name, "/%02d-%s.wav", which, name_of_sound(which));
        std::FILE* const to = std::fopen((folder + name).c_str(), "wb");
        if (!to) return fprintf(stderr, "cannot write into %s\n", folder.c_str()), 1;
        std::fwrite(file.data(), 1, file.size(), to);
        std::fclose(to);
        printf("%-24s %7.1f ms %7zu KB\n", name + 1, took, file.size() / 1024);
    }
    printf("all of them %.0f ms\n", all);
    return 0;
}

// The wind as in the game, so that the grass and the fire hear the same gusts as in the picture.
void blow(const Rules& state) { beyond::Wind::across = static_cast<float>(std::cos(state.wind.a)), beyond::Wind::down = static_cast<float>(std::sin(state.wind.a)); }

int hills(const std::string& to) {
    Sounds sounds;
    sounds.wait();
    Tape tape;
    Rules state(31);
    state.start_heath();
    state.clock = 0.51;
    state.hero.x = 300, state.hero.y = 848, state.hero.safe = {300, 848};
    int passed = 0;
    for (int step = 0; step < 44 * 60; step++) {
        state.events.clear();
        state.step(1.0 / 60, {});
        blow(state);
        for (const Event& event : state.events) {
            if (event.kind != Event::kPasses && event.kind != Event::kLeavesBoards) continue;
            printf("%7.2f s: hill %d %s the boards\n", step / 60.0, event.k + 1, event.kind == Event::kPasses ? "steps on" : "leaves");
            passed += event.kind == Event::kPasses;
        }
        sounds.step(state, 1.0 / 60, static_cast<float>(step + 1));
        tape.step(sounds.mixer);
    }
    printf("%d passed\n", passed);
    return tape.save(to) && passed == 6 ? 0 : 1;
}
}  // namespace

int main(int argc, char** argv) {
    if (argc == 2) return each(argv[1]);
    if (argc != 3) return fprintf(stderr, "hear FOLDER | hear OUT.wav stay|run|twitch|heath|blows|snores|dry|hills\n"), 1;
    if (!std::strcmp(argv[2], "hills")) return hills(argv[1]);
    const EveningRun visit = !std::strcmp(argv[2], "run") ? EveningRun::kRun : !std::strcmp(argv[2], "twitch") ? EveningRun::kTwitch : !std::strcmp(argv[2], "heath") ? EveningRun::kGrounds : !std::strcmp(argv[2], "dry") ? EveningRun::kDry : !std::strcmp(argv[2], "blows") ? EveningRun::kBlows : !std::strcmp(argv[2], "snores") ? EveningRun::kSnores : EveningRun::kMorning;
    beyond::Input devices;
    devices.start(false);
    devices.controllers.choose(beyond::ControllerFamily::kAutomatic, true);
    Sounds sounds;
    sounds.wait();
    Tape tape;
    double steps = 0, asks = 0, mixes = 0;
    int story = -1;
    const bool passed = journey(devices, false, 7, [&](const Rules& state, const Input&, int step) {
        blow(state);
        if (state.story.at != story) printf("%7.2f s: story %d\n", step / 60.0, story = state.story.at);
        for (const Event& event : state.events) if (event.kind == Event::kLull || event.kind == Event::kBreath || event.kind == Event::kKindle || (visit == EveningRun::kGrounds && event.kind == Event::kWade) || (visit == EveningRun::kBlows && event.kind != Event::kFoot)) printf("%7.2f s: event %d\n", step / 60.0, event.kind);
        auto start = Time::now();
        sounds.step(state, 1.0 / 60, static_cast<float>(step + 1));
        asks += since(start), start = Time::now();
        tape.step(sounds.mixer);
        mixes += since(start), steps++;
        return true;
    }, 19, visit);
    devices.stop();
    printf("%.1f s. One step: the ears %.4f ms, the mixer %.4f ms\n", steps / 60, asks / steps, mixes / steps);
    return tape.save(argv[1]) && passed ? 0 : 1;
}
