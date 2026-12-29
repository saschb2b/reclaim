// Fire as one sees it, from one hand for all of its sizes. The rules burn cell by cell (fire.cpp). Here all cells that burn are one fire: it is high where the grass was
// high, and hottest where it goes, and behind that it sinks into red and into embers. It has one light, and one smoke that says where the wind goes.
#pragma once

#include <vector>

#include "game/rules/rules.h"
#include "view/own_effects.h"

namespace reclaim {

class Fires {
public:
    using Fx = beyond::OwnEffects;
    void step(const Rules& state, double seconds);
    void show(const Rules& state, Fx& fx) const;

    // The fire of a hearth, with its foot at a place. It `burns` from 1, when somebody has just fed it, to about 0.1: then only its embers glow, with a thread of smoke. `own` tells
    // it from others. Its lamp and what lies in that light are up to whoever has the hearth.
    static void hearth(const Rules& state, const beyond::Particle& foot, int own, double burns, Fx& fx);

    // One puff of the smoke of any fire, from its tip. They follow one another closely, so that they are one plume, and go with the wind of the rules. `much` is how thick
    // it is, `size` how wide where it begins, and `warm` how much of the light of the fire is in it, from 0 to 1.
    static void smoke(const Rules& state, const beyond::Particle& from, double size, double much, double warm, Fx& fx);

private:
    // What a cell of the land has of the fire. It comes and goes softly, while the rules only know yes and no.
    struct Cell {
        float much = 0, high = 0, hot = 0;
        float embers = 0;  // seconds that something glows there after it
        bool is_known = false;
    };
    float high_at(int column, int row, float& hot, float& whole) const;  // together with those around it
    static double before_her(const Rules& state, double x, double y, double high, double leans);
    bool is_near_front(const Rules& state, double x, double y) const;
    void show_sheets(const Rules& state, Fx& fx) const;
    void show_light(const Rules& state, Fx& fx) const;
    void show_air(const Rules& state, Fx& fx) const;

    std::vector<Cell> cells_;
    std::vector<int> there_;  // those of them that are not empty, from the north to the south
    int columns_ = 1;
};

}  // namespace reclaim
