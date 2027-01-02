// The pack's day. The land chooses the bends. Only reaching one counts, even when a fight breaks the line.
#include "game/rules/rules.h"

namespace reclaim {
namespace {

double distance(Point a, Point b) { return length(a.x - b.x, a.y - b.y); }

// They leave different beds. Space their arrivals on the road, and let the sixth make up time on the way.
double leave(const Land::PackWay& way, int k, Point first) {
    constexpr double kGap = 3, kLate = 8;
    const double lead = distance(way.beds.front(), first) / 60;
    const double own = distance(way.beds[static_cast<size_t>(k)], first);
    if (k != kSnorer) return k * kGap + lead - own / 60;
    double road = 0;
    for (int i = 1; i <= way.boards; i++) road += distance(i == 1 ? first : way.out[size_t(i - 1)], way.out[size_t(i)]);
    return (kSnorer - 1) * kGap + kLate + lead + road / 60 - (road + own) / 80;
}

}  // namespace

// Walk the missed bends in silence. Anybody still fighting on an old journey keeps that fight.
void Rules::place_pack() {
    passed = 0, quiet = 0;
    const double leaves_at = pack_leaves();
    if (clock < leaves_at || clock >= kDawn) return;
    const double until = clock, now = time, water = wake;
    constexpr double dt = 1.0 / 30;
    for (clock = leaves_at; clock < until; clock += dt / kDay) {
        time += dt;  // They look for a better way every now and then.
        if (awake && water < kLongAgo) wake = std::max(0., water - (until - clock));
        if (passed) quiet += dt;
        for (Beast& w : wolves) {
            if (w.under || (w.trip == Beast::kBed && w.state != Beast::kSleep)) continue;
            if (w.rising > 0) w.rising = std::max(0.0, w.rising - dt);
            else w.t += dt, pack_day(w, dt, true);
        }
    }
    clock = until, time = now, wake = water;
    for (Beast& w : wolves) w.follow_until = 0;
    if (!awake && passed == 6 && quiet >= 2.5) {
        for (Person& one : people) one.inside = true, one.walks = one.seat = false;
    }
}

void Rules::pack_day(Beast& w, double dt, bool silent) {
    const auto& way = land.pack;
    const double since = (clock - pack_leaves()) * kDay;
    const Point first = awake ? Point{1182, 348} : way.out.front();  // Clear of the new brook.
    if (awake) {
        // A journey saved on the old northern ridge still has its six standing there.
        if (w.trip == Beast::kBed && w.state != Beast::kSleep) {
            lie_to(w);
            w.state = Beast::kReturn, w.t = 0;
            return;
        }
        // They decide together before the walk. Water arriving after that belongs to tomorrow.
        if (w.trip == Beast::kBed) {
            if (since < 0 || since > dt + 1e-6 || depth_at(815, 725) < 0.05 || depth_at(900, 660) < 0.05) return;
            w.trip = Beast::kToLake;
        }
        if (w.trip == Beast::kShore || w.trip == Beast::kRange || (w.trip == Beast::kOut && w.next > way.boards + 1)) return at_lake(w, dt);
    }
    if (w.trip == Beast::kBed || w.trip == Beast::kToLake) {
        if (w.state != Beast::kSleep || since < 0 || clock >= kHomeward || since < leave(way, w.k, first)) return;
        w.rising = 1.5, w.trip = Beast::kOut, w.next = 0;
        w.state = Beast::kGuard, w.t = 0, w.suspects = 0, w.ear = {};
        return;
    }
    if (bowl.holds(w)) {
        w.state = Beast::kGuard;
        if (distance({w.x, w.y}, w.post) > 3) walk_to(w, w.post.x, w.post.y, 56, dt);
        else w.dir = w.k == kDigger ? 0 : kPi / 2;
        return;
    }
    if (!awake && w.trip != Beast::kIn && (clock < kSunset || clock >= kHomeward + (w.k == kSnorer ? 14 : w.k * 1.6) / kDay)) {
        w.trip = Beast::kIn, w.next = 0, w.drinks = false;
    }
    if (w.drinks) {
        if (w.t < (w.trip == Beast::kRange ? 1.5 : 3)) return;
        w.drinks = false;
        if (w.trip == Beast::kRange) w.next = (w.next + 1) % static_cast<int>(way.rounds[w.k / 2].size());
        else w.trip = Beast::kRange, w.next = 0;
    }
    w.state = Beast::kGuard;
    const bool out = w.trip == Beast::kOut;
    const Line& line = out ? way.out : w.trip == Beast::kIn ? way.home : way.rounds[w.k / 2];
    Point at = line[static_cast<size_t>(w.next)];
    if (out && !w.next) at = first;
    if (awake && w.next == way.boards + 1) at = {518, 842};
    // The first pair goes on over the north bank while the last two stay at the mud.
    if (bowl.tonight() && w.trip == Beast::kRange && w.k < 2) at.y -= 200;
    // If she stands on the boards they can still pass her on the other half.
    if (out && w.next == way.boards && length(hero.x - at.x, hero.y - at.y) < 16) {
        at.x += hero.x < at.x ? 17 : -17;
    }
    const Point before{w.x, w.y};
    const double far = walk_to(w, at.x, at.y, out && w.k != kSnorer ? 60 : 80, dt);
    w.post = {w.x, w.y};  // A blow here starts a local fight. Afterwards it comes back here.
    if (!awake && out && w.near < 85 && is_in_view(w, hero)) {
        w.dir += turn(w.dir, std::atan2(hero.y - w.y, hero.x - w.x)) * std::min(1.0, dt * 12);
    }
    if (out && w.boards > 0) {
        w.boards = std::max(0., w.boards - distance(before, w.post));
        if (!w.boards && !silent) {
            const Point there = way.out[size_t(way.boards)];
            tell(Event::kLeavesBoards, there.x, there.y);
            events.back().k = w.k;
        }
    }
    if (far > (out ? 3 : 12)) return;
    if (out && w.next == way.boards) {
        passed++, quiet = 0, w.boards = 46;
        if (!silent) {
            tell(Event::kPasses, at.x, at.y);
            events.back().k = w.k;
        }
    }
    if (w.trip == Beast::kRange && land.bridge_at(at.x, at.y) == kPassage) {  // It sniffs at the boards. Who is below hears it.
        w.state = Beast::kRest, w.drinks = true, w.t = 0;
        return;
    }
    if (++w.next < static_cast<int>(line.size())) return;
    w.next = 0;
    if (out && bowl.waits() && (w.k == kDigger || w.k == kSnorer)) {
        take_post(w);
    } else if (out) {
        w.state = Beast::kRest, w.drinks = true, w.t = 0;
    } else if (w.trip == Beast::kIn) {
        lie_to(w);
        w.state = Beast::kReturn, w.t = 0;
    }
}

}  // namespace reclaim
