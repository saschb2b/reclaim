// The things of her yard and of her table, each worn by whoever used it (game/rules/yard.h says where they are and how they change)
#pragma once

#include "game/look/things.h"
#include "game/look/tones.h"
#include "game/rules/yard.h"

namespace reclaim {

void add_gate(double open, Corners& to);                          // from 0, shut, to 1
void add_field_wall(const Thing& wall, Corners& to);              // one of the two low walls beside it
void add_wood_pile(bool autumn, Corners& to);
// Both stand where the room has its zero, on a place that is so high: `high` is that of the table top or of the sill.
void add_tea(const Tea& tea, bool autumn, double high, beyond::Modeller& to);
void add_ash_jar(const beyond::Vector& at, bool is_tied, beyond::Modeller& to);  // tied with a strip of her wrap
void add_ember_pot(const beyond::Vector& at, bool glows, beyond::Modeller& to);      // small, with holes in its lid
void add_long_knife(const beyond::Vector& at, bool is_there, beyond::Modeller& to);  // and its hook

// Feet, chips of wood and the foot of the gate have worn the ground of the yard: what colour it has there.
Tone worn_yard(double x, double y, const Tone& ground);

}  // namespace reclaim
