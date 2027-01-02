// Everybody who lives here besides the hero, in the picture: the pack, what sleeps in the mud, the people, their dog and their sheep. The rules say what each of them does, and this says how
// that looks: which movement of its body goes with it, and how one goes over into the next.
//
// Each kind has one file, game/models/living/NAME.glb. So far that is clay (engine/tools/models/living/clay.py). Whoever makes a real body gives it the same name and the same names of
// movements, and nothing changes here.
#pragma once

#include <array>
#include <deque>
#include <vector>

#include "game/look/snorer.h"
#include "game/look/struck.h"
#include "game/rules/small_one.h"
#include "view/living.h"
#include "view/things.h"

namespace reclaim {

class Figures {
public:
    enum Kind : uint8_t { kWolf, kMud, kOld, kDog, kSheep, kBed, kHer, kOkka, kFenna, kTjark, kJelle, kSmall, kYoung, kHat, kHeld, kKinds };

    explicit Figures(beyond::Graphics& graphics) : graphics_(graphics) {}
    void open(int rows);  // for a picture as high as this
    void close();
    void begin() { all_.clear(); }  // another land
    void step(const Rules& state, double seconds);   // after the rules, with the events of that step
    const Snorer* snorer = nullptr;                  // whose breath the sixth hill shows, stepped before this
    const SmallOne* small_one = nullptr;             // who goes with her, if anybody does,
    const SmallOne* other_one = nullptr;             // and who still lies there as a lump, for that one to pull
    // How much of each third of the earth is still on it (Living::earth). The last one is off before it opens an eye.
    static double earth_on(const SmallOne& small, int third);
    void add(const Rules& state, std::vector<beyond::Stand>& to) const;
    // Where a piece came out of this one of the pack at the last blow, in the land, z up. False if nothing is missing on it. One gap for each blow, so what flies out starts there.
    bool last_gap(int number, beyond::Vector& at) const;

private:
    // How one of them moves now
    struct Shown {
        const char* name = "stands";
        double lasts = 0;     // Of what is done once: as long as the rules take for it. 0: over and over again
        double part = 0;      // of that, from 0 to 1
        double over = 0.16;   // seconds in which it comes out of what was before
        double turned = 0;    // in degrees, 0 to the south and 90 to the east
        double up = 0;        // so high in the air it is,
        double sunk = 0;      // and so deep in the water
        double back = 0;      // so far behind its place in the rules it is seen
        double buried = 0;    // or in loose ground, which hides that part of it
        double looks = 0;     // so far to its left it turns its head, in degrees
        double nods = 0;      // and so far down
        bool is_there = true, is_danger = false;
        bool is_around = false;  // She holds her wrap open around Taper.
        double half = 7;      // of what it touches of the ground
        double presses = 0, ahead = 0;  // so far around it the grass lies flat, and so far ahead of it the middle of that is
        double deep = 0;      // and how far that reaches up and down (things.h)
        double line = 1;      // Who is awake has one (LivingPage)
        double blows = 0;     // so hard it blows on the grass ahead of it, up to 1
        double earth[3] = {}, cracks = 0;  // on the small one, and how far that has come apart
        double water = 1;     // in the hollow on its head,
        double wind_x = 0, wind_y = 0;  // and how hard the wind goes through its down, to the east and to the south
    };
    struct One {
        Kind kind = kWolf;
        int number = 0;       // of all of them
        bool is_known = false;
        Shown shown;
        double x = 0, y = 0;               // where one sees it,
        double was_x = 0, was_y = 0;       // and where the rules have it
        double stride = 0, pace = 0;       // so far it has walked, and how fast it is
        double speed_x = 0, speed_y = 0;   // and where it was going, in the last step
        double phase = 0, since = 0;       // of its movement from 0 to 1, and for how long it has that
        int state = -1;                    // of a beast, as the rules have it, and for how long it has that
        double in_state = 0;
        enum Lies : uint8_t { kUp, kAsleep, kInPieces } lies = kUp;  // one of the pack, as a part of the ground
        double rose = 9, fell_x = 0, fell_y = 0;  // since when it gets up, and where it fell apart
        bool has_bed = false;              // the ground around it where it sleeps or has slept, and how far that is torn, from 0 to 1
        double bed_x = 0, bed_y = 0, torn = 0;
        beyond::Living bed;
        double begins = 0;                 // how much of getting up is done before that
        bool hurries = false;              // while it gets up
        double looks = 0, nods = 0;        // where its head is on its way there
        beyond::HeroPose before, now;      // the movement before this one, where that ended, and what one sees
        int hp = -1;
        double bites = 0, back = 0;        // since when it has bitten her, and how far behind its place it is seen for that
        Blow blow;                         // the last one, how it stood and where it looked when that came,
        beyond::HeroPose held;
        double held_turned = 0, heap = 0;  // and how far its heap lies on the side away from the blade
        std::vector<beyond::Living::Gap> gaps;  // one for each blow that went in
        beyond::Living living;
    };
    One& find(Kind kind, int number);
    void feel(One& one, const Beast& beast, const Rules& state, double seconds);
    void answer(One& one, double seconds);
    void lay_bed(One& one, const Beast& beast, const Land& land, double seconds);
    void show(One& one, const Body& body, const Shown& what, const Land& land, double seconds);
    Shown shown_of(One& one, const Beast& beast, const Rules& state) const;
    Shown shown_of_pack(One& one, const Beast& beast, const Rules& state) const;
    Shown shown_of(One& one, const Person& person, const Rules& state) const;
    Shown shown_of_her(One& one, const Person& her, const Rules& state) const;
    Shown shown_of_gran(One& one, const Person& her, const Rules& state) const;    // on her bench, at the beginning
    Shown shown_of(One& one, const Hero& young, const Rules& state) const;          // Taper at six
    Shown shown_of(One& one, const State::Hat& hat) const;                          // while nobody has it on
    Shown shown_of(One& one, const Dog& dog) const;
    Shown shown_of(One& one, const Sheep& sheep, const Rules& state) const;
    Shown shown_of(One& one, const SmallOne& small, const Rules& state) const;

    // At the table, at the bed and at the fire (supper.cpp)
    static Shown shown_at_supper(double dir, State::Supper::Gran does, double since);
    static Shown shown_at_supper(double dir, State::Supper::Taper does, double since);
    void hold(One& one, const Rules& state) const;  // what it has in its hands, after `show`

    beyond::Graphics& graphics_;
    std::array<beyond::LivingKind, kKinds> kinds_;
    beyond::Living bed_;  // what all of them leave
    std::deque<One> all_;
    double time_ = 0;
};

}  // namespace reclaim
