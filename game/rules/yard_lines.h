// The words of the opening. The calls go with a deed. Each reply in a conversation waits for Use.
#pragma once

#include "game/rules/state.h"

namespace reclaim::yard_lines {

using Step = Talk::Step;
constexpr Step gran(const char* words) { return {Step::kSays, Person::kHer, 0, words}; }
constexpr Step taper(const char* words) { return {Step::kSays, Talk::kTaper, 0, words}; }
constexpr Step harm(const char* words) { return {Step::kSays, Talk::kThem, 0, words}; }  // Taper's neighbour on the step

inline constexpr Step kWood = gran("Get off my wood!");
inline constexpr Step kGate = gran("Shut the gate!");
inline constexpr Step kSoap = gran("Soap. For him?");
inline constexpr Step kJamHat = gran("Jam! My hat!");
inline constexpr Step kRacket = gran("Ha! Jam!");
inline constexpr Step kBest = gran("Best of three.");

inline constexpr Step kButter[] = {gran("Butter."), harm("Every time.")};
inline constexpr Step kUncle[] = {harm("My uncle says it's just hills."), taper("Gran?"), gran("His uncle's an idiot."), taper("Did one snore or not?")};
inline constexpr Step kCup[] = {gran("How long have you been there?"), taper("Just got here."), gran("It was the ugly one anyway.")};
inline constexpr Step kMyTurn[] = {gran("My turn."), gran("No peeking.")};
inline constexpr Step kTree[] = {gran("I'm a tree.")};
inline constexpr Step kMoved[] = {taper("You moved."), gran("That was the wind.")};
inline constexpr Step kPant[] = {taper("Trees don't pant."), gran("Old ones do.")};
inline constexpr Step kShoulder[] = {gran("Got you."), taper("Doesn't count. I was asleep.")};

inline constexpr Step kAtGate[] = {taper("Butter."), harm("My mother sends it.")};

constexpr Step okka(const char* words) { return {Step::kSays, Talk::kThem, 0, words}; }
inline constexpr Step kDown{Step::kPutsDown, Talk::kTaper, 1, nullptr};
inline constexpr Step kKnock{Step::kKnocks, Talk::kThem, 2, nullptr};
inline constexpr Step kStool{Step::kPushes, Talk::kThem, 1, nullptr};
inline constexpr Step kAtFire[] = {okka("Where did you get that hat?"), taper("From my gran."), okka("She still has my goat."), kDown,
                                  taper("She's in here."), kKnock, okka("And the goat?"), taper("It ate the curtains."), okka("Good."), kStool};

inline constexpr Step kAround{Step::kWalksRound, Talk::kThem, 3, nullptr};
inline constexpr Step kNoBarn{Step::kLooksRound, Talk::kTaper, 1.4, nullptr};
inline constexpr Step kSpark{Step::kBeats, Talk::kThem, 1.2, nullptr};
inline constexpr Step kAtHat{Step::kLooksAtHat, Talk::kThem, 0.8, nullptr};

#include "morning.inc"

// Single replies in the bench study.
inline constexpr Step kTreeOnce = kTree[0];
inline constexpr Step kWind = kMoved[1];
inline constexpr Step kOld = kPant[1];
inline constexpr Step kCaught = kShoulder[0];
inline constexpr Step kAwake = kCup[0];
inline constexpr Step kWin = kGotYou[0];

}  // namespace reclaim::yard_lines
