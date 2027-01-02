// The small things that somebody's deeds bring into the land, built like all others (things.h): a leaf, a stone in the air, a hedge out of the ground, what floats
// on the lake. Each has its foot at a place of the land, and goes around its quads.
#pragma once

#include <vector>

#include "draw/graphics.h"
#include "game/rules/state.h"
#include "view/turn.h"
#include "view/vector.h"

namespace reclaim {

using Corners = std::vector<beyond::Corner>;

// One that a tree has lost. `look` from 0 to 1 says which colour it has and how it has curled.
void add_fallen(const beyond::Vector& at, const beyond::Turn& turn, double size, double look, bool autumn, Corners& to);
// Torn out of the ground: dark earth below with its roots, and what grew on it.
void add_sod(const beyond::Vector& at, const beyond::Turn& turn, double size, double look, bool green, Corners& to);
void add_clod(const beyond::Vector& at, const beyond::Turn& turn, double size, double look, Corners& to);  // a flat piece of dry earth
void add_pebble(const beyond::Vector& at, const beyond::Turn& turn, double size, double look, Corners& to);
void add_coal(const beyond::Vector& at, const beyond::Turn& turn, double size, Corners& to);  // that glows

// Plain for now, until the camp gets things of its own. Both stand with their foot there.
void add_jar(const beyond::Vector& at, Corners& to);    // with a lid, tied up in a strip of cloth
void add_stool(const beyond::Vector& at, Corners& to);  // three legs and a round seat

// What grows for some seconds. `there` is how much of it has come out of the ground, from 0 to 1.
void add_thorns(const Growth& one, double there, double z, Corners& to);
void add_lily(const Growth& one, double there, double z, Corners& to);
void add_raft(const Growth& one, double there, double wilts, double sunk, Corners& to);  // roots and round leaves on the water. `wilts`, `sunk`: RaftEnd in growing.h
void add_hedge(const Growth& one, double there, double z, Corners& to);  // of leaves and wood (view/plants.h)

// One of the lake that is large enough to stand on
void add_pad(const Leaf& leaf, double turned, Corners& to);

}  // namespace reclaim
