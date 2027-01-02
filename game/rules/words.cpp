// What the pieces make of the skills, in words. All texts of the tale are placeholders until somebody has written them.
#include "game/rules/rules.h"

namespace reclaim {

const Rules::Made* Rules::made(Skill skill) const {
    static constexpr Made kByWind[kSkills] = {
        {"Flying sweep", "The sweep flies off with the wind."},
        {"Wind rider", "The stone flies with the wind and goes through things."},
        {"Sparks", "The fire runs with the wind, even over wet ground."},
        {"Glide", "You glide with the wind, over water too."},
    };
    static constexpr Made kByRoot[kSkills] = {
        {"Thicket", "A hedge grows where you sweep."},
        {"Thorn stone", "Thorns grow where the stone lands."},
        {"Fire lilies", "Lilies grow in the ash and heal you."},
        {"Green trail", "The way grows shut behind you, and holds you on water."},
    };
    static constexpr Made kByBoth[kSkills] = {
        {"Walking thicket", "The hedge runs off with the wind."},
        {"Seed flight", "The stone flies with the wind and sows thorns."},
        {"Walking garden", "The fire runs with the wind and leaves lilies."},
        {"Green bridge", "You glide and leave a path on the water."},
    };
    const bool by_wind = has(kWind, skill), by_root = has(kRoot, skill);
    return by_wind && by_root ? &kByBoth[skill] : by_wind ? &kByWind[skill] : by_root ? &kByRoot[skill] : nullptr;
}

const char* Rules::name_of(Skill skill) {
    static constexpr const char* kNames[kSkills] = {"Sweep", "Stone", "Ember", "Roll"};
    return kNames[skill];
}

const char* Rules::name_of(Piece piece) {
    static constexpr const char* kNames[kPieces] = {"The wind", "The root"};
    return kNames[piece];
}

}  // namespace reclaim
