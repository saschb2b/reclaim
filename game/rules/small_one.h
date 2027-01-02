// The small one that goes with her. It is of this ground, so the pack cannot smell it, and the wind would carry it off, so it lives in her lee.
//
// It is clay, and in the dent on its head it carries water. Dry it is a lump of earth, until somebody gives it a sip.
//
// It only looks at the rules and never changes anything in them: whatever it does, the heath goes on as if it were not there (tests/rules_small_one.cpp).
#pragma once

#include <vector>

#include "game/rules/rules.h"

namespace reclaim {

class SmallOne : public Body {
public:
    enum Does : uint8_t {
        kKeeps,   // to her lee
        kTurns,   // goes to where her lee will be, before the wind does
        kShows,   // is busy with something that it has found
        kWarns,   // hides behind her from somebody who has not noticed her yet
        kSunk,    // is in the ground
        kLies,    // is dry, and a lump of earth
        kWakes,   // has got a sip, and gets up
        kGives,   // goes to the jar, and lets a little of its water run into it
        kSleeps,  // beside her, when she rests
        kPulls,   // at somebody who still lies there, a hand's width at a time
        kDoes
    } does = kKeeps;
    // What it says. Its voice is in the sound, and its head moves with it in the picture.
    enum Call : uint8_t {
        kFoundYou,  // It is out of the ground again, beside her.
        kSeesIt,    // It has got to what it wants to show.
        kIsAfraid,  // before it hides
        kIsWell,    // while it sleeps beside her
        kHeaves,    // at somebody whom it pulls
        kCalls
    } call = kFoundYou;
    int calls = 0;               // how often it has called, whatever it was
    double since_call = 99;      // seconds since the last one began
    static constexpr double kCallLasts[kCalls] = {0.64, 0.40, 0.48, 0.73, 0.35};  // seconds, as its voice has it (sound/plover.cpp)
    static constexpr double kHoldsBack = 10;  // So long it says nothing else, and what it did not say it does not say later. Only when it is afraid it does not wait.
    static constexpr double kStares = 0.9;  // seconds of a warning before it runs to her,
    static constexpr double kWaking = LastSip::first_look / 60., kGiving = 2.8;  // of getting up, and of giving
    static constexpr double kPulling = 2.4, kPull = 1.8;   // seconds for pulling once, and how far that gets somebody
    static constexpr double kSip = 0.35, kGift = 0.25;     // so much she gives it, and so much it gives to the jar
    bool is_there = false;       // Nobody has met it at home.
    bool walks = false;
    double t = 0;                // in this
    double up = 1;               // how much of it is out of the ground, from 0 to 1
    double water = 1;            // in its dent, from 0 to 1
    Point at;                    // where it stands to show or to give something, or whom it is afraid of
    int said[kDoes] = {};        // how often it has begun each

    void step(const Rules& game, double dt);
    void at_lake(const Rules& game, int which, double dt);
    void dry_out();                         // It lies there as a lump. If nobody has met it yet, that is where she comes to this land.
    void drink();                           // A sip for the lump, and it is somebody again.
    void help(SmallOne* other, Point to) { helps_ = other, to_ = to; }  // As long as that one lies there, it wants it over there. Nobody: nullptr
    double pulling() const { return does == kPulls ? there_ : 0; }  // seconds since it has begun to, once it has hold of that one
    double giving() const { return does == kGives ? there_ : 0; }  // seconds since it has begun to, once it stands there
    double blown(const Rules& game) const;   // how hard the wind gets at it, from 0. Whoever stands close before it keeps that off.
    Point showing() const { return find_; }  // The thing itself. It stands beside it, at a different place.
    // Whether an eye that looks down from the south sees somebody so small there, and no tree, rock or lip of the ground is before it
    static bool is_seen(const Land& land, double x, double y, double spare = 0);
    // Whether she stands before it, with her hat
    static bool is_behind(const Hero& her, double x, double y);
    // How high the grass and the reeds right before that place are, from 0 to 1
    static double grass_before(const Land& land, double x, double y);

private:
    void say(Call what) {
        if (what != kIsAfraid && since_call < kHoldsBack) return;
        call = what, calls++, since_call = 0;
    }
    void go_on(Does what) { does = what, t = 0, said[what]++; }
    void arrive(const Rules& game);
    void choose(const Rules& game, double dt);
    void lie(const Rules& game, double dt);
    void give(const Rules& game, double dt);
    void pull(const Rules& game, double dt);
    bool can_help(const Rules& game) const;
    bool finds_jar(const Rules& game);
    bool finds(const Rules& game);
    const Beast* fears(const Rules& game);
    bool may_speak(const Rules& game) const;
    Point place(const Rules& game) const;
    Point round_her(const Hero& her, Point to) const;
    void walk(const Rules& game, Point to, double most, bool now, double dt);
    double blows(const Rules& game) const { return knows_ ? game.wind.to : game.wind.a; }

    Routes routes_;
    Dice dice_{23};              // of its own, so that nobody else's day changes
    Point her_{-1e4, 0};         // where she was a step ago
    Point find_;                 // what it shows
    SmallOne* helps_ = nullptr;
    Point to_;                   // where it wants that one
    double waits_ = 0, stuck_ = 0, quiet_ = 9, since_warned_ = 99, since_shown_ = 60, there_ = 0, her_pace_ = 0, turned_ = 0;
    double looks_ = 0, look_until_ = 0;
    double gave_ = 1e9;          // seconds since it has given something to the jar
    Dice pauses_{29};            // and of their own, so that what it says changes nothing that it does
    double well_at_ = 0;         // seconds of its sleep until it says that again
    bool was_sunk_ = false;      // It is on its way out of the ground.
    bool is_put_ = false;        // The lump has its place.
    bool knows_ = false;         // that the wind will turn
    bool wants_ = false;         // to say something, and is not where one would see it
    double waited_ = 0;          // seconds since it wants to
    struct Known {
        int who;
        double until;
    };
    std::vector<Known> known_;   // of whom it has told already
    std::vector<int> seen_;      // of the things of the land, which it has looked at
};

}  // namespace reclaim
