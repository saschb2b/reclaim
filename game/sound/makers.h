// How each thing makes its noise. docs/research/sound.md says where the numbers come from.
#pragma once

#include <functional>
#include <vector>

#include "game/sound/noise.h"

namespace reclaim {

// Every sound of the game, as the mixer counts them. What has several after it is never the same twice.
enum Sounding {
    kLeavesSoft, kLeavesHard,    // a crown, from a breath of wind and from a strong one
    kBladesSoft, kBladesHard,    // the same for a meadow
    kTwigs,                      // what hums without leaves
    kAir,                        // at the ear that stands in the wind
    kFlames, kGlow,              // of a fire: what flutters, and what hisses
    kFar,                        // woods beyond the hills, of which the air has left the low part
    kHardWind, kBehindHat,         // the night on the dry lake: its wind, and what is left of it behind a hat
    kCatches,                    // it takes hold
    kDeepLeft, kDeepRight,       // one breath of what lies under the step, for each ear
    kCracks, kCracksEnd = kCracks + 10,
    kEarthSteps = kCracksEnd, kEarthEnd = kEarthSteps + 6,
    kGrassSteps = kEarthEnd, kGrassEnd = kGrassSteps + 6,
    kLeafSteps = kGrassEnd, kLeafEnd = kLeafSteps + 8,  // what lies loose on either
    kSandSteps = kLeafEnd, kSandEnd = kSandSteps + 6,
    kStoneSteps = kSandEnd, kStoneEnd = kStoneSteps + 6,
    kWadeSteps = kStoneEnd, kWadeEnd = kWadeSteps + 6,
    kRuns = kWadeEnd, kRunsOfEach = 5,  // the same grounds when she runs: earth, grass, sand and stone
    kMisses = kRuns + 4 * kRunsOfEach, kMissEnd = kMisses + 5,  // what her blade does: through the air,
    kPeats = kMissEnd, kPeatEnd = kPeats + 8,                   // into a body of peat,
    kClinks = kPeatEnd, kClinkEnd = kClinks + 5,                // on stone,
    kLasts = kClinkEnd, kLastEnd = kLasts + 4,                  // and the blow after which it falls apart
    kStrawSteps = kLastEnd, kStrawEnd = kStrawSteps + 6,        // the loud grounds,
    kHeatherSteps = kStrawEnd, kHeatherEnd = kHeatherSteps + 6,
    kStrawRuns = kHeatherEnd, kHeatherRuns = kStrawRuns + kRunsOfEach,  // and when she runs over them
    kSnores = kHeatherRuns + kRunsOfEach, kSnoreEnd = kSnores + 4,                // one breath of somebody large who is asleep
    kHillSteps = kSnoreEnd, kHillEnd = kHillSteps + 7,           // a hill that walks,
    kHurries = kHillEnd, kHurriesEnd = kHurries + 7,            // the one that is late,
    kBoards = kHurriesEnd, kBoardsEnd = kBoards + 6,            // the front feet of each on the boards beside the camp,
    kOffBoards = kBoardsEnd, kOffBoardsEnd = kOffBoards + 6,    // and its hind feet
    kPlankSteps = kOffBoardsEnd, kPlankEnd = kPlankSteps + 6,   // she herself on them
    kPlankRuns = kPlankEnd,
    kGateOpens = kPlankRuns + kRunsOfEach, kGateShuts,          // the opening: her gate,
    kPours, kPoursEnd = kPours + 3,                             // tea, one cup after the other,
    kSugar = kPoursEnd, kCupDown, kCupBreaks,
    kSticks, kSticksEnd = kSticks + 4,                          // her stick,
    kGoats = kSticksEnd, kGoatsEnd = kGoats + 3,                // and a goat that nobody sees
    kCrustCracks = kGoatsEnd,                                   // the dry earth on the small one: it cracks,
    kCrustFalls, kCrustFallsEnd = kCrustFalls + 3,              // comes off in three pieces,
    kCrustShakes = kCrustFallsEnd,                              // and the rest is shaken off
    kFirstBreath,                                               // Then it breathes for the first time.
    kCrumbs, kCrumbsEnd = kCrumbs + 8,                          // what the wind pulls off a dry one,
    kCork = kCrumbsEnd, kSip, kLastDrops, kLastDropsEnd = kLastDrops + 3,  // and the last water in the bottle
    kPlover = kLastDropsEnd, kPloverEnd = kPlover + 15,         // what the small one says, each call three times
    kRaftBubbles = kPloverEnd, kRaftBubblesEnd = kRaftBubbles + 8,  // the air under a raft of leaves that will go,
    kRaftGulps = kRaftBubblesEnd, kRaftGulpsEnd = kRaftGulps + 2,   // and the water that closes over it
    kSoundings = kRaftGulpsEnd
};

Wave make_sound(int which);
const char* name_of_sound(int which);
constexpr bool is_loop(int which) { return which <= kBehindHat; }

// So many seconds until each loop begins again. No two share a factor: what sounds together now does not come together again for hours.
constexpr int kLoopSeconds[] = {11, 13, 9, 17, 19, 25, 16, 7, 23, 29, 31};

}  // namespace reclaim
