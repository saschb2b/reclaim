// What one hears. It asks the rules what happens and what the wind does, and nobody asks it: the rules know of no sound.
//
// Her ears stand where Taper stands, and they never turn, because the picture never does. West is left. Every noise that goes on is played once for each ear, and
// each ear has its own loudness.
#pragma once

#include <atomic>
#include <cstdint>
#include <thread>
#include <vector>

#include "game/look/snorer.h"
#include "game/rules/rules.h"
#include "game/sound/makers.h"
#include "sound/mixer.h"

namespace reclaim {

class SmallOne;

class Sounds {
public:
    Sounds() = default;
    ~Sounds();
    Sounds(const Sounds&) = delete;
    Sounds& operator=(const Sounds&) = delete;

    // Calculates everything in a thread of its own, while the land is made. Until then it is quiet.
    void make();
    void wait();                  // only for a run that has to be the same each time
    // After each step of the rules. `gusts` is the time of the view, so that what bends is what rustles (view/wind.h).
    void step(const Rules& state, double seconds, float gusts);
    void rest(double seconds);    // in its place while a page is open
    void set_volume(int tenths);  // from 0 to 10, as in the options

    beyond::Mixer mixer;
    const Snorer* seen = nullptr;  // that of the view, whose step comes before this one (look/land_view.h)
    struct Crust {
        const SmallOne* on = nullptr;                             // who goes with her, if anybody does
        double (*left)(const SmallOne&, int third) = nullptr;     // how much of the earth is still on it in the picture (Figures::earth_on)
    } crust;

    // The night on the dry lake. Its scene says how hard the wind blows there and how far the hat is up against it, both from 0 to 1, and which of the small things happens (docs/boards/first-night.md).
    struct Lake { double hard = 0, hat = 0; } lake;
    enum class Small { kCrumb, kCork, kSip, kDrop1, kDrop2, kDrop3 };
    void hear(Small what, double x, double y, const Rules& state);

    // For the tests: how strong the wind is that each ear hears, and how much of a gust there is
    struct Ear {
        double leaves = 0, blades = 0, twigs = 0, air = 0;  // so loud
        double bright = 0;                                  // from 0, a breath of wind, to 1
    };
    const Ear& ear(int side) const { return ears_[side]; }

private:
    void begin();
    void listen(const Rules& state, float gusts, Ear (&to)[2]) const;
    void blow(double seconds, const Rules& state, float gusts);
    void burn(double seconds, const Rules& state);
    void walk(const Rules& state);
    void fight(const Rules& state);
    void overhead(const Rules& state);
    void pass(double seconds, const Rules& state);
    void lay_ear(double seconds, const Rules& state);
    void sleep(double seconds, const Rules& state);
    void heap(const Rules& state);
    void yard(double seconds, const Rules& state);
    void crack(const Rules& state);
    void speak(const Rules& state);
    void sink(double seconds, const Rules& state);
    int one_of(int from, int to, int& last);
    void shot(int which, double loud, double x, double y, const Rules& state, double pitch = 1);

    std::thread maker_;
    std::atomic<bool> made_{false};
    std::vector<std::vector<uint8_t>> files_;  // the mixer plays out of them
    bool begun_ = false;
    int loops_[kBehindHat + 1][2] = {};
    Ear ears_[2];
    double far_[2] = {};          // of the woods beyond the hills
    Rolls rolls_{5};
    double fire_ = 0, crack_in_ = 0;
    bool at_home_ = true;
    int last_crack_ = -1, last_foot_ = -1, last_leaf_ = -1, last_blow_ = -1;
    bool left_foot_ = false;
    double foot_x_ = 0, foot_y_ = 0, since_foot_ = 0;  // seconds since her last step
    int swish_ = -1;                                                // of a blade that is still on its way
    bool landed_ = false;
    struct Tread { double x = 0, y = 0, left = 0; };
    Tread treads_[6];             // of each hill: where it was, and how far it still is to its next step on the bridge
    struct Way { double x = 0, y = 0, left = 0; bool walks = false; };
    Way ways_[6];                 // of each hill on its way to the mud: where it was, and how far it is to its next step
    int last_hill_ = -1;
    double hush_ = 0, hushed_ = 0;  // from 0 to 1: she walks on dry ground, and the wind steps back. And how many seconds it still does
    double counts_ = 0;           // from 0 to 1: she stands at the fire, and the pack goes by
    double lays_ = 0;             // from 0 to 1: her ear is on the ground
    double breathes_ = 0;         // seconds left of the breath below
    int breath_[2] = {-1, -1};
    Point laid_at_;
    int snores_[2] = {-1, -1}, last_snore_ = -1;
    double gate_ = 0;             // of the opening, in the last step
    int last_stick_ = -1;
    double under_brim_ = 0;       // from 0 to 1: she sees nearly nothing, so she listens
    int earth_ = 0;               // pieces that are still on the small one
    double hard_ = 0, hat_ = 0;   // of the lake, and never in one jump
    int last_crumb_ = -1;
    double sinks_ = 0;            // from 0 to 1: the raft under her goes
    double raft_ = 0, bubble_in_ = 0;  // seconds that the raft under her had left in the last step, and until the next bubble comes up
    int last_bubble_ = -1, last_gulp_ = -1;
    int calls_ = -1, last_call_ = -1;  // of the small one: how many one has heard
    double wakes_ = -1;           // seconds since it has begun to, in the last step
    int last_heap_ = -1;          // the breath of the one that fell
    int snored_ = -1;             // Beast::k of the one whose breath that is
    Snorer own_;                  // where nobody sees anything
    double shown_ = 0;            // how much of the world there is, while the picture is dark
};

}  // namespace reclaim
