// Bodies that belong to no room and to nobody in the list of who stands there: a stone in the air, leaves on a path, a hedge that grows for some seconds.
// Whoever has some builds them from the simple shapes (modeller.h) or as plants (plants.h), at their place in the room, and hands them over with a picture
// (Scene::Contents::loose). They are drawn among the pieces of what has broken (broken_drawing.h), so each has its turn between all that stands there.
#pragma once

#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include "draw/graphics.h"

namespace beyond {

struct LooseBodies {
    struct Body {
        double x = 0, y = 0;             // where it is on the floor,
        double row = 0;                  // and where its turn is: whoever stands further to the south is before it
        bool lies = false;               // flat on the floor, under everybody's feet
        bool grows = false;              // made of leaves and wood, which the wind moves
        bool is_land = false;            // It belongs to the land and is as dark as that. All others are lighter in the dark, so that one finds them (OnThings).
        uint32_t first = 0, count = 0;   // quads
    };
    // Corners go around a quad. What has not changed since the last picture keeps its number, and is not sent again.
    struct Block {
        std::vector<Corner> corners;
        std::vector<Body> bodies;
        uint32_t version = 0;
        // Whoever has the version `before` needs only these quads to have the present one. Without any, all of it is new.
        struct Part {
            uint32_t first = 0, count = 0;
        };
        std::vector<Part> parts;
        uint32_t before = 0;
        void clear() { corners.clear(), bodies.clear(), parts.clear(), version++; }
        // Build it into this, and then say what it is.
        void add(Body body, size_t from) {
            body.first = static_cast<uint32_t>(from / 4), body.count = static_cast<uint32_t>((corners.size() - from) / 4);
            if (body.count) bodies.push_back(body);
        }
    };
    Block still, moving;                 // those that stay as they are for a while, and those that do not
    Block many;                          // and a great number of small ones, of which now and then one comes or goes (Block::parts)
    // The soft dark on the floor right below one, half as wide and deep as it is, and up to 1
    struct Shade {
        double x = 0, y = 0, wide = 1, deep = 1, dark = 0.5;
    };
    std::vector<Shade> shades;
    // Something rests here, and so far around it the grass of the meadow lies flat, away from it.
    struct Weight {
        double x = 0, y = 0, presses = 0;
    };
    std::vector<Weight> weights;
};

// The corners of whatever a Modeller has made go in rows. Here they go around each quad.
inline void go_around(std::vector<Corner>& corners, size_t from) {
    for (size_t at = from; at + 4 <= corners.size(); at += 4) std::swap(corners[at + 2], corners[at + 3]);
}

}  // namespace beyond
