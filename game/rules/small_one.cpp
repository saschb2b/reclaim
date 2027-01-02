#include "game/rules/small_one.h"

namespace reclaim {

namespace {

constexpr double kSize = 4;            // half as wide as the ground that it needs
constexpr double kPace = 128;          // faster than she walks, slower than she rolls
constexpr double kHurries = 165;       // while she is far ahead, since it has stood and looked
constexpr double kEarly = 7;           // so many seconds before the lull it feels that the wind will turn
constexpr double kLost = 150;          // From here on it comes through the ground.
constexpr double kOften = 90;          // seconds between two things that it shows
constexpr double kForgets = 60;         // seconds after which it tells of the same one again
constexpr double kGap = 45;             // seconds between two warnings, whoever they are
constexpr double kStays = 3.2;          // seconds that it is busy with it at least,
constexpr double kPatient = 15;         // and at most, if she stands there and looks elsewhere
constexpr double kTwoPictures = 512;
constexpr double kOutOfSight = 170;     // If she stands still so far away, she does not see it any more.
constexpr double kStrolls = 60;         // As fast as that she may still look around.
constexpr double kHighGrass = 0.7;      // Grass as high as that hides half of it.
constexpr double kLooks = 1.5;          // seconds that it looks for lower grass before it says something
constexpr double kSees = 85;           // how far it sees something that it likes
constexpr double kOneEvening = 400;     // seconds in which it gives to the jar only once
constexpr double kKeepsSome = 0.1;      // It never gives its last drop.
constexpr double kTired = 14;           // seconds that she stands still before it falls asleep
constexpr double kBeside = 26, kKneels = 1.2;  // Until Taper can kneel down, it gets its sip when she stands so near to the lump, and so long.
constexpr double kHolds = 8.5;            // so far from the middle of somebody whom it pulls by the grass
constexpr double kFeels = 230, kFeelsWet = 80;  // how far it feels others of this ground: the pack, and what lies in the mud

double far_from(const Body& one, Point at) { return length(at.x - one.x, at.y - one.y); }
double way_to(const Body& one, Point at) { return std::atan2(at.y - one.y, at.x - one.x); }
Point on(const Body& one, double a, double much) { return {one.x + std::cos(a) * much, one.y + std::sin(a) * much}; }

int number_of(const Beast& one) { return 100 * one.kind + one.k; }

// What it likes is of no use to anybody. Where the tale goes on it says nothing: not at the stone, not at the pod.
bool is_liked(const Thing& thing) {
    return thing.kind == Thing::kBones || thing.kind == Thing::kDrift || thing.kind == Thing::kCactus || thing.kind == Thing::kSign || thing.kind == Thing::kRock || thing.kind == Thing::kMill;
}

// What stands before somebody to the north of its foot: so far to both sides, and so far to the north. The eye looks down at 56 degrees (view/camera.h), so
// whatever is as high as three hides two.
struct Hides {
    double half, far;
};
Hides hides(const Thing& thing) {
    switch (thing.kind) {
    case Thing::kRock: return {1.25 * thing.r + 3, 1.7 * thing.r};
    case Thing::kCrag: return {1.35 * thing.r + 3, 3 * thing.r};
    case Thing::kTree: return {30 * thing.r, 84 * thing.r};
    case Thing::kHouse: return {thing.wide / 2 + 9, thing.deep + 38};
    case Thing::kMill: return {24, 40};
    case Thing::kThorn: return {24, 46};
    case Thing::kBush: return {thing.r + 4, 1.8 * thing.r};
    case Thing::kStone: case Thing::kPod: case Thing::kFire: return {17, 24};
    case Thing::kCactus: return {11, 24};
    case Thing::kSign: return {9, 16};
    default: return {0, 0};  // It lies flat, or its high side is to the north.
    }
}

}  // namespace

bool SmallOne::is_seen(const Land& land, double x, double y, double spare) {
    for (const Thing& thing : land.things) {
        const Hides much = hides(thing);
        if (much.far > 0 && thing.y > y - spare && thing.y - y < much.far + spare && std::fabs(thing.x - x) < much.half + spare) return false;
    }
    if (land.high.empty()) return true;
    const double here = land.height_at(x, y);
    for (double far = 4; far < 40; far += 4) if (land.height_at(x, y + far) - here > far * 1.48) return false;
    return true;
}

bool SmallOne::is_behind(const Hero& her, double x, double y) { return her.y > y && her.y - y < 34 && std::fabs(her.x - x) < 11; }

double SmallOne::grass_before(const Land& land, double x, double y) {
    double sum = 0;
    for (const double far : {5.0, 11.0}) {
        for (const double aside : {-4.0, 0.0, 4.0}) {
            const int cell = land.at(x + aside, y + far);
            if (cell >= 0) sum += static_cast<double>(std::max(land.grass[static_cast<size_t>(cell)], land.reed[static_cast<size_t>(cell)])) / 6;
        }
    }
    return sum;
}

void SmallOne::step(const Rules& game, double dt) {
    is_there = !game.is_home();
    if (!is_there || game.panel.open() || game.over) return;
    const Point her{game.hero.x, game.hero.y};
    const double went = length(her.x - her_.x, her.y - her_.y);
    const bool is_elsewhere = went > 40;  // She woke up somewhere, or has just come to this land.
    her_ = her;
    if (!is_elsewhere) her_pace_ += (went / dt - her_pace_) * std::min(1.0, dt * 8);
    if (does == kLies) return lie(game, dt);
    if (is_elsewhere) does = kSunk, t = 9, up = 0;
    t += dt, since_shown_ += dt, since_warned_ += dt, gave_ += dt, since_call += dt;
    choose(game, dt);
    if ((does == kTurns || does == kWarns) && t == 0) return;  // Stay in sight for the first beat.
    const Hero& h = game.hero;
    if (does == kSunk) {
        walks = false;
        up = std::max(0.0, up - dt / 0.35);
        return;
    }
    up = std::min(1.0, up + dt / 0.8);
    if (up < 0.7) return;
    if (was_sunk_) was_sunk_ = false, say(kFoundYou);
    if (does == kWakes) {
        constexpr double kRuns = 0.7, kIsOut = 4.2;  // the sip into its dent, and the earth off it
        water = std::max(water, kSip * std::min(t / kRuns, 1.0));
        // Until then it turns its face to her only so far that one still sees it from the south.
        constexpr double kSouth = kTau / 4, kAside = 0.65, kComes = 0.9;
        const double to = way_to(*this, her), shown = kSouth + std::clamp(turn(kSouth, to), -kAside, kAside);
        if (t > kIsOut) dir += turn(dir, to) * std::min(1.0, dt * 5);
        else if (t > kComes) dir += turn(dir, shown) * std::min(1.0, dt * 3);
        return;
    }

    // Whoever is in her way steps aside, whatever else there is to do.
    const bool is_busy = h.moves || h.roll > 0 || h.sweep > 0;
    const double ahead = (x - h.x) * std::cos(h.dir) + (y - h.y) * std::sin(h.dir), across = (y - h.y) * std::cos(h.dir) - (x - h.x) * std::sin(h.dir);
    if (is_busy && ahead > -3 && ahead < 40 && std::fabs(across) < 12) {
        const double off = h.dir + (across >= 0 ? 1 : -1) * kPi / 2;
        const Point aside = on(*this, off, 14), other = on(*this, off + kPi, 26);
        walk(game, game.fits(aside.x, aside.y, kSize, Rules::kOnFoot) ? aside : other, 150, true, dt);
        return;
    }
    if (does == kGives) return give(game, dt);
    if (does == kPulls) return pull(game, dt);
    if (does == kSleeps) {
        if (t >= well_at_) say(kIsWell), well_at_ = t + 40 + 30 * pauses_.roll();
        return;
    }
    if (does == kShows) {
        const double far = far_from(*this, at);
        if (there_ <= 0 && far > 5) return walk(game, at, 96, false, dt);
        if (there_ <= 0) say(kSeesIt);
        there_ += dt;
        walks = false;
        // It looks at the thing, once at her, and then it is busy with the thing again.
        looks_ = there_ > 0.7 && there_ < 1.6 ? way_to(*this, her) : way_to(*this, find_);
    } else if (does == kWarns && t < kStares) {  // First it stands up, stiff, and looks there. Then it runs.
        walks = false, looks_ = way_to(*this, at);
    } else {
        const Point spot = place(game);
        walk(game, round_her(h, spot), far_from(*this, her) > 50 ? kHurries : kPace, does == kWarns, dt);
        if (does == kWarns) looks_ = way_to(*this, at);
        else if (does == kTurns) looks_ = game.wind.to + kPi;  // Its face is to where the wind will come from.
        else if (h.still > 0 && h.still < 1.6) looks_ = way_to(*this, her);
        else if ((look_until_ -= dt) < 0) looks_ = dice_.roll() * kTau, look_until_ = 3 + 5 * dice_.roll();
    }
    if (!walks) dir += turn(dir, looks_) * std::min(1.0, dt * 8);
}

// All three are still until the hand pours. Never let lie() give them water for waiting.
void SmallOne::at_lake(const Rules& game, int which, double dt) {
    const auto& sip = game.sip;
    const bool drinks = sip.given() && sip.at == which;
    if (drinks && sip.phase == LastSip::kSeen && is_there && does != kLies && dt > 0) return step(game, dt);
    is_there = true, up = 1, walks = false;
    her_ = {game.hero.x, game.hero.y};
    x = LastSip::place(which), y = LastSip::middle.y;
    dir = std::atan2(LastSip::knees.y - y, LastSip::knees.x - x);
    const bool wakes = drinks && sip.phase != LastSip::kPour;
    does = wakes ? kWakes : kLies;
    t = wakes ? std::min(kWaking, sip.ticks / 60.) : 0;
    water = !drinks ? 0 : wakes ? kSip : kSip * clamp(double(sip.ticks - LastSip::stream) / LastSip::runs, 0, 1);
}

double SmallOne::blown(const Rules& game) const {
    if (game.sip.busy() && game.hero.sits) return 0;
    constexpr double kFar = 34, kHalf = 9, kSoft = 5;  // how far behind her it is calm, and how wide that is
    const double across = game.hero.x - x, down = game.hero.y - y, to = game.wind.a;
    const double before = -(across * std::cos(to) + down * std::sin(to)), aside = std::fabs(down * std::cos(to) - across * std::sin(to));
    const double calm = before > 0 ? (1 - smooth(0.6 * kFar, kFar, before)) * (1 - smooth(kHalf - kSoft, kHalf + kSoft, aside)) : 0;
    return game.gust(x, y) * (1 - 0.9 * calm);
}

void SmallOne::dry_out() {
    is_put_ = does != kSunk && up > 0 && her_.x > -1e3;
    water = 0, walks = false;
    go_on(kLies);
}

void SmallOne::drink() {
    if (does == kLies) go_on(kWakes);
    else water = 1;
}

// A lump hears nobody and goes nowhere.
void SmallOne::lie(const Rules& game, double dt) {
    if (!is_put_) {
        const Point spot = place(game);
        x = spot.x, y = spot.y, dir = 1.2, is_put_ = true;
    }
    t += dt, up = 1, walks = false;
    if (t > kKneels && game.hero.still > kKneels && !game.is_hunted() && far_from(*this, her_) < kBeside) drink();
}

// With its water it goes to the jar that stands on the ground, leans over it, and lets some run in.
void SmallOne::give(const Rules& game, double dt) {
    if (there_ <= 0 && far_from(*this, at) > 3) return walk(game, at, 70, true, dt);
    const double to = way_to(*this, find_);
    walks = false, dir += turn(dir, to) * std::min(1.0, dt * 10);
    if (there_ <= 0 && std::fabs(turn(dir, to)) > 0.15) return;
    constexpr double kBegins = 0.26 * kGiving, kEnds = 0.62 * kGiving;  // as the drops fall (chick.py)
    if (there_ > kBegins && there_ < kEnds) water = std::max(0.0, water - kGift * dt / (kEnds - kBegins));
    there_ += dt;
}

bool SmallOne::can_help(const Rules& game) const {
    return helps_ && helps_->is_there && helps_->does == kLies && far_from(*this, {helps_->x, helps_->y}) < kLost && far_from(*helps_, to_) > 2 * kHolds && far_from(game.hero, {helps_->x, helps_->y}) < kLost;
}

// It stands on the side to which it wants that one, with its back to there, and a little to the north, so that one sees its face. It moves that one, and then goes back by as much itself (chick.py).
void SmallOne::pull(const Rules& game, double dt) {
    constexpr double kAslant = 0.6;
    constexpr double kSlides = 0.30 * kPulling, kSlid = 0.52 * kPulling, kFollows = 0.74 * kPulling, kFollowed = 0.94 * kPulling;
    SmallOne& other = *helps_;
    const double away = way_to(other, to_), stands = away + clamp(turn(away, -kPi / 2), -kAslant, kAslant);
    at = on(other, stands, kHolds);
    if (there_ <= 0 && far_from(*this, at) > 2) return walk(game, at, 70, true, dt);
    walks = false, dir += turn(dir, stands + kPi) * std::min(1.0, dt * 10);
    if (there_ <= 0 && std::fabs(turn(dir, stands + kPi)) > 0.15) return;
    const double before = std::fmod(there_, kPulling), now = before + dt;
    const auto goes = [&](Body& one, double begins, double ends) {
        const double much = kPull * (smooth(begins, ends, now) - smooth(begins, ends, before));
        const Point next = on(one, away, much);
        if (much > 0 && game.fits(next.x, next.y, kSize, Rules::kOnFoot)) one.x = next.x, one.y = next.y;
    };
    if (before < kSlides && now >= kSlides) say(kHeaves);
    goes(other, kSlides, kSlid), goes(*this, kFollows, kFollowed);
    there_ += dt;
}

bool SmallOne::finds_jar(const Rules& game) {
    constexpr double kReach = 6.4, kNear = 90;
    if (!game.jar.is_down || gave_ < kOneEvening || water < kGift + kKeepsSome || far_from(*this, game.jar.at) > kNear) return false;
    // On the side that one sees, and not where the two sit who talk
    double least = 1e9;
    for (int i = 0; i < 16; i++) {
        const double a = i * kTau / 16;
        const Point spot{game.jar.at.x + std::cos(a) * kReach, game.jar.at.y + std::sin(a) * kReach};
        if (!game.fits(spot.x, spot.y, kSize, Rules::kOnFoot) || !is_seen(game.land, spot.x, spot.y)) continue;
        const double cost = far_from(*this, spot) + 14 * std::max(0.0, -std::sin(a)) + 20 * (far_from(game.hero, spot) < 10);
        if (cost < least) at = spot, least = cost;
    }
    find_ = game.jar.at, there_ = 0;
    return least < 1e9;
}

void SmallOne::arrive(const Rules& game) {
    const Point spot = place(game);
    x = spot.x, y = spot.y;
    dir = way_to(*this, {game.hero.x, game.hero.y});
    was_sunk_ = true;
    does = kKeeps, t = 0, up = 0, stuck_ = waits_ = follow_until = 0, walks = false;
}

bool Rules::is_hunted() const {
    const Point her{hero.x, hero.y};
    return std::any_of(wolves.begin(), wolves.end(), [&](const Beast& w) { return !w.under && w.hunts() && far_from(w, her) < 200; }) ||
           std::any_of(sleepers.begin(), sleepers.end(), [&](const Beast& m) { return m.hp > 0 && m.state != Beast::kUnder && m.state != Beast::kGone && far_from(m, her) < 90; }) ||
           (!old.empty() && !old_rests() && far_from(old[0], her) < 220);
}

void SmallOne::choose(const Rules& game, double dt) {
    const Hero& h = game.hero;
    const Point her{h.x, h.y};
    // Wherever somebody hunts her it is no help and only in the way. So it is gone until that is over.
    const bool is_hunted = game.is_hunted();
    quiet_ = is_hunted ? 0 : quiet_ + dt;
    if (does == kSunk) {
        const bool stands = game.dead <= 0 && !game.cut.on() && h.roll <= 0 && game.fits(h.x, h.y, 5, Rules::kOnFoot);
        const Point spot = place(game);
        if (t > 0.8 && quiet_ > 3 && stands && game.fits(spot.x, spot.y, kSize, Rules::kOnFoot)) arrive(game);
        return;
    }
    const int cell = game.land.at(x, y);
    const bool burns = cell >= 0 && game.fire[static_cast<size_t>(cell)] > 0;
    if (is_hunted || burns || (does != kShows && far_from(*this, her) > kLost) || stuck_ > 1.5 || !game.fits(x, y, kSize - 1, Rules::kOnFoot)) return go_on(kSunk);

    if (does == kWakes) {
        if (t > kWaking) does = kKeeps, t = 0, since_shown_ = 0;
        return;
    }
    if (does == kGives) {
        if (there_ >= kGiving || (there_ <= 0 && (!game.jar.is_down || t > 6))) does = kKeeps, t = gave_ = 0;  // Where it cannot get to the jar it does not try all evening.
        return;
    }

    if (does == kPulls) {
        if (!can_help(game)) does = kKeeps, t = 0;
        return;
    }
    if (can_help(game)) {
        there_ = 0;
        return go_on(kPulls);
    }

    // The wind will turn.
    const Wind& wind = game.wind;
    if (wind.phase == Wind::kComes) knows_ = false;
    const bool is_coming = std::fabs(turn(wind.a, wind.to)) > 0.3 && (wind.phase == Wind::kLull || (wind.phase == Wind::kBlows && wind.next - wind.t < kEarly));

    // Something is wrong. Of each of them it tells once, and not again before that one has been far away for a while.
    // Whoever says something has to be seen. Until it is, it goes to such a place beside her and keeps what it has to say.
    const Beast* const beast = fears(game);
    const bool is_free = may_speak(game), is_wrong = beast && does != kWarns && since_warned_ > kGap;
    const bool wants = is_wrong || (is_coming && !knows_);
    const bool may = is_free && (!wants || waited_ > kLooks || grass_before(game.land, x, y) < kHighGrass);  // Lower grass would be better, but it does not look for it for long.
    waited_ = wants ? waited_ + dt : 0;
    wants_ = wants && !may;
    if (is_wrong && may) {
        since_warned_ = 0, at = {beast->x, beast->y};
        for (const std::vector<Beast>* const all : {&game.wolves, &game.sleepers}) {  // A pack is one thing to tell, and not six.
            for (const Beast& one : *all) if (far_from(one, at) < 130) known_.push_back({number_of(one), game.time + kForgets});
        }
        say(kIsAfraid);
        return go_on(kWarns);
    }
    if (does == kWarns) {
        if (t > 4.5) does = kKeeps, t = 0;
        return;
    }
    if (does == kShows) {
        // It is patient: it stays until she has turned to that, or is two pictures away.
        const Point out{std::cos(h.dir), std::sin(h.dir)};
        const double far = far_from(h, find_);
        const bool is_turned = (find_.x - h.x) * out.x + (find_.y - h.y) * out.y > 0.85 * far;
        turned_ = there_ > 0 && is_turned ? turned_ + dt : 0;
        if ((turned_ > 1 && there_ > kStays) || there_ > kPatient || far > kTwoPictures || (far > kOutOfSight && h.still > 1)) does = kKeeps, t = 0, since_shown_ = 0;
        return;
    }
    if (is_coming && !knows_ && may) {
        knows_ = true;
        return go_on(kTurns);
    }
    if (does == kTurns) {
        if (!knows_ && wind.t > 1.5) does = kKeeps, t = 0;
        return;
    }
    if (finds_jar(game)) return go_on(kGives);
    if (does == kSleeps && h.still > 0) return;
    if (does == kSleeps) does = kKeeps, t = 0;
    if (h.still > kTired && !walks && t > kTired && !game.talk.on()) {
        well_at_ = 4;
        return go_on(kSleeps);
    }
    // Nobody plays while the pack is close by.
    const bool is_safe = std::none_of(game.wolves.begin(), game.wolves.end(), [&](const Beast& one) { return one.hp > 0 && one.state != Beast::kBeaten && one.state != Beast::kGone && far_from(one, her) < kFeels + 90; });
    if (since_shown_ > kOften && since_warned_ > 20 && is_safe && may && finds(game)) go_on(kShows);
}

// Who is near, has not noticed her, and still can. Those of whom it has told stay known for as long as they are there.
const Beast* SmallOne::fears(const Rules& game) {
    known_.erase(std::remove_if(known_.begin(), known_.end(), [&](const Known& one) { return one.until < game.time; }), known_.end());
    const Beast* nearest = nullptr;
    double least = 1e9;
    for (const std::vector<Beast>* const all : {&game.wolves, &game.sleepers}) {
        for (const Beast& one : *all) {
            if (one.hp <= 0 || one.state == Beast::kBeaten || one.state == Beast::kGone) continue;
            const double far = length(one.x - game.hero.x, one.y - game.hero.y);
            if (far > (one.kind == Beast::kWolf ? kFeels : kFeelsWet)) continue;
            const auto known = std::find_if(known_.begin(), known_.end(), [&](const Known& two) { return two.who == number_of(one); });
            if (known != known_.end()) known->until = game.time + kForgets;
            else if (one.hunts()) known_.push_back({number_of(one), game.time + kForgets});  // She sees that herself.
            else if (far < least) nearest = &one, least = far;
        }
    }
    return nearest;
}

bool SmallOne::finds(const Rules& game) {
    const std::vector<Thing>& things = game.land.things;
    int best = -1;
    double least = kSees;
    for (size_t i = 0; i < things.size(); i++) {
        const Point foot{things[i].x, things[i].y};
        const double far = length(foot.x - game.hero.x, foot.y - game.hero.y);
        if (!is_liked(things[i]) || far > least || far < things[i].r + 26) continue;
        if (game.hero.still < 0.5 && (her_pace_ > kStrolls || far > 70 || std::cos(turn(game.hero.dir, std::atan2(foot.y - game.hero.y, foot.x - game.hero.x))) < 0.8)) continue;  // She would run past it.
        if (std::find(seen_.begin(), seen_.end(), static_cast<int>(i)) != seen_.end()) continue;
        best = static_cast<int>(i), least = far;
    }
    if (best < 0) return false;
    // On the near side of it, where she can see what it does: where the grass is lowest
    const Thing& thing = things[static_cast<size_t>(best)];
    const double a = std::atan2(game.hero.y - thing.y, game.hero.x - thing.x);
    double lowest = kHighGrass;
    for (double out = thing.r + 6; out < thing.r + 26; out += 4) {
        for (const double aside : {0.0, 0.5, -0.5, 1.0, -1.0}) {
            const Point spot{thing.x + std::cos(a + aside) * out, thing.y + std::sin(a + aside) * out};
            if (!game.fits(spot.x, spot.y, kSize, Rules::kOnFoot) || !is_seen(game.land, spot.x, spot.y, 4)) continue;
            const double deep = grass_before(game.land, spot.x, spot.y);
            if (deep < lowest - 0.05) at = spot, lowest = deep;
        }
    }
    if (lowest >= kHighGrass) return false;
    seen_.push_back(best);
    if (seen_.size() > 40) seen_.erase(seen_.begin());
    find_ = {thing.x, thing.y}, there_ = turned_ = 0;
    return true;
}

bool SmallOne::may_speak(const Rules& game) const { return up >= 1 && far_from(*this, {game.hero.x, game.hero.y}) < 60 && is_seen(game.land, x, y, 4) && !is_behind(game.hero, x, y); }

// Where it wants to be beside her: in her lee, but never before her feet or her blade.
Point SmallOne::place(const Rules& game) const {
    const Hero& h = game.hero;
    const bool is_busy = h.moves || h.roll > 0 || h.sweep > 0 || h.throwing > 0;
    const bool is_still = game.gust(h.x, h.y) < 0.3 * game.wind.strong || game.wind.strong < 0.2;  // behind a rock, or before the wind turns
    const bool hides = does == kWarns;
    const double wish = hides ? std::atan2(h.y - at.y, h.x - at.x) : blows(game), out = is_busy ? 21 : hides ? 13 : is_still && !knows_ ? 24 : 16;
    const double now = std::atan2(y - h.y, x - h.x);
    Point best{x, y};
    double least = 1e9;
    for (int i = 0; i < 24; i++) {
        const double a = wish + i * kTau / 24;
        double cost = std::fabs(turn(a, wish)) * (is_still && !knows_ && !hides ? 0.4 : 1) + 0.2 * std::fabs(turn(a, now));
        cost += 3 * std::max(0.0, -std::sin(a) - 0.8) / 0.2;  // Straight to the north of her she hides it, or it seems to sit on her hat.
        if (is_busy) cost += 5 * std::max(0.0, std::cos(turn(h.dir, a)) - 0.1);
        if (cost >= least) continue;
        const Point spot{h.x + std::cos(a) * out, h.y + std::sin(a) * out};
        if (!game.fits(spot.x, spot.y, kSize, Rules::kOnFoot)) continue;
        if (!is_seen(game.land, spot.x, spot.y, 5) || is_behind(h, spot.x, spot.y)) cost += wants_ || does == kTurns || does == kWarns ? 4 : 0.5;
        cost += (wants_ || does == kTurns || does == kWarns ? 8 : 2) * std::max(0.0, grass_before(game.land, spot.x, spot.y) - kHighGrass);
        if (cost < least) best = spot, least = cost;
    }
    if (h.moves) {  // where that will be in a moment
        const Point soon{best.x + std::cos(h.dir) * 14, best.y + std::sin(h.dir) * 14};
        if (game.fits(soon.x, soon.y, kSize, Rules::kOnFoot)) best = soon;
    }
    return best;
}

// Not through her, and not past her toes either.
Point SmallOne::round_her(const Hero& her, Point to) const {
    const double out = length(x - her.x, y - her.y), now = std::atan2(y - her.y, x - her.x), goal = std::atan2(to.y - her.y, to.x - her.x);
    double way = turn(now, goal);
    if (out > 44 || std::fabs(way) < 0.9) return to;
    if (her.moves) {
        const double front = turn(now, her.dir);
        if (front * way > 0 && std::fabs(front) < std::fabs(way)) way = way > 0 ? way - kTau : way + kTau;
    }
    const double a = now + sign(way) * 0.8, r = clamp(out, 17, 30);
    return {her.x + std::cos(a) * r, her.y + std::sin(a) * r};
}

// It looks first and moves after, and small corrections are not worth getting up for.
void SmallOne::walk(const Rules& game, Point to, double most, bool now, double dt) {
    const double far = far_from(*this, to);
    if (!walks) {
        if (far < 9 && !now) {
            waits_ = stuck_ = 0;
            return;
        }
        if (far < 2) return;
        if (!now && (waits_ += dt) < 0.25) return void(dir += turn(dir, way_to(*this, to)) * std::min(1.0, dt * 9));
        walks = true, waits_ = 0;
    }
    if (far < 2) {
        walks = false, stuck_ = 0;
        return;
    }
    if (game.time >= follow_until || length(to.x - destination.x, to.y - destination.y) > kCell) {
        bend = routes_.next(game, {x, y}, to, kSize, false);
        destination = to, follow_until = bend.x == to.x && bend.y == to.y ? 0 : game.time + 0.25;
    }
    const double a = way_to(*this, bend), left = far_from(*this, bend), step = std::min(clamp(far * 6, 30, most) * dt, left);
    const double across = std::cos(a) * step, down = std::sin(a) * step;
    bool went = false;
    if (game.fits(x + across, y, kSize, Rules::kOnFoot)) x += across, went = std::fabs(across) > 0.05;
    if (game.fits(x, y + down, kSize, Rules::kOnFoot)) y += down, went |= std::fabs(down) > 0.05;
    stuck_ = went ? 0 : stuck_ + dt;
    if (went) stride += step, dir += turn(dir, a) * std::min(1.0, dt * 12);
    else follow_until = 0;
}

}  // namespace reclaim
