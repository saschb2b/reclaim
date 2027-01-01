// The fifth digs in the last mud. The sixth can still be led away by a stone.
#include "game/rules/rules.h"

namespace reclaim {

namespace {
constexpr double kWatch = 18, kBetween = 1.2, kLook = 1.1;

Beast* hill(std::vector<Beast>& wolves, int k) {
    for (Beast& w : wolves) if (w.k == k) return &w;
    return nullptr;
}

bool settled(const Beast& w) {
    return (w.state == Beast::kRest || w.state == Beast::kGuard) && length(w.x - w.post.x, w.y - w.post.y) < 6;
}
}  // namespace

// The road pair has its own places on either side of the hollow.
void Rules::take_post(Beast& w) {
    const Point mud = land.pack.out.back();
    w.post = {mud.x + (w.k == kDigger ? -9 : 18), mud.y + (w.k == kDigger ? 0 : -14)};
    w.state = Beast::kGuard, w.trip = Beast::kRange, w.next = 0, w.drinks = false, w.t = 0;
}

void Rules::step_bowl(double dt) {
    if (!bowl.waits() || awake || dead > 0) return;
    Beast* const digs = hill(wolves, kDigger);
    Beast* const late = hill(wolves, kSnorer);
    if (!digs || !late) return;
    if (digs->under) {
        if (late->under) {
            bowl.state = Bowl::kSaved;
            return;
        }
        if (!bowl.holds(*late)) return;
        // The stone holds its ear a little longer. Then it comes back to where the other fell.
        if (late->state == Beast::kAlert && late->ear.drawn && late->sign == Beast::kHeard) return;
        if (length(late->x - digs->x, late->y - digs->y) > 42) {
            late->post = {digs->x, digs->y};
            if (late->state != Beast::kReturn) late->state = Beast::kReturn, late->t = 0;
            return;
        }
        if (bowl.state != Bowl::kLooking) {
            bowl.state = Bowl::kLooking, bowl.seconds = 0;
            late->state = Beast::kRest, late->ear = {}, late->suspects = late->t = 0;
        }
        bowl.seconds += dt;
        const Point at = bowl.seconds < kLook / 2 ? Point{digs->x, digs->y} : Point{hero.x, hero.y};
        late->dir += turn(late->dir, std::atan2(at.y - late->y, at.x - late->x)) * std::min(1.0, dt * 10);
        if (bowl.seconds >= kLook) {
            bowl.state = Bowl::kSaved;
            late->state = Beast::kFlee, late->from = {digs->x, digs->y}, late->t = 0;
            late->post = land.pack.rounds[kSnorer / 2].front();
        }
        return;
    }
    const Point mud = land.pack.out.back();
    if (!bowl.holds(*digs) || !settled(*digs) || late->hunts()) return;
    if (bowl.seconds < kWatch - 1 && std::fmod(digs->t, 2.8) < dt) tell(Event::kScrape, digs->x - 12, digs->y);
    if (length(hero.x - mud.x, hero.y - mud.y) > 150) return;
    if (!late->under && !bowl.holds(*late)) return;
    bowl.seconds += dt;
    if (bowl.seconds < kWatch + bowl.laps * kBetween) return;
    tell(Event::kLap, mud.x, mud.y);
    if (++bowl.laps == 3) bowl.state = Bowl::kHalf;
}

// The time behind the dark. They are already up the road when she opens her eyes.
void Rules::leave_mud() {
    if (!bowl.waits() || awake) return;
    Beast* const digs = hill(wolves, kDigger);
    if (!digs || digs->under || !bowl.holds(*digs)) return;
    const Point mud = land.pack.out.back();
    if (length(hero.x - mud.x, hero.y - mud.y) > 240) return;
    for (const Place& place : places) if (place.kind == Place::kAtFire) rest = place.seat;
    for (Beast& w : wolves) if (bowl.holds(w) && !w.under) {
        const Point at = land.pack.rounds[w.k / 2][w.k == kDigger ? 0 : 1];
        w.post = at, w.x = at.x, w.y = at.y;
        w.next = w.k == kDigger ? 1 : 2;
        w.state = Beast::kGuard, w.ear = {}, w.suspects = w.t = w.follow_until = 0, w.has_aim = false;
    }
    bowl.state = Bowl::kHalf, bowl.laps = 3;
}

}  // namespace reclaim
