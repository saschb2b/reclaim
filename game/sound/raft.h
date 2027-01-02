// A raft of leaves that will go: the air that was under it comes up between the leaves, and then the water closes over it.
#pragma once

#include "game/sound/noise.h"

namespace reclaim {

constexpr int kBubbleKinds = 8, kGulpKinds = 2;
Wave raft_bubble(int k);
Wave raft_gulp(int k);
constexpr double kWindLeaves = 0.6, kWindTakes = 1.0;  // so much of the wind steps back while the raft goes, and the seconds that takes
constexpr double kGulpCloses = 0.40;  // seconds until the water meets over it

}  // namespace reclaim
