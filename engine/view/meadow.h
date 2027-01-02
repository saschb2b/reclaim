// The green fields: blades everywhere on grass, high where nobody walks and low in the open, and what else grows and lies among them:
// clover, flowers, ferns and mushrooms at the foot of trees, leaves that have fallen. On bare ground there are only a few of them, with dry
// grass, moss and small stones. planter.h plants them, and meadow_builder.h says where.
//
// Everything is made of cards, and a card's four corners all lie at its root: the shader (meadow_shaders.h) unfolds and bends them, and its
// pixels cut out what they show. Plain data in and out, so it can be tested by itself.
#pragma once

#include <functional>
#include <cstdint>
#include <vector>

#include "draw/graphics.h"
#include "view/props.h"

namespace beyond {

struct MeadowCard {
    enum Kind : uint8_t { kBlades, kPetals, kClover, kFrond, kMushroom, kLying, kStump, kStraw };  // the last has the shape of the first
    enum Bloom { kEveryDay = 1, kPoppy, kCornflower, kPrimrose };  // what blooms, as the count of petals. The last three have their season (season_meadow.h)
    // What lies there, as the count of the card. The last two grow close to the ground: a few broad leaves around one point, and a mat of small round ones.
    enum Fallen { kLeaf = 1, kTwig, kGreenLeaf, kPetal, kPebble, kMoss, kRosette, kMat };
    static constexpr double kRosyPetal = 0.5, kGoldenPetal = 0.8;  // from this hue on. The others are violet
    enum Moss : uint8_t { kFresh, kDeep, kSlime, kDry, kSea, kPale };  // the hue of moss is one of them (Planter::add_moss)
    static constexpr int kMossTones = 6;
    enum Frond { kFern = 1, kIvy, kStalks };  // the same of a frond. Ivy hangs down from its root, and loose stalks of straw lie on the ground
    enum Cap { kBrown = 1, kRosy, kOrange, kYellow, kTeal };  // the same of a mushroom. All but the brown ones of the forest shine a little
    Kind kind = kBlades;
    double x = 0, y = 0, z = 0;  // its root
    double wide = 1, high = 4;   // half its width, and how long it is. Of petals: how large they are, and how long their stem is
    double lean = 0;             // how far aside its tip is without wind
    int count = 1;               // blades side by side, up to 8
    double number = 0;           // from 0 to 1: decides about its shape, and when it moves
    double hue = 0.5;            // from 0 for a blue and dark green to 1 for a yellow and light one
    double light = 1;            // from above
    bool mirrored = false;       // close to puddles, which show it

    static constexpr double kBelow = 7;  // so far south of its root a stump is, so that whoever steps on it comes after it
    static constexpr double kAroundPebble = 1.35;  // times the stone: what its card has room for, with its shade
    static constexpr double kWidest = 7.8, kHighest = 15.8, kFarthest = 7.9;
    static constexpr double kLongStalks = 1.5;  // So many times its `high` a card of kStalks is long, which is more than the others have room for.
    // Four of them. v is below 0, which nothing else that grows has: -1 - 2 * the picture that the lighter qualities show, and 1 less if it is mirrored.
    void add_to(std::vector<Corner>& corners) const;
};

struct Meadow {
    // On a land of our own a card can wait for the water: it comes with that, goes with it, or is gone already. `when` is from 0 to 1.6, and all four
    // corners of the card have it. For one that burns it says how much of it has, from 0 to 1.
    enum Growing { kAlways, kComes = 2, kLands, kGoes, kGone = 6, kPasses, kBurns };  // The front of the water lets fall the one and takes the other along.
    static float growing(Growing how, double when, bool mirrored) { return static_cast<float>(2 * how + (mirrored ? 0 : 1) + when / 4); }
    // The same for the lighter qualities, where v also says which picture a card shows. `v` is what MeadowCard::add_to has put there.
    static float growing(Growing how, double when, float v) { return static_cast<float>(static_cast<double>(v) - 128.0 * how - when / 4); }
    // To be taken from v of a card with a picture that grows on a rock. It finds its light by itself, because the picture of the floor has none there.
    static constexpr float kOnRock = 4096;
    // What a card says, in either of these ways, and the same card when it says something else
    static Growing growing_of(float v, float& when);
    static float changed(Growing how, double when, float v);
    enum Layer { kOnLower, kOnUpper, kOnWalls, kLayers };
    static constexpr double kRow = 2;  // pixels from one row to the next
    // Scenery so far south of somebody's feet is still drawn behind them (each_from_the_back). What grows there is not.
    static constexpr double kInFront = 4;
    double top = 0;                    // where the first of them begins in the room
    int rows = 0;
    std::vector<Corner> corners;       // of all cards, from north to south in each layer
    std::vector<uint32_t> starts;      // the first card of every row of one layer after the other, and at last the end

    // The cards of a layer whose roots lie north of `to` but not of `from`, both in the room.
    Props::Range between(Layer layer, double from, double to) const;
    Props::Range in_row(Layer layer, int row) const;
    // Takes out every card for which `is_gone(its first corner)`.
    void take_out(const std::function<bool(const Corner&)>& is_gone);
};

}  // namespace beyond
