#include <cstdlib>

#include "game/play/journey.h"

int main(int argc, char** argv) {
    bool passed = true;
    for (bool keys : {false, true}) {
        if (argc > 2 && keys != (std::atoi(argv[2]) != 0)) continue;
        beyond::Input devices;
        devices.start(false);
        devices.controllers.choose(beyond::ControllerFamily::kAutomatic, true);
        passed &= reclaim::journey(devices, keys, argc > 1 ? std::atoi(argv[1]) : 7, {});
        devices.stop();
    }
    return passed ? 0 : 1;
}
