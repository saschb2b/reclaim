// Leaves that lie on the ground until a blade or the wind lifts them. They fly, turn over, come down somewhere else and lie there, and one can sweep them once more.
//
// The rules know a few heaps on the path (State::swept) and when the blade has met one. How each leaf goes from there is only to be looked at.
#pragma once

#include <cstdint>
#include <vector>

#include "game/rules/rules.h"
#include "view/chance.h"
#include "view/loose_bodies.h"
#include "view/turn.h"
#include "view/vector.h"

namespace reclaim {

class Blown {
public:
    void clear() { all_.clear(), heaps_ = 0; }
    void step(const Rules& state, double seconds);
    // A stroke of a blade that reaches so far, from a place towards `dir`. It meets one after the other, as it goes round.
    void sweep(double x, double y, double dir, double reach);
    void push(double x, double y, double r, double across, double down);  // air that goes by
    void build(const Rules& state, beyond::LooseBodies& to, double (*floor)(const void* self, double x, double y), const void* self) const;
    void walk(const Rules& state, double seconds);  // Feet go through them, too.
    size_t count() const { return all_.size(); }

private:
    struct One {
        beyond::Vector at, goes;       // over the floor
        beyond::Turn turn;
        beyond::Vector spins;          // around which way, and how fast
        double size = 2, look = 0;
        double sinks = 1;              // how fast it falls, beside others
        double waits = -1;             // seconds until the blade meets it. Below 0: it does not
        beyond::Vector blow;           // that it gets then
        int heap = -1;                 // The rules still have it on the path.
        double lies = 0;               // so long it has lain there
        double fades = 0;              // It has come to rest where nobody would look for it.
        bool rests = true;
    };
    void heap_up(const Rules& state);
    void strew(const Rules& state);                 // a few that lie about
    void bring(const Rules& state, double seconds);  // and what the wind brings
    void lift(One& one, const beyond::Vector& blow);
    void fly(const Rules& state, One& one, double dt);

    std::vector<One> all_;
    size_t heaps_ = 0;
    double comes_ = 0;                 // seconds until the wind brings the next one
    beyond::Dice dice_;
};

}  // namespace reclaim
