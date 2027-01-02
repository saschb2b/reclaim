#include <cstdlib>

#include "game/play/journey.h"

int main(int argc, char** argv) {
    if (argc == 1 || (argc == 2 && std::string(argv[1]) == "buttons")) {
        beyond::Input devices;
        devices.start(false);
        devices.controllers.choose(beyond::ControllerFamily::kAutomatic, true);
        reclaim::Rules game;
        game.start_heath();
        const bool ok = reclaim::run_to_fenna(devices, game, {});
        devices.stop();
        if (!ok || argc > 1) return ok ? 0 : 1;
    }
    bool passed = true;
    const auto play = [&](int seed, bool keys, reclaim::EveningRun visit = reclaim::EveningRun::kAll) {
        if (argc > 2 && keys != (std::atoi(argv[2]) != 0)) return;
        beyond::Input devices;
        devices.start(false);
        devices.controllers.choose(beyond::ControllerFamily::kAutomatic, true);
        passed &= reclaim::journey(devices, keys, seed, {}, 19, visit);
        devices.stop();
    };
    for (bool keys : {false, true}) {
        if (argc > 1) play(std::atoi(argv[1]), keys);
        else for (int seed : {1, 3, 7, 11, 42}) play(seed, keys);
    }
    if (argc == 1) for (const auto visit : {reclaim::EveningRun::kGrounds, reclaim::EveningRun::kBlows, reclaim::EveningRun::kSnores, reclaim::EveningRun::kDry, reclaim::EveningRun::kHills, reclaim::EveningRun::kBelow, reclaim::EveningRun::kDusk}) play(7, false, visit);  // what is filmed with its sound
    return passed ? 0 : 1;
}
