// Writes what one hears into files. It never opens the sound device.
//
//   hear FOLDER             every sound alone, NAME.wav
//   hear OUT.wav stay       the last evening as the script of a player goes through it (game/play/journey.h), without a picture. Also `run` and `twitch`, `heath` for a walk over each ground, `blows` for a short fight, and `snores` for the way up to the sleeping pack
//   hear OUT.wav sip        one last sip on the dry lake, as its board has it
//   hear OUT.wav hills      dusk at the camp: who sits at the fire hears five hills pass, and one that is late
//   hear OUT.wav below      night below the bridge of the old channel. Also `dusk`, when the six walk over it
#include <chrono>
#include <cstdio>
#include <cstring>

#include "game/play/journey.h"
#include "game/rules/small_one.h"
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

// "One last sip" as the board has it, until the rules can play it. So many seconds after the beginning each thing happens.
int last_sip(const char* out) {
    constexpr double kHat = 8.0, kCork = 12.4, kPours = 16.4, kDrop = kPours + 2.9, kWakes = 22.4, kEnd = 29.6;
    Rules state{7};
    state.start_heath(), state.wolves.clear(), state.people.clear(), state.cut = {};
    Sounds sounds;
    sounds.wait();
    SmallOne small;
    small.step(state, 1.0 / 60), small.dry_out(), small.step(state, 1.0 / 60);
    const double x = small.x = state.hero.x - 14, y = small.y = state.hero.y;
    sounds.crust = {&small, [](const SmallOne& one, int third) {
        constexpr double kOff[] = {3.15, 1.55, 3.3};  // as in the picture (look/figures.cpp)
        return one.does == SmallOne::kLies || (one.does == SmallOne::kWakes && one.t < kOff[third]) ? 1.0 : 0.0;
    }};
    beyond::Wind::across = -1, beyond::Wind::down = 0;  // from the lake to the camp
    Tape before, tape;
    Rolls rolls(77);
    double crumb = 0.9;
    for (int step = -240; step < static_cast<int>(kEnd * 60); step++) {
        const double t = step / 60.0;
        const auto now = [&](double at) { return t >= at && t - 1.0 / 60 < at; };
        state.events.clear(), state.heard.clear(), state.wind.a = kPi, state.wind.strong = 0.15;
        sounds.lake.hard = 1, sounds.lake.hat = smooth(kHat, kHat + 0.9, t);
        if (t > crumb && t < kHat + 0.5) sounds.hear(Sounds::Small::kCrumb, x - 20 * rolls.part(), y, state), crumb = t + rolls.between(0.35, 1.1);
        if (now(kHat + 1.5)) sounds.hear(Sounds::Small::kCrumb, x - 6, y, state);  // The last one rolls to a stop, and no other one comes.
        if (now(kCork)) sounds.hear(Sounds::Small::kCork, x + 8, y, state);
        if (now(kPours)) sounds.hear(Sounds::Small::kSip, x, y, state);
        if (now(kDrop)) sounds.hear(Sounds::Small::kDrop1, x, y, state);
        if (now(kDrop + 0.55)) sounds.hear(Sounds::Small::kDrop2, x, y, state);
        if (now(kDrop + 1.45)) sounds.hear(Sounds::Small::kDrop3, x, y, state);
        if (now(kWakes)) small.drink();
        else if (t > kWakes && small.does == SmallOne::kWakes) small.t = t - kWakes;
        sounds.step(state, 1.0 / 60, static_cast<float>(step + 240));
        (step < 0 ? before : tape).step(sounds.mixer);
    }
    printf("hat %.1f, cork %.1f, water %.1f, drops %.1f %.1f %.1f, it wakes %.1f, of %.1f s\n", kHat, kCork, kPours, kDrop, kDrop + 0.55, kDrop + 1.45, kWakes, kEnd);
    return tape.save(out) ? 0 : 1;
}
}  // namespace

int main(int argc, char** argv) {
    if (argc == 2) return each(argv[1]);
    if (argc != 3) return fprintf(stderr, "hear FOLDER | hear OUT.wav stay|run|twitch|heath|blows|snores|dry|hills|below|dusk|sip\n"), 1;
    if (!std::strcmp(argv[2], "sip")) return last_sip(argv[1]);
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
