// Whoever lives here is made of the ground of their land. So a blow knocks some of that out of them: dry crumbs and dust, or wet lumps after the rain.
#include <algorithm>
#include <cmath>

#include "game/look/deeds.h"

namespace reclaim {

using namespace beyond;

namespace {

constexpr Colour kDry{0.47f, 0.38f, 0.27f}, kMud{0.23f, 0.155f, 0.10f};
constexpr double kSoaked = 0.35;  // From so much rain on it holds together.

float as_float(double value) { return static_cast<float>(value); }

}  // namespace

// `much` is how hard it was, up to 1. Something that glances off only knocks dust out.
void Deeds::crumble(const Rules& state, const Event& event, double much, Fx& fx) {
    const bool is_wet = state.wet > kSoaked || state.depth_at(event.x, event.y) > 0.02, is_dull = event.kind == Event::kDull;
    // It flies on the way that the blow went. What hits her comes from anywhere.
    double across = 0, down = 0;
    for (const std::vector<Beast>* const all : {&state.wolves, &state.sleepers}) {
        for (const Beast& beast : *all) {
            const double push = length(beast.push_x, beast.push_y);
            if (event.kind == Event::kHit && push > 1 && length(beast.x - event.x, beast.y - event.y) < 2) across = beast.push_x / push, down = beast.push_y / push;
        }
    }
    Particle from = fx.at(event.x, event.y, 7, 6);
    const Colour colour = is_wet ? kMud : kDry;
    for (int i = fx.many(as_float((is_wet ? 17 : 26) * much)); i > 0; i--) {
        Particle piece = from;
        const float way = fx.between(0, as_float(kTau)), fast = fx.between(0.25f, 1.0f);
        piece.x += std::cos(way) * 3, piece.y += std::sin(way) * 2, piece.z += fx.around(0, 4);
        piece.across = std::cos(way) * fast * 0.8f + as_float(across) * fx.between(0.3f, 1.7f);
        piece.down = std::sin(way) * fast * 0.6f + as_float(down) * fx.between(0.3f, 1.5f);
        piece.up = fx.between(0.6f, is_wet ? 1.7f : 2.2f);
        piece.weight = is_wet ? 0.22f : 0.17f, piece.bounce = is_wet ? 0.0f : 0.36f;  // Mud stays where it falls.
        piece.size = is_wet ? fx.between(0.9f, 2.7f) : fx.between(0.5f, 2.1f);
        piece.shape = piece.size > 0.6f ? Particle::kStone : Particle::kGrain;
        piece.seed = static_cast<uint8_t>(fx.between(0, 63)), piece.turn = way, piece.spin = fx.around(0, is_wet ? 0.15f : 0.35f);
        piece.life = static_cast<int>(fx.between(50, 95)), piece.fades = 0.25f;
        piece.shades = piece.size > 0.8f ? 0.42f : 0;
        piece.colour = piece.last = colour * fx.between(0.7f, 1.2f);
        if (is_dull) piece.size *= 0.5f, piece.shape = Particle::kGrain;
        fx.add(piece);
    }
    if (is_wet) return;
    from.z -= 3;
    fx.stir_up(from, static_cast<int>(3 + 5 * much), as_float(7 + 6 * much), 3.0f, as_float(0.36 + 0.3 * much));
}

}  // namespace reclaim
