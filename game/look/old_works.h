// What the people of the heath once built for the water: a channel of stone that sinks into the ground and comes up again, and a small bridge where the way goes
// over it. Where it runs and how deep it is there today, the land knows (rules/channel.h). Here it gets its stones.
#pragma once

#include <functional>

#include "game/rules/land.h"
#include "view/ground.h"
#include "view/prop_builder.h"

namespace reclaim {

class OldWorks {
public:
    explicit OldWorks(const Land& land);
    static constexpr double kFloor = 24, kKerb = 9, kFallen = 4;  // kFallen: half as wide as a stone that has fallen into it

    // Where a place lies beside it: how far along, in pixels, and how far across. Below 0 that is the northern side, which one sees from the south.
    struct Beside {
        double along = 0, across = 1e6, half = 24, deep = 0;
        double out() const { return std::fabs(across) - half; }  // below 0: in it
    };
    Beside beside(double x, double y) const;
    static double deck_order(const Land& land);  // The road of its bridge is drawn right after what stands at this y. -1: there is none
    double bridge_begins() const { return bridge_from_; }
    double bridge_ends() const { return bridge_to_; }
    bool is_there() const { return !line_.empty(); }
    double water_in(double x, double y) const;  // how far inside the water a place lies when it runs there again
    bool is_stone(double x, double y) const;    // where nothing grows, because one of its stones lies there
    // The gaps between the stones of its edge, and places at their foot
    struct Joint {
        Point at;
        bool is_foot;
    };
    std::vector<Joint> joints() const;
    // Its slabs, as stones of the ground: the floor of the channel, the strip of paving beside it, and what lies on the bridge
    void pave(beyond::GroundPlan& plan, const std::function<double(double, double)>& grown) const;
    void build(beyond::PropBuilder& builder, const beyond::Rectangle& area, bool fine) const;

    // How close a place is to a stone that has fallen into it: 0 at the stone, and how far on the side where the wind comes from, from 0 to 1
    struct Near {
        double far = 99, windy = 0;
    };
    Near near_fallen(double x, double y) const;

private:
    struct Place {
        Point at, way;
        double half, deep;
        bool is_bridge;
    };
    Place place(double along) const;
    struct Kerb {  // a stone of its edge, or one that has fallen into it
        Point at, way;
        double half, high, own;  // half as long as it is
        int side;
    };
    const Land& land_;
    const std::vector<Channel::Section>& line_;
    double bridge_from_ = -1, bridge_to_ = -1;  // along it
    std::vector<Kerb> kerbs_, fallen_;
    std::vector<double> begins_;  // of each part, and at last the end
};

}  // namespace reclaim
