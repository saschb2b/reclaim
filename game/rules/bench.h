// Asleep. A yard of its own for trying the four rounds before the story uses them.
#pragma once

#include "game/rules/rules.h"
#include "game/rules/yard_lines.h"

namespace reclaim {

// Whoever creeps moves while nobody looks. A long look makes a single print.
struct Creep {
    double phase = 0, frozen = 0;  // 0 is left contact, 0.5 right contact. Seconds since the turn.
    bool watched = false;
    bool step(Body& who, Point to, double pace, bool seen, double dt);
};

// The same walk leaves the same marks, however often they stopped.
struct WalkHome {
    static constexpr double kRadius = 20, kArm = 18;
    static constexpr double kBend = kHouse.hearth.x - (kHouse.bench.x + 18);
    static constexpr double kLength = kBend + kRadius * kPi;
    static constexpr int kSteps = 10;  // Gran sets the stride. Taper takes her right arm.
    static constexpr double kStride = kLength / kSteps;
    Point gran, taper, stick;
    double dir;
    static WalkHome at(double distance);
};

struct Bench {
    enum Round { kSix, kAgain, kTwelve, kGrown, kSwapped, kDone } round = kSix;
    enum Caught { kClear, kJam, kFeet } caught = kClear;
    static constexpr Point kSeat = kHouse.bench, kGate = Gate::kHarm, kClayGate{744, 266}, kWood{320, 304};
    static constexpr double kReach = 30;
    // From here her hand lies on Gran's shoulder, and nowhere else: docs/research/creeping.md. Nothing stands between it and kBeside.
    static constexpr Point kShoulder{kSeat.x + 5.6, kSeat.y + 5.2}, kBeside{kSeat.x + 16, kSeat.y + 8};
    using Print = State::Print;
    static constexpr Point kBroom{kWoodPile.x - 24, kWoodPile.y - 10}, kJar = Indoors::at(-58.4, -64.4), kCoals = Indoors::at(-16, -64), kKnife = Indoors::at(78, -34), kGap{402, 1152};
    Rules game;
    Body gran;
    Ear ear;
    Creep creep;
    std::vector<Print> prints;
    Line way;  // After a catch she runs back in her own steps.
    double scent = 0, elapsed = 0, back = 0, stood = 0, line_left = 0;
    int catches = 0, jams = 0;
    bool cup = true, noticed = false, looked = false, peeking = false;
    bool released = false, rustled = false, feet = false, idle = false, broom = false, woodpile = false, ran = false, soap = false;
    std::string line;
    int speaker = 0;

    explicit Bench(int seed = 7) : game(seed) { begin(kSix); }
    void begin(Round next);
    void open(State::Part part = State::kSix);
    void play(Input input);  // from Play to the end of Gran's turn
    bool chasing() const { return game.hat.wearer == State::Hat::kNobody; }
    bool hat_away() const { return round == kAgain && caught == kJam; }
    void step(Input input);
    bool near() const {
        return length(kSeat.x - game.hero.x, kSeat.y - game.hero.y) <= kReach;
    }

private:
    int held = 0;
    enum Stage {
        kToBasket, kBesideHouse, kBehindHouse,
        kCreeps, kCaught, kHorse, kOffer, kHandsOver, kPlays, kRuns, kCloses,
        kArrives, kSits, kPromise, kHelping, kGateAlone, kReturns, kInside
    } stage = kArrives;
    double since = 0;
    void enter(Stage next) { stage = next; since = 0; }
    void later(Input input);
    void leaves();
    void autumn(Input input);
    void at_cart();
    void river();
    void twelve(Input input);
    void grown(Input input);
    void last_round(Input input);
    void together(Input input);
    bool close_gate();
    void swapped(Input input);
    void next_part();
    void at_gate();
    double flying = 0;
    bool returning = false;
    enum Hand { kFree, kAround, kLast, kLies } hand = kFree;  // on the way to her shoulder
    double reaches = 0;  // seconds on that way
    void play_six(Input input);
    void reach_shoulder();
    void touch_her(const Input& input);
    void chase(Input input);
    void bring_hat(Input input);
    void round_house();
    void pass_bucket(Input& input);
    void pose();
    void say(Talk::Step words);
    void call(Talk::Step words) { game.say(game.who_does(words), words.text); }
    void listen(Input input) { Input reply; reply.act = input.act; game.step(1. / 60, reply); }
    void catch_her(Caught how);
    void record(Point at);
    void swap(const Input& input);
};

}  // namespace reclaim
