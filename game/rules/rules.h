// The rules. One wind carries scent, fire, stones and everything that a piece of the land lets it carry.
//
// Nothing here knows of a picture or a sound, so a program can play it all by itself (tests/).
#pragma once

#include <string>

#include "game/rules/coming.h"
#include "game/rules/routes.h"
#include "game/rules/state.h"

namespace reclaim {

enum class Footing : uint8_t { kEarth, kGrass, kSand, kStone, kWater, kStraw, kFallen, kHeather, kBoards };
double carries(Footing ground);

class Rules : public State {
public:
    explicit Rules(int32_t seed = 7) : dice(seed) {}

    void start_home(bool yard = false);
    void start_heath(bool is_awake = false);
    void step(double seconds, Input input);
    void place_pack();  // after sleeping through dusk or opening a journey from before the evening walk
    void move_into(const Land& built);  // a journey from before the land got a new way or an old channel
    bool come_back(double days);  // after so many of ours without her, right after a journey is opened. Returns whether she sits there
    void remember();  // also for a journey saved before there was a map

    // --- What one may ask ------------------------------------------------------------------------------------------
    const Puff* scent_at(const Body& who, double& smell) const;
    Footing underfoot(double x, double y) const;
    bool is_home() const { return land.is_home; }
    bool has(Piece piece, Skill skill) const { return on[piece] == static_cast<int8_t>(skill); }
    static constexpr double kFirstHour = 0.33, kLate = 0.47;  // She comes to the heath under a high sun, and it goes down while she meets those at the fire.
    static constexpr double kToTheFire = 0.465, kSunset = 0.51, kGoRound = 0.542, kHomeward = 0.91, kDawn = 0.94;
    bool sits_east() const { return clock >= kGoRound || !wind.lee_is_east; }  // The smoke goes to the other side.
    Point seat_of(Person::Kind who) const;                                     // at the fire, on the side where they sit now
    static double to_wood(const Point& at);                                    // how far it is to the next log or stump at the fire
    static constexpr double kLakeWalk = kSunset - 47 / kDay;
    double pack_leaves() const { return awake ? kLakeWalk : kSunset; }
    bool is_first_afternoon() const { return arrives && bowl.tonight() && clock < kLate; }
    bool is_night() const { return clock > 0.56 && clock < kDawn; }
    double night() const { return is_home() ? dark : smooth(0.49, 0.59, clock) * (1 - smooth(0.91, 1, clock)); }
    bool is_wet(int cell) const { return awake && wake >= static_cast<double>(land.when[static_cast<size_t>(cell)]); }     // There is water, or the ground beside it has drunk.
    bool is_green(int cell) const { return awake && wake >= static_cast<double>(land.green[static_cast<size_t>(cell)]); }  // Something fresh grows there.
    bool is_damp(int cell) const { return is_wet(cell) || is_green(cell); }
    double depth_of(int cell) const;                 // It rises from the moment when the water gets there.
    bool is_isle() const { return awake && wake >= kIsleIsOne; }
    bool turns_mill() const { return depth_at(kWheel.x, kWheel.y) > 0.3; }
    double depth_at(double x, double y) const { return land.boards.carry(x, y) ? 0 : depth_of(land.at(x, y)); }
    double gust(double x, double y) const;           // how strong the wind is there, about 0 to 1
    Point wind_at(double x, double y, bool low = false) const;         // and how far it carries something in a second
    const Growth* growth_at(Growth::Kind kind, double x, double y) const;
    bool is_carried(double x, double y) const;       // by a leaf or a path on the water
    enum How { kAsHero, kFlying, kOnFoot, kSwimming, kLeaping };
    bool is_blocked(double x, double y, How how) const;
    bool fits(double x, double y, double r, How how) const;
    bool is_in_view(const Body& from, const Body& to) const;
    bool is_low(const Body& who) const;              // on the dry floor of the channel. Only she can walk on below its bridge
    bool is_below(const Body& who) const { return is_low(who) && land.bridge_at(who.x, who.y) == kPassage; }
    bool is_apart(const Body& other) const;          // one of them is on the bridge and the other below
    int talk_with(const Person& person) const;       // the one that is next with somebody, or Talk::kNothing
    bool stool_place(Point& at) const;               // the empty one at the fire, beside Okka until she pushes it. False if there is none
    bool is_told(const Person& person) const;        // and whether all of theirs are over
    bool old_rests() const { return !old.empty() && old[0].state == Beast::kRests; }
    bool is_hunted() const;
    bool is_quiet() const;                           // on dry ground, with nothing awake near her and nothing going on
    Away::Place place_in_story() const;
    struct Made {
        const char *name, *text;
    };
    const Made* made(Skill skill) const;             // what the pieces on it make of a skill, or nullptr
    static const char* name_of(Skill skill);
    static const char* name_of(Piece piece);

    // --- For the tests ---------------------------------------------------------------------------------------------
    int kindle(double x, double y, double r, uint8_t tag);
    void throw_it(Skill kind);
    void place_ashes();
    void bring_all_water(double days = kLongAgo);  // or as much as comes in so many
    void sink_lake(int shores);  // so many are bare from now on, out of `kMostShores`
    void wake_old();
    void make_wolves();
    void lie_to(Beast& wolf);
    void sleep_until(double clock);
    enum Harm { kBlow, kBite, kGround };
    bool hurt_hero(int much, double x, double y, Harm kind = kBlow);
    void ripple(double x, double y, double r);
    Dice dice;
    Dice breezes{dice.seed()};  // Her footsteps and sparks cannot change the weather.
    static double size_of(const Beast& beast) { return beast.kind == Beast::kOld ? 34 : 9; }
    static bool is_hard(const Beast& beast) { return beast.kind == Beast::kOld && beast.state != Beast::kStuck; }  // No blade gets in.

private:
    friend struct Bench;
    void new_game(Land place);
    Point last_view{-1, -1};
    void tell(Event::Kind kind, double x, double y, double to_x = 0, double to_y = 0) { events.push_back({kind, x, y, to_x, to_y}); }

