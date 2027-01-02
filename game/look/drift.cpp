#include "game/look/drift.h"

#include <algorithm>
#include <cmath>

#include "view/paint_box.h"
#include "view/solids.h"

namespace reclaim {

using namespace beyond;

namespace {

using Box = PaintBox;

// Where it lies, seen from its thing: `across` goes from the boulder to the east end.
struct Lies {
    double r, far, own, look;

    explicit Lies(const Thing& thing) : r(thing.r), far(thing.r * (2.3 + 1.1 * thing.look)), own(thing.x + thing.y), look(thing.look) {}
    double middle(double across) const { return r * 0.20 * std::sin(across * 3 + look * 6) * across - r * 0.42; }
    double half(double across) const { return r * 0.56 * std::pow(std::max(1 - across, 0.0), 0.55); }
};

}  // namespace

void add_drift(const Thing& thing, double awake, Modeller& to, Modeller& rough) {
    const double left = 1 - awake;
    if (left < 0.02) return;
    const Lies lies(thing);
    const double r = lies.r, own = lies.own, high = r * 0.36 * left;
    // One smooth ridge that runs out flat on all sides. What is ragged about its edge is on the ground around it.
    const auto at = [&](double across, double down) {
        // Its crest lies a little to the south, and it is as steep behind that as sand can be.
        const double side = down * 2 - 1, over = side < 0.25 ? smooth(-1, 0.25, side) : 1 - smooth(0.25, 1, side);
        return Vector{lies.far * across, lies.middle(across) + side * lies.half(across), high * std::pow(1 - across, 1.5) * over * (0.80 + 0.40 * noise(across * 3 + own, 5, 708))};
    };
    // It has the colour that sand_of() gives to the ground around it (land_model.cpp).
    to.surface(to.is_fine() ? 18 : 10, 8, painted(Box::kBlownSand, Matter::kSand, 0.90, 0.95), at);
    // Grass that it has covered comes up through it again, most where the sand is thin.
    const Box::Colour dry[] = {Box::kThatch, Box::kThatchOld, Box::kStraw};
    for (int tuft = 0; tuft < 4 + static_cast<int>(r / 2.5); tuft++) {
        const double across = 0.12 + 0.84 * hash(own, tuft, 709), down = hash(own, tuft, 710);
        const Vector foot = at(across, down);
        for (int i = 0; i < 2 + static_cast<int>(3 * hash(own, tuft, 711)); i++) {
            const double one = hash(own + i, tuft, 712), lean = 4.4 * (one - 0.35), tall = (4.0 + 4.4 * hash(own + i, tuft, 713)) * (0.6 + 0.4 * across), aside = 1.5 * (hash(own + i, tuft, 714) - 0.5);
            rough.rod({{{foot.x + aside, foot.y, foot.z - 0.4}, 0.42}, {{foot.x + aside + lean, foot.y + 0.4, foot.z + tall}, 0.05}}, painted(dry[static_cast<int>(3 * one)], Matter::kGrass, 0.78 + 0.25 * one, 0.6));
        }
    }
}

double sand_of(const Thing& drift, double x, double y) {
    const Lies lies(drift);
    const double across = (x - drift.x) / lies.far, r = lies.r;
    if (across < -0.6 || across > 1.7 || std::fabs(y - drift.y) > 2.2 * r) return 0;
    // Broad tongues along the wind, and in them single grains that lie further out than the others
    const double rag = noise(x / 15, y / 5, 715) - 0.5, grains = noise(x / 2.6, y / 2.1, 716) - 0.5;
    const double out = (std::fabs(y - drift.y - lies.middle(clamp(across, 0, 1))) - lies.half(clamp(across, 0, 0.9))) / r + 0.7 * rag + 0.35 * grains;
    const double beside = smooth(0.70, 0.05, out), ends = smooth(1.55, 0.75, across + 0.55 * rag + 0.2 * grains) * smooth(-0.5, 0.05, across + 0.2 * rag);
    return beside * ends;
}

}  // namespace reclaim
