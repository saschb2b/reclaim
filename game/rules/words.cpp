// What the pieces make of the skills, in words. All texts of the tale are placeholders until somebody has written them.
#include "game/rules/rules.h"

namespace reclaim {

const Rules::Made* Rules::made(Skill skill) const {
    static constexpr Made kByWind[kSkills] = {
        {"Flying sweep", "The sweep leaves the blade and goes where the wind goes."},
        {"Wind rider", "The stone stays in the wind and goes through whatever it meets."},
        {"Sparks", "The fire travels with the wind. Even wet ground burns."},
        {"Glide", "With the wind behind you, you glide. Over water, too."},
    };
    static constexpr Made kByRoot[kSkills] = {
        {"Thicket", "A hedge grows where you sweep. It hides you and holds others up."},
        {"Thorn stone", "Thorns grow where the stone lands. They hold whoever steps in."},
        {"Fire lilies", "Lilies grow out of the ashes. They heal."},
        {"Green trail", "It closes behind you as you roll. On water it is a path."},
    };
    static constexpr Made kByBoth[kSkills] = {
        {"Walking thicket", "The hedge runs off with the wind."},
        {"Seed flight", "The stone rides the wind and sows thorns along its way."},
        {"Walking garden", "A fire that goes with the wind and leaves lilies behind."},
        {"Green bridge", "You glide, and a path stays behind you."},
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