    // wind.cpp, fire.cpp
    void plan_wind();
    void step_wind(double dt);
    double local_wind(double x, double y, Point& direction, bool low = false, bool steady = false) const;
    double step_cover(double x, double y, bool low = false) const;
    double lee(double x, double y, double c, double s, bool low = false) const;
    bool stops_scent(double x, double y, double to_x, double to_y) const;
    void step_weather(double dt);
    void step_scent(double dt);
    bool ignite(int cell, uint8_t given = 0, bool warn = false);
    void fly_ember(Point from, Point to, double radius, uint8_t given);
    void step_embers(double dt);
    void burn_out(int cell);
    void step_fire(double dt);
    bool nearest_fire(double x, double y, double r, Point& at) const;
    void grow(Growth::Kind kind, double x, double y, double r, double t);
    void step_growth(double dt);
    void step_leaves(double dt);

    // moving.cpp
    Routes routes;
    bool go(Body& body, double across, double down, double r, How how);
    void set_free(double& x, double& y, double r, How how) const;
    double walk_to(Body& body, double x, double y, double speed, double dt, How how = kOnFoot, double r = 6);
    void hear(double x, double y, double r, bool knock = false, double cover = 0) {
        heard.push_back({x, y, r * (1 - 0.55 * std::max(rain, cover)), knock, land.is_low(hero.low, x, y)});
    }
    Point near_water(double x, double y, double deep = 0.3, double reach = 340) const;  // the same place if there is none

    // hero.cpp, skills.cpp
    bool walk_hero(double dx, double dy);
    void step_hero(double dt, const Input& input);
    void step_roll(double dt);
    void shove_back(Point step);
    void fall_in();
    void come_back();
    Leaf* leaf_below_hero();
    template <typename Act>
    void each_foe(Act&& act) {
        for (std::vector<Beast>* const all : {&wolves, &sleepers, &old}) {
            for (Beast& one : *all) if (one.hp > 0 && !one.under) act(one);
        }
    }
    void sweep_it();
    void step_blade(double dt);
    void step_gusts(double dt);
    void step_shots(double dt);
    void land_it(const Shot& shot);
    void step_sparks(double dt);
    void roll_it();

    // camp.cpp, wolves.cpp, sleepers.cpp
    void push(Beast& beast, double dt, How how, double r);
    void strike(Beast& beast, int much, double from_x, double from_y, double hard, bool blade = false);
    bool bite(Beast& beast);
    void hold_in_thorns(Beast& beast);
    void call_pack(const Beast& caller, bool hit);
    void answer_hit(Beast& wolf);
    bool too_far(Beast& wolf, double home, double dt);
    void hunt(Beast& wolf, Beast::Why why);
    bool sense(Beast& wolf, double dt);
    bool is_over(const Beast& wolf) const;
    std::vector<Noise> heard_by(const Beast& wolf) const;
    bool listen_down(Beast& wolf, double dt);
    Point shore(int k) const;
    void at_lake(Beast& wolf, double dt);
    void pack_day(Beast& wolf, double dt, bool silent = false);
    void step_wolves(double dt);
    void take_post(Beast& wolf);
    void step_bowl(double dt);
    void leave_mud();
    void pace_bank(Beast& wolf, double ahead, double dt);
    void make_room();
    void step_wolf(Beast& wolf, double dt);
    void raise_pack();
    void rise(Beast& w);
    void begin_morning();
    void make_sleepers();
    bool feel(Beast& beast, double ears);
    void step_sleepers(double dt);
    void step_old(double dt);
    void lie_down(Beast& beast);

    void step_away(double dt, const Input& input);  // away.cpp

    // tale.cpp, home.cpp, people.cpp
    void say(int who, const std::string& text);
    void remark(const std::string& text, bool once = false);
    void show_hint(Skill skill) { hint = static_cast<int8_t>(skill); hint_t = 0; }
    void first_signs();
    void fade(const std::string& text, Cut::Then then);
    void step_cut(double dt);
    void do_then(Cut::Then then, double until);
    bool is_swept();
    void step_home(double dt);
    void step_evening(double dt);
    void step_beside(double dt);
    void step_indoors(double dt);
    void go_in(Person& her, double dt);
    void knock();
    void step_people(double dt);
    bool wash(Person& one, double dt);
    bool lesson(double dt);
    Point way_round(const Person& one, const Point& seat) const;
    void speak_with(Person& person);

    // talks.cpp
    void begin_talk(int which, int who);
    void begin_step();
    void end_step();
    bool is_away() const;
    int who_does(const Talk::Step& step) const;  // one of the people, or -1 for Taper
    bool step_talk(double dt, bool use);
    void walk_round();

    void let_water_come();
    void pass_days(double days);
    void step_water(double dt);
    Near reach() const;
    void do_near(const Near& what);
    void sit_down(const Place& place);
    void open_panel(Panel::Kind kind, Piece piece, Place::Kind place);
    void step_panel(const Input& input);
    void begin_until(double until);
};

}  // namespace reclaim
