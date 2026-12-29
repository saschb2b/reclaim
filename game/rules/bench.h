// Asleep. A yard of its own for trying the four rounds before the story uses them.
#pragma once

#include "game/rules/rules.h"

namespace reclaim {

// Whoever creeps moves while nobody looks. A long look makes a single print.
struct Creep {
    double phase = 0, frozen = 0;  // 0 is left contact, 0.5 right contact. Seconds since the turn.
    bool watched = false;
    bool step(Body& who, Point to, double pace, bool seen, double dt);
};

struct Bench {
    enum Round { kSix, kTwelve, kGrown, kSwapped, kDone } round = kSix;
    enum Caught { kClear, kJam, kFeet } caught = kClear;
    // Gran sits on the front edge of the bench, facing the trough.
    static constexpr Point kBench{352, 224}, kSeat{348, 224}, kGate{520, 224}, kWood{328, 272};
    struct Print {
        double when;
        Point foot;
        bool left;
    };
    Rules game;
    Body gran;
    Ear ear;
    Creep creep;
    std::vector<Print> prints;
    Line way;  // After a catch she runs back in her own steps.
    double scent = 0, elapsed = 0, back = 0, stood = 0, line_left = 0;
    int catches = 0;
    bool cup = true, noticed = false, looked = false, peeking = false;
    bool goat = false, broom = false, woodpile = false;
    std::string line;

    explicit Bench(int seed = 7) : game(seed) { begin(kSix); }
    void begin(Round next);
    void step(Input input);
    bool near() const {
        return game.hero.x > kBench.x - 8 && length(kSeat.x - game.hero.x, kSeat.y - game.hero.y) <= 30;
    }

private:
    void say(const char* words);
    void catch_her(Caught how);
    void record(Point at);
    void swap(const Input& input);
};

}  // namespace reclaim
