// Adapted from Open Work Work, games/warcraft-3/game/units/g_ai.c (MIT).
// Copyright (c) 2024 corepunch
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.

#include "game/rules/rules.h"

namespace reclaim {

namespace {

constexpr double kEdge = 240, kLimit = 340;
constexpr double kCall = 150, kHelp = 105;

void chase(Beast& w, Point mark) {
    if (w.state == Beast::kSleep) w.rising = 0.9;
    w.state = Beast::kChase;
    w.has_aim = true, w.aim = mark, w.suspects = 1;
    w.t = w.lost = w.outside = 0;
}

}  // namespace

// One call, never a chain. A howl reaches the camp. A blow calls only those still close enough to help.
void Rules::call_pack(const Beast& caller, bool hit) {
    if (awake && caller.trip != Beast::kRange) return;
    for (Beast& w : wolves) {
        if (awake && w.trip != Beast::kRange) continue;
        if (&w == &caller || w.hp <= 0 || w.under || (w.state == Beast::kRest && w.rising > 0)) continue;
        if (w.state != Beast::kRest && w.state != Beast::kGuard && w.state != Beast::kSleep && w.state != Beast::kAlert) continue;
        if (hit && caller.k == kDigger && bowl.holds(caller) && w.k == kSnorer && w.ear.follows) continue;
        if (!hit && (w.trip == Beast::kOut || w.trip == Beast::kIn)) continue;
        if (length(w.x - caller.x, w.y - caller.y) > (hit ? kHelp : kCall)) continue;
        chase(w, caller.aim);
    }
}

void Rules::hunt(Beast& w, Beast::Why why) {
    if (std::none_of(wolves.begin(), wolves.end(), [](const Beast& one) { return one.hunts(); })) {
        (why == Beast::kSmelled ? notes.smelled : why == Beast::kSeen ? notes.seen : notes.heard)++;
        tell(Event::kHowl, w.x, w.y);
    }
    chase(w, w.aim);
    call_pack(w, false);
}

// On the way home, only a blow inside the camp's reach can start another fight.
void Rules::answer_hit(Beast& w) {
    if (w.state == Beast::kReturn && (length(w.x - w.post.x, w.y - w.post.y) > kLimit ||
                                     length(hero.x - w.post.x, hero.y - w.post.y) > kLimit)) return;
    w.has_aim = true, w.aim = {hero.x, hero.y}, w.outside = 0;
    if (awake && w.trip == Beast::kShore) w.drinks = false;
    call_pack(w, true);
    if (w.hp > 0 && (!w.hunts() || w.state == Beast::kListen || w.state == Beast::kBank)) chase(w, w.aim);
}

bool Rules::too_far(Beast& w, double home, double dt) {
    w.outside = home > kEdge ? w.outside + dt : 0;
    return home > kLimit || w.outside >= 3;
}

}  // namespace reclaim
