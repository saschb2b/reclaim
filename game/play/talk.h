// Two scenes in which people speak while Taper walks, for films of the words. Nobody holds a controller here.
#pragma once

#include <functional>

#include "game/play/voices.h"
#include "game/rules/rules.h"

namespace reclaim {

class Talk {
public:
    enum Place { kYard, kHeath };
    // `night`: dark, and it rains
    Talk(Rules& state, Place place, bool night);
    // One step of the scene, before that of the picture. Gives what she does, or false at the end.
    bool step(const Voices& voices, Input& input);
    bool jumped() const { return jumped_; }  // The scene has gone on somewhere else, and the eye has to follow at once.

private:
    void say(int who, const char* text);
    void stand(double x, double y, double dir);
    bool yard(const Voices& voices, Input& input);
    bool heath(const Voices& voices, Input& input);
    void weather();
    Rules& state_;
    Place place_;
    bool night_, jumped_ = true;
    int beat_ = 0, t_ = 0;
    Text next_;
};

}  // namespace reclaim
