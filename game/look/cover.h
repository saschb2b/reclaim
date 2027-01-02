// What covers each spot of the heath, and why. Earth, stones and plants all read this, so they agree with each other.
//
// The wind comes from the west. Before whatever stands in its way it washes the earth out, and behind it lays down a tail of sand that runs out into a point.
// Where the sand has come to rest a dark crust of moss closes over it, and only on that grow heather and grass: clipped on their windy side, high in the lee.
// Why it is so, and who has found that out, stands in docs/research/ground.md.
#pragma once

#include <vector>

#include "game/look/old_works.h"
#include "game/look/tones.h"
#include "game/rules/land.h"

namespace reclaim {

class Cover {
public:
    Cover(const Land& land, const OldWorks& works);

    struct Spot {                    // each from 0 to 1
        double there = 0;            // whether the ground is laid in this way here. The rest of the land is as it was
        double washed = 0, sand = 0, moss = 0, lichen = 0;
        double carpet = 0, high = 0; // what grows close together, and how high it stands
        double grass = 0;            // 0 for a carpet of heather, 1 for one of grass
        double trodden = 0;
        double damp = 0;
        double skins = 0, shade = 0;   // dry mud that has curled up, and how much of the light its walls take
        double inside = 0, deep = 0; // in the old channel, and how deep it is there in pixels
        double foot = 0;             // below an edge, where it is in the shade all day
        double root = 0;             // between the roots of a tree
        double wall = 0;             // in the shade at the foot of its far wall
        double drift = 0;            // what has come to lie against the stones of its edge and over them
    };
    Spot at(double x, double y) const;
    double raises(const Spot& spot) const { return 2.4 * spot.carpet * (0.4 + 0.6 * spot.high) + 1.5 * spot.sand + 0.5 * spot.moss - 1.1 * spot.washed + 3.6 * spot.drift; }  // the ground, in pixels

    // The colours of the ground there. `own` is a number of the slab that lies there, from 0 to 1, or less if there is none.
    bool is_stone(double x, double y) const;  // Nothing grows there, only in the joints and at the foot.
    void paint(double x, double y, double own, Tone& dry, Tone& awake) const;

    // Where a few high plants rise together out of a carpet
    struct Group {
        double x, y, wide, own;
    };
    const std::vector<Group>& groups() const { return groups_; }
    const OldWorks& works() const { return works_; }
    // Stones too heavy for the wind. Sand lies behind each of them, and before it the ground is bare.
    struct Loose {
        double x, y, r, own;
    };
    const std::vector<Loose>& loose() const { return loose_; }

private:
    struct Hold {                    // what holds up the wind: a clump, or a stone
        double x, y, wide, deep, own;
        bool grows;
    };
    struct Bank {                    // an edge of the ground, higher in the north: how it runs, and how high it is
        double x, y, half, slope, high;
    };
    void lay_bank(double x, double y, double rag, double fine, Spot& spot, double& kinds) const;
    double there_at(double x, double y) const;
    double trodden_at(double x, double y) const;

    const Land& land_;
    const OldWorks& works_;
    std::vector<Hold> holds_, stones_;
    std::vector<Loose> loose_;
    std::vector<Bank> banks_;
    std::vector<Group> groups_, roots_;
    std::vector<float> trodden_;     // for each cell
    static constexpr int kSquare = 16;            // pixels
    std::vector<std::vector<uint16_t>> near_;     // which of the holds reach into each square of the place
    void sort_holds();
    const std::vector<uint16_t>& holds_at(double x, double y) const;
};

}  // namespace reclaim
