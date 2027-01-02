// Writes what one hears into files. It never opens the sound device.
//
//   hear FOLDER             every sound alone, NAME.wav
//   hear OUT.wav stay       the last evening as the script of a player goes through it (game/play/journey.h), without a picture. Also `run` and `twitch`, `heath` for a walk over each ground, `blows` for a short fight, and `snores` for the way up to the sleeping pack
//   hear OUT.wav hills      dusk at the camp: who sits at the fire hears five hills pass, and one that is late
//   hear OUT.wav below      night below the bridge of the old channel. Also `dusk`, when the six walk over it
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
}  // namespace

int main(int argc, char** argv) {
    if (argc == 2) return each(argv[1]);
    if (argc != 3) return fprintf(stderr, "hear FOLDER | hear OUT.wav stay|run|twitch|heath|blows|snores|dry|hills|below|dusk\n"), 1;
    const EveningRun visit = !std::strcmp(argv[2], "run") ? EveningRun::kRun : !std::strcmp(argv[2], "twitch") ? EveningRun::kTwitch : !std::strcmp(argv[2], "heath") ? EveningRun::kGrounds : !std::strcmp(argv[2], "dry") ? EveningRun::kDry : !std::strcmp(argv[2], "below") ? EveningRun::kBelow : !std::strcmp(argv[2], "dusk") ? EveningRun::kDusk : !std::strcmp(argv[2], "hills") ? EveningRun::kHills : !std::strcmp(argv[2], "blows") ? EveningRun::kBlows : !std::strcmp(argv[2], "snores") ? EveningRun::kSnores : EveningRun::kMorning;
    beyond::Input devices;
    devices.start(false);
    devices.controllers.choose(beyond::ControllerFamily::kAutomatic, true);
    Sounds sounds;
    sounds.wait();
    Tape tape;
    double steps = 0, asks = 0, mixes = 0;
    int story = -1;
    const bool passed = journey(devices, false, 7, [&](const Rules& state, const Input&, int step) {
        beyond::Wind::across = static_cast<float>(std::cos(state.wind.a)), beyond::Wind::down = static_cast<float>(std::sin(state.wind.a));
        if (state.story.at != story) printf("%7.2f s: story %d\n", step / 60.0, story = state.story.at);
        for (const Event& event : state.events) if (event.kind == Event::kLull || event.kind == Event::kBreath || event.kind == Event::kKindle || event.kind == Event::kPasses || (visit == EveningRun::kGrounds && event.kind == Event::kWade) || (visit == EveningRun::kBlows && event.kind != Event::kFoot)) printf("%7.2f s: event %d\n", step / 60.0, event.kind);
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
