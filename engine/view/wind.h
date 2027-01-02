// The one wind that moves everything: what grows, rain, leaves in the air, mist and the surface of water. It blows from the east. Gusts of
// two to four seconds travel with it and cross the picture in about one and a half. They come quickly and go slowly, with lulls between
// them, and now and then there is a strong one.
// Everything asks for the wind at its own place, so that one sees a gust come, pass and go.
//
// The shaders work out the same (kGusts in shaders.h): whoever changes one changes the other.
#pragma once

#include "core/gust.h"

namespace beyond {

struct Wind {
    inline static float across = -0.96f, down = 0.28f;     // its direction in the room, 1 long. A land of our own turns it (ShaderSet::turn_wind)
    static constexpr float kPace = GustWave::kPace;                     // how far a gust gets in a step

    // How strong it is at a place, from 0 in a lull to 1 in the strongest gusts. Times the wind of a room's mood that is what moves.
    // `time` counts the pictures as in the shaders.
    static float gust(float x, float y, float time);
    // All gusts there from the first step to this one, so that something can turn as fast as they blow.
    static double gusts(float x, float y, double time);
    // How hard it rains there, up to 1. Rain comes with the gusts, and in curtains that follow each other.
    static float downpour(float x, float y, float time);
};

// So far the clouds have gone whose shadows lie on the ground, in parts of their picture, which is 720 pixels wide. They know one way. Over a land of our
// own they go with its wind.
struct Clouds {
    struct Way {
        float across, down;
    };
    inline static bool is_own = false;
    inline static Way own = {0, 0};
    static Way at(float time) { return is_own ? own : Way{time * 0.00031f, time * 0.00012f}; }
};

// How far the water has come that wakes a land of our own (Rules::wake in game/rules). What grows says itself when that is (Meadow::Growing).
struct Wake {
    inline static float at = 0;
    inline static float grows = 0.05f;  // how long a card takes until it is as large as it gets, in the same measure
    inline static float brown = 0;      // how much earth the water of such a land has in it, from 0 to 1
};

}  // namespace beyond
