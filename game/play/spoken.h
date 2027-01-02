// Scenes in which people speak, for films of the words: two while Taper walks, Okka's talks, once heard and once left in the middle, those of the other three, and lines of up to four rows by day and at the fire. Nobody holds a controller here.
#pragma once

#include <functional>

#include "game/play/voices.h"
#include "game/rules/rules.h"

namespace reclaim {

class Spoken {
public:
    enum Place { kYard, kHeath, kOkka, kAway, kOthers, kDay, kFire };
    // `night`: dark, and it rains
    Spoken(Rules& state, Place place, bool night);
    // One step of the scene, before that of the picture. Gives what she does, or false at the end.
    bool step(const Voices& voices, Input& input);
    bool jumped() const { return jumped_; }  // The scene has gone on somewhere else, and the eye has to follow at once.

private:
    void say(int who, const char* text);
    void stand(double x, double y, double dir);
    bool yard(const Voices& voices, Input& input);
    bool heath(const Voices& voices, Input& input);
    bool okka(Input& input);
    bool away(Input& input);
    bool others(Input& input);
    bool rows(const Voices& voices);
    void weather();
    Rules& state_;
    Place place_;
    bool night_, jumped_ = true;
    int beat_ = 0, t_ = 0;
    Text next_;
};

}  // namespace reclaim
