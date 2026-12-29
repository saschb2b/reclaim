#include "game/look/staged.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "view/paint_box.h"
#include "view/prints.h"
#include "view/solids.h"
#include "view/turn.h"

namespace reclaim {

using namespace beyond;

namespace {

using Box = PaintBox;
using Paint = Modeller::Paint;

Paint wood(Box::Colour colour, double light = 1, bool upright = false) { return painted(colour, Matter::kWood, light, 0.75, upright ? kGrownUp : 0); }
Paint clay(Box::Colour colour, double light = 1) { return painted(colour, Matter::kRough, light, 0.66); }
Paint cloth(Box::Colour colour, double light = 1) { return painted(colour, Matter::kCloth, light, 0.72); }

// --- The prints -------------------------------------------------------------------------------------------------------

// Steps along a line of places, one foot after the other
void walk(const std::vector<Dot>& way, double stride, double aside, double size, double turned_out, double deep) {
    std::vector<double> far{0};
    for (size_t i = 1; i < way.size(); i++) far.push_back(far.back() + std::hypot(way[i].x - way[i - 1].x, way[i].y - way[i - 1].y));
    const auto at = [&](double along) {
        size_t i = 1;
        while (i + 1 < way.size() && far[i] < along) i++;
        const double part = clamp((along - far[i - 1]) / std::max(far[i] - far[i - 1], 0.01), 0, 1);
        return Dot{lerp(way[i - 1].x, way[i].x, part), lerp(way[i - 1].y, way[i].y, part)};
    };
    int number = 0;
    for (double along = 0; along <= far.back(); along += stride, number++) {
        // Round a corner nobody walks as with a ruler.
        const Dot before = at(along - 7), after = at(along + 7), here = at(along);
        const double way_there = std::atan2(after.y - before.y, after.x - before.x), side = number % 2 ? 1 : -1, own = hash(number, size * 10, 611) - 0.5;
        const double points = way_there + side * turned_out + 0.12 * own, out = side * aside;
        Prints::Print one;
        one.x = here.x - std::sin(way_there) * out + 0.7 * own, one.y = here.y + std::cos(way_there) * out + 0.5 * (hash(number, size * 10, 612) - 0.5);
        one.across = std::cos(points), one.down = std::sin(points);
        one.deep = deep * (0.88 + 0.12 * hash(number, size * 10, 613)), one.size = size;
        Prints::old.push_back(one);
    }
}

void stand(double x, double y, double apart, double size, double deep) {
    for (const double side : {-1.0, 1.0}) {
        Prints::Print one;
        const double points = kPi / 2 - side * 0.16;
        one.x = x + side * apart, one.y = y + 0.5 * side, one.across = std::cos(points), one.down = std::sin(points), one.deep = deep, one.size = size;
        Prints::old.push_back(one);
    }
}

// --- The bees ---------------------------------------------------------------------------------------------------------

constexpr int kHives = 3, kBees = 36;
constexpr double kApart = 18, kStand = 7.2, kWide = 6.1, kTall = 11.6, kHole = 3.4, kSide = 0.80;  // kSide: the sine of where a hole is, seen from the front

struct Hole {
    Vector at, out;
};
Hole hole_of(int hive, bool east) {
    const double across = east ? kSide : -kSide, down = std::sqrt(1 - kSide * kSide);
    const Vector middle{Staged::hives_x + (hive - 1) * kApart, Staged::hives_y + 1, kStand + kHole};
    return {middle + Vector{across, down, 0} * (kWide + 0.4), {across, down, 0}};
}

struct Bee {
    enum State : uint8_t { kIn, kLeaves, kOut, kSips, kBack, kEnters } state = kIn;
    int hive = 0, number = 0, sips = 0;
    double waits = 0, time = 0;
    Vector at, goes, to;
};
std::vector<Bee> bees;
bool was_calm = false;
double clock_ = 0;
uint32_t dice = 77;
double roll() {
    dice = dice * 1664525u + 1013904223u;
    return static_cast<double>(dice >> 8) / 16777216.0;
}

// Where something blooms, in the lee
Vector bloom(bool east) {
    if (east) return {Staged::hives_x + 34 + 120 * roll(), Staged::hives_y + 26 + 58 * roll(), 5 + 2 * roll()};
    return {Staged::hives_x - 36 - 92 * roll(), Staged::hives_y - 4 + 82 * roll(), 5 + 2 * roll()};
}

void step_bees(const Rules& state, double dt) {
    const bool calm = state.wind.phase == Wind::kLull, east = state.wind.lee_is_east;
    const bool is_open = !calm && (state.wind.phase != Wind::kComes || state.wind.t > 0.8);
    if (calm && !was_calm) for (Bee& bee : bees) bee.waits = 0;
    if (was_calm && !calm) for (Bee& bee : bees) bee.waits = 0.05 + 2.4 * roll() * roll();
    was_calm = calm;
    clock_ += dt;
    for (Bee& bee : bees) {
        bee.time += dt;
        const Hole hole = hole_of(bee.hive, east), used = calm ? hole_of(bee.hive, false) : hole;
        double speed = 0, turns = 6;
        const auto near = [&](double far) { return length(bee.to - bee.at) < far; };
        if (calm && (bee.state == Bee::kLeaves || bee.state == Bee::kOut || bee.state == Bee::kSips)) bee.state = Bee::kBack, bee.waits = 0;
        switch (bee.state) {
        case Bee::kIn:
            if (!is_open || (bee.waits -= dt) > 0) continue;
            bee.state = Bee::kLeaves, bee.at = hole.at, bee.goes = hole.out * 20, bee.sips = 1 + static_cast<int>(roll() * 2.6);
            bee.to = hole.at + hole.out * (11 + 5 * roll()) + Vector{0, 0, 4 + 5 * roll()};
            speed = 34;
            break;
        case Bee::kLeaves:
            speed = 40;
            if (near(3)) bee.state = Bee::kOut, bee.to = bloom(east);
            break;
        case Bee::kOut:
            speed = 66;
            if (near(4)) bee.state = Bee::kSips, bee.waits = 0.5 + 1.2 * roll();
            break;
        case Bee::kSips:
            speed = 5, turns = 9;
            if ((bee.waits -= dt) > 0) break;
            if (--bee.sips > 0) bee.state = Bee::kOut, bee.to = bee.to + Vector{26 * (roll() - 0.5), 20 * (roll() - 0.5), 0};
            else bee.state = Bee::kBack;
            break;
        case Bee::kBack:
            bee.to = used.at + used.out * (10 + 4 * std::sin(bee.number * 2.1)) + Vector{0, 0, 3};
            speed = calm ? 96 : 66;
            if (near(5)) bee.state = Bee::kEnters;
            break;
        case Bee::kEnters:
            bee.to = used.at, speed = calm ? 46 : 30, turns = 10;
            if (near(1.2)) {
                bee.state = Bee::kIn, bee.waits = 0.2 + 1.6 * roll();
                continue;
            }
            break;
        }
        // It never flies straight.
        const Vector way = unit(bee.to - bee.at), aside{-way.y, way.x, 0};
        const double far = length(bee.to - bee.at), sway = smooth(2, 26, far) * (calm ? 0.45 : 0.8), beat = bee.time * (3.4 + 0.5 * std::sin(bee.number)) + bee.number * 1.7;
        const Vector wish = unit(way + aside * (sway * std::sin(beat)) + Vector{0, 0, sway * 0.6 * std::sin(beat * 1.37 + 1)}) * speed;
        bee.goes = bee.goes + (wish - bee.goes) * std::min(1.0, dt * turns);
        bee.at = bee.at + bee.goes * dt;
        bee.at.z = std::max(bee.at.z, 2.0);
    }
}

void add_bee(const Bee& bee, Corners& to) {
    const double way = std::atan2(bee.goes.y, bee.goes.x), rises = clamp(bee.goes.z / 60, -0.5, 0.5);
    ModelSpace space;
    constexpr double kSize = 1.12;
    const Vector ahead = unit(Vector{std::cos(way), std::sin(way), rises}), aside{-std::sin(way), std::cos(way), 0};
    space.corner = bee.at, space.right = ahead * kSize, space.down = aside * kSize, space.out = cross(ahead, aside) * kSize;
    space.whole = true;
    const size_t first = to.size();
    Modeller at(space, false, to);
    const Paint gold = painted(Box::kAmber, Matter::kCloth, 1.25, 0.9), dark = painted(Box::kBark, Matter::kCloth, 0.8, 0.9), fur = painted(Box::kOchre, Matter::kCloth, 1.2, 0.9);
    at.ball({-1.35, 0, 0}, {0.55, 0.52, 0.5}, dark);
    at.ball({-0.85, 0, 0}, {0.45, 0.78, 0.74}, gold);
    at.ball({-0.35, 0, 0}, {0.36, 0.84, 0.8}, dark);
    at.ball({0.10, 0, 0}, {0.40, 0.74, 0.7}, gold);
    at.ball({0.75, 0, 0.05}, {0.62, 0.70, 0.7}, fur);
    at.ball({1.42, 0, -0.05}, {0.38, 0.48, 0.46}, dark);
    const double beat = std::sin(bee.time * 190 + bee.number) > 0 ? 0.55 : -0.05;
    for (const double side : {-1.0, 1.0}) {
        at.surface(1, 2, painted(Box::kLinen, Matter::kCloth, 1.15, 1), [&](double across, double below) {
            return Vector{0.75 - 1.5 * below - 0.55 * (across - 0.5), side * (0.35 + 2.0 * below), 0.6 + beat * 1.5 * below + 0.25 * across};
        });
    }
    go_around(to, first);
}

// --- Her hat ----------------------------------------------------------------------------------------------------------

constexpr double kBrim = 7.7;
double flies = -1;              // seconds since the wind has it, below 0: it is on her head
struct Pose {
    Vector at, up{0, 0, 1}, ahead{0, 1, 0};
} head, now_hat;
Vector from;                    // where it was when the wind came
Vector rests{402, 268, 0.5};
double hero_x = 0, hero_y = 0, taken = -1;

constexpr double kLiftsFor = 0.72, kRollsFor = 2.05, kSpinsFor = 1.45;

// Turned around a way that is 1 long
Vector around(const Vector& what, const Vector& way, double angle) { return turned(what, turn_around(way, angle)); }

Pose hat_at(double t) {
    Pose pose;
    const Vector land{from.x + 30, from.y + 5, kBrim};
    if (t < kLiftsFor) {
        // Up, over, and down on its edge
        const double part = t / kLiftsFor, tips = smooth(0.12, 1, part);
        pose.at = {lerp(from.x, land.x, std::pow(part, 1.5)), lerp(from.y, land.y, part), lerp(from.z, land.z, part * part) + 13 * std::sin(kPi * part)};
        pose.up = around({0, 0, 1}, {1, 0, 0}, -tips * kPi / 2);
        pose.up = around(pose.up, {0, 0, 1}, 0.5 * std::sin(kPi * part));
        pose.ahead = around(around({0, 1, 0}, {1, 0, 0}, -tips * kPi / 2), pose.up, 2.2 * part);
        return pose;
    }
    const auto way_at = [&](double part) {  // so far on its way, from 0 to 1. It is quick at first.
        const double along = 1.45 * part - 0.45 * part * part;
        return Vector{lerp(land.x, rests.x - 4, along), lerp(land.y, rests.y + 1, along) + 5 * std::sin(kPi * 2 * along), 0};
    };
    if (t < kLiftsFor + kRollsFor) {
        const double part = (t - kLiftsFor) / kRollsFor;
        const Vector here = way_at(part), next = way_at(part + 0.01), goes = unit(next - here);
        double rolled = 0;
        for (double p = 0; p < part; p += 0.01) rolled += length(way_at(p + 0.01) - way_at(p)) / kBrim;
        const double leans = 0.20 * std::sin(part * 11) * (1 - 0.5 * part) + 0.25 * smooth(0.75, 1, part);
        const double hops = 8.5 * std::fabs(std::sin(kPi * std::pow(part, 0.8) * 3.0)) * std::pow(1 - part, 1.6);
        const Vector side{-goes.y, goes.x, 0};  // to the south, where one looks from
        pose.up = unit(side + Vector{0, 0, std::sin(leans)});
        pose.ahead = around(goes, side, -rolled);
        pose.at = {here.x, here.y, kBrim * std::cos(leans) + hops};
        return pose;
    }
    // Like a coin on a table: slower and slower, flatter and flatter, and quicker around
    const double part = std::min((t - kLiftsFor - kRollsFor) / kSpinsFor, 1.0), lies = std::pow(part, 0.75), tilt = lerp(1.32, 0, lies);
    const double goes_round = kPi / 2 - kTau * (0.9 * part + 1.9 * part * part);
    pose.up = {std::sin(tilt) * std::cos(goes_round), std::sin(tilt) * std::sin(goes_round), std::cos(tilt)};
    pose.ahead = unit(cross(pose.up, {std::sin(goes_round), -std::cos(goes_round), 0.001}));
    pose.at = {rests.x - 4 * std::pow(1 - part, 2) * std::cos(goes_round * 0.5), rests.y + 2 * (1 - part) * std::sin(goes_round), 0.6 + kBrim * std::sin(tilt)};
    return pose;
}

// Whole, of pale felt, with a blue band. `deep`: how far its brim hangs down
void add_hat(const Pose& pose, double size, Corners& to) {
    ModelSpace space;
    const Vector ahead = unit(pose.ahead - pose.up * dot(pose.ahead, pose.up)), right = cross(ahead, pose.up);
    space.corner = pose.at, space.right = right * size, space.down = ahead * size, space.out = pose.up * size;
    ModelSpace both = space;
    both.whole = true;
    const size_t first = to.size();
    Modeller crown(space, true, to), brim(both, true, to);
    const Paint felt = cloth(Box::kLinen, 0.97), under = cloth(Box::kPaper, 0.80), band = cloth(Box::kSlate, 1.12), edge = cloth(Box::kTent, 1.05), dark = cloth(Box::kUmber, 0.55);
    const bool from_above = dot(pose.up, Modeller::kViewer) > 0;
    const auto wave = [](double angle) { return 0.55 * std::sin(2 * angle + 0.4) + 0.25 * std::sin(3 * angle + 1.9); };
    const auto lay_brim = [&] {
        for (const auto& [least, most, paint] : {std::tuple{0.0, 0.92, from_above ? felt : under}, std::tuple{0.92, 1.0, edge}}) {
            brim.surface(34, 3, paint, [&, least = least, most = most](double across, double below) {
                const double angle = -kTau * across, part = lerp(least, most, below), far = lerp(3.3, kBrim * (1 + 0.03 * std::sin(5 * angle)), part);
                return Vector{std::cos(angle) * far, std::sin(angle) * far, (wave(angle) - 0.9) * part * part + 0.02};
            });
        }
    };
    const auto lay_crown = [&] {
        crown.shell(26, 7, felt, [&](double across, double below) {
            const double angle = kTau * across, up = std::cos(below * kPi / 2), out = std::pow(std::sin(below * kPi / 2), 0.72);
            return Vector{-std::sin(angle) * 3.35 * out, -std::cos(angle) * 3.35 * out, 4.7 * up * (1 - 0.10 * std::exp(-out * out * 6))};
        });
        crown.shell(26, 2, band, [&](double across, double below) {
            const double angle = kTau * across, far = 3.5 - 0.06 * below;
            return Vector{-std::sin(angle) * far, -std::cos(angle) * far, lerp(1.75, 0.15, below)};
        });
    };
    if (from_above) {
        lay_brim(), lay_crown();
    } else {
        lay_crown(), lay_brim();
        brim.surface(20, 1, dark, [&](double across, double below) {
            const double angle = -kTau * across, far = 3.25 * below;
            return Vector{std::cos(angle) * far, std::sin(angle) * far, 0.1};
        });
    }
    go_around(to, first);
}

}  // namespace

void Staged::choose(const std::string& names) {
    const auto has = [&](const char* name) { return ("," + names + ",").find("," + std::string(name) + ",") != std::string::npos; };
    prints = has("prints"), jar = has("jar"), Staged::bees = has("bees"), hat = has("hat");
    Prints::old.clear();
    if (prints) {
        constexpr double kHers = 1.34, kTapers = 1.0;
        // From the door that was open on that day. She walks as she always does, short steps on the outer side, and the other one keeps to her pace.
        walk({{366, 210}, {350, 232}, {322, 251}, {290, 264}, {262, 268}, {245, 266}}, 8.2, 2.9, kHers, 0.30, 1);
        walk({{375, 207}, {362, 223}, {330, 238}, {296, 252}, {272, 257}}, 8.2, 2.3, kTapers, 0.10, 1);
        stand(242, 257, 2.9, kHers, 1), stand(259, 256, 2.4, kTapers, 1);
        // Back alone, and faster
        walk({{270, 250}, {300, 238}, {336, 224}, {368, 206}}, 11.5, 2.2, kTapers, 0.06, 0.95);
    }
}

void Staged::begin(Rules& rules) {
    if (Staged::bees) {
        Thing hives;
        hives.kind = Thing::kBench, hives.x = hives_x, hives.y = hives_y, hives.r = 30, hives.look = 9;
        rules.land.things.push_back(hives);
        reclaim::bees.clear();
        for (int i = 0; i < kBees; i++) {
            Bee bee;
            bee.number = i, bee.hive = i % kHives, bee.waits = 3 * roll();
            reclaim::bees.push_back(bee);
        }
        for (int i = 0; i < 1500; i++) step_bees(rules, 1.0 / 60);
    }
}

void Staged::follow(const Living& her, double x, double y) {
    if (!hat || flies >= 0 || !her.kind) return;
    const HeroBody& body = her.kind->body;
    const int bone = body.bone("head");
    if (bone < 0) return;
    // From the head down to her feet
    Vector at{0.5, 4.2, -1.95}, up{0, 1, 0}, ahead{0, 0, 1};
    for (int i = bone; i >= 0; i = body.bones[static_cast<size_t>(i)].parent) {
        const HeroPose::Bone& one = her.pose.bones[static_cast<size_t>(i)];
        const Turn turn{static_cast<double>(one.turn.x), static_cast<double>(one.turn.y), static_cast<double>(one.turn.z), static_cast<double>(one.turn.w)};
        at = turned(at, turn) + Vector{static_cast<double>(one.at[0]), static_cast<double>(one.at[1]), static_cast<double>(one.at[2])};
        up = turned(up, turn), ahead = turned(ahead, turn);
    }
    const double angle = her.turned * kPi / 180, c = std::cos(angle), s = std::sin(angle);
    const auto in_land = [&](const Vector& way) { return Vector{way.x * c + way.z * s, -way.x * s + way.z * c, way.y}; };
    const Vector there = in_land(at);
    head.at = {x + there.x, y + there.y, there.z}, head.up = in_land(up), head.ahead = in_land(ahead);
}

void Staged::step(const Rules& state, double seconds) {
    if (Staged::bees) step_bees(state, seconds);
    if (!hat) return;
    hero_x = state.hero.x, hero_y = state.hero.y;
    if (flies < 0) {
        const bool is_there = state.wind.phase == Wind::kComes && state.wind.t * 300 > head.at.x;
        if (is_there) flies = 0, from = head.at;
    } else {
        flies += seconds;
    }
    constexpr double kLies = kLiftsFor + kRollsFor + kSpinsFor;
    does = kNothing;
    if (flies > kLies && length(state.hero.x - rests.x, state.hero.y - rests.y) < 17) {
        taken = std::max(taken, 0.0) + seconds;
        does = taken < 0.55 ? kKneels : taken < 1.75 ? kLifts : kNothing;
    }
}

void Staged::show(const Rules& state, LooseBodies& to) {
    if (Staged::bees) {
        for (const Bee& bee : reclaim::bees) {
            if (bee.state == Bee::kIn) continue;
            const size_t first = to.moving.corners.size();
            add_bee(bee, to.moving.corners);
            LooseBodies::Body body;
            body.x = bee.at.x, body.y = bee.at.y, body.row = bee.at.y + (bee.state == Bee::kEnters || bee.state == Bee::kLeaves ? 12 : 2);
            to.moving.add(body, first);
            to.shades.push_back({bee.at.x, bee.at.y, 1.7, 1.1, 0.42});
        }
    }
    if (!hat) return;
    Pose pose = flies < 0 ? head : hat_at(flies);
    double size = 1, row = pose.at.y + 3, dark = 0.5;
    if (taken >= 0) {
        // Up with both hands, and then on her head, where it is far too large
        const double up = smooth(0.5, 0.75, taken), on = smooth(1.62, 1.9, taken);
        const Vector ground = pose.at, high{hero_x, hero_y + 1, 28}, worn{hero_x + 0.2, hero_y + 1.2, 18.4};
        pose.at = ground + (high - ground) * up;
        pose.at = pose.at + (worn - pose.at) * on;
        pose.up = unit(Vector{-0.10 * on, 0.05 + 0.22 * on, 1}), pose.ahead = {0, 1, 0};
        row = hero_y + 6;
        if (up > 0) dark = 0;
    }
    if (flies < 0) row = head.at.y + 14, dark = 0;
    const size_t first = to.moving.corners.size();
    add_hat(pose, size, to.moving.corners);
    LooseBodies::Body body;
    body.x = pose.at.x, body.y = pose.at.y, body.row = row;
    to.moving.add(body, first);
    if (dark > 0) to.shades.push_back({pose.at.x + 1, pose.at.y + 1, lerp(3.2, 7.4, std::fabs(pose.up.z)), 4.6, dark * clamp(1.3 - pose.at.z / 30, 0.2, 1)});
    (void)state;
}

// --- The jar ----------------------------------------------------------------------------------------------------------

// Pale clay with a round lid, and her wrap around it, closed in front as she wore it. From above one takes it for her.
void add_jar(double x, double y, double z, Modeller& to) {
    to.turned(x, y, {{3.4, z}, {3.9, z + 0.4}, {4.7, z + 2.4}, {4.9, z + 4.6}, {4.3, z + 6.8}, {3.1, z + 8.4}, {2.7, z + 9.2}}, clay(Box::kPaper, 1.12));
    to.turned(x, y, {{4.84, z + 3.7}, {5.0, z + 4.1}, {5.0, z + 4.8}, {4.82, z + 5.2}}, clay(Box::kSlateViolet, 1.0));
    // From its neck over its shoulders and down onto the bench. The part in front is open by so much, and both ends hang over the edge of the wood.
    constexpr double kOpen = 0.30, kFront = 0.6;  // of half a turn, and where the bench ends (add_bench) seen from the jar
    const double edge = kFront - y;
    const auto place = [&](double across, double down, double out) {
        const double angle = lerp(kOpen * 0.5 * kPi, kTau - kOpen * 0.5 * kPi, across), front = std::max(0.0, std::cos(angle));  // 0 is the front, and it goes round over the west
        const double folds = std::sin(angle * 7 + 0.6) * 0.42 * down + std::sin(angle * 12) * 0.16 * down;
        const double far = lerp(3.35, 6.5, std::pow(std::sin(down * kPi / 2), 0.9)) + folds + out, high = z + lerp(9.2, 0.25, std::pow(down, 1.35)) + out * 0.5;
        Vector at{x - std::sin(angle) * far, y + std::cos(angle) * far * 0.95, high};
        // Where there is no wood below it any more it falls.
        const double over = std::max(0.0, at.y - (y + edge + 0.3));
        if (over > 0 && down > 0.7) at.z -= (0.9 + 1.5 * front) * over, at.y = y + edge + 0.3 + 0.25 * over;
        return at;
    };
    struct Strip {
        double from, till, out;
        Paint paint;
    };
    const Strip strips[] = {{0, 0.80, 0, cloth(Box::kSlateViolet, 1.22)}, {0.80, 0.85, 0.05, cloth(Box::kPumpkinShade, 1.0)}, {0.85, 0.89, 0.05, cloth(Box::kPine, 1.0)}, {0.89, 1.0, 0.05, cloth(Box::kTent, 1.0)}};
    for (const Strip& strip : strips) {
        to.surface(44, strip.from > 0 ? 1 : 7, strip.paint, [&](double across, double below) { return place(across, lerp(strip.from, strip.till, below), strip.out); });
    }
    // Its upper edge is turned over once, as on a shoulder.
    to.surface(40, 3, cloth(Box::kSlateViolet, 1.34), [&](double across, double below) {
        const double angle = lerp(0.12 * kPi, kTau - 0.12 * kPi, across), far = lerp(3.0, 4.3, below) + 0.18 * std::sin(angle * 5) * below;
        return Vector{x - std::sin(angle) * far, y + std::cos(angle) * far * 0.95, z + 9.5 - 1.7 * below * below};
    });
    // The lid is as white as her hair.
    to.turned(x, y, {{3.05, z + 9.0}, {3.45, z + 9.4}, {3.45, z + 9.9}, {3.1, z + 11.0}, {2.2, z + 11.9}, {0.9, z + 12.35}, {0.05, z + 12.4}}, clay(Box::kLinen, 0.98));
}

// --- The hives --------------------------------------------------------------------------------------------------------

namespace {

// A rope of straw that goes round and round, sewn to itself
void add_hive(double x, double y, double z, double own, Modeller& to) {
    constexpr int kColumns = 24, kCoils = 11, kPer = 3;
    const Paint straw = painted(own > 0.6 ? Box::kThatchOld : Box::kThatch, Matter::kSand, 1.0 + 0.12 * own, 0.7);
    to.lit_surface(kColumns, kCoils * kPer, straw, true, [&](int column, int row) {
        const double t = static_cast<double>(row) / (kCoils * kPer), angle = kTau * column / kColumns;
        const bool groove = row % kPer == 0;
        double far, high;
        if (t < 0.64) {
            const double turn = t / 0.64 * kPi / 2;
            far = kWide * std::pow(std::sin(turn), 0.86), high = lerp(4.2, kTall, std::cos(turn));
        } else {
            far = kWide * (1 - 0.05 * (t - 0.64) / 0.36), high = 4.2 * (1 - (t - 0.64) / 0.36);
        }
        far += groove ? -0.16 : 0.24;
        return Modeller::Lit{{x - std::sin(angle) * std::max(far, 0.0), y - std::cos(angle) * std::max(far, 0.0), z + high}, (groove ? 0.60 : row % kPer == 1 ? 1.06 : 0.94) * (0.80 + 0.22 * high / kTall)};
    });
    to.ball({x, y, z + kTall + 0.3}, {0.9, 0.9, 0.8}, painted(Box::kThatchDark, Matter::kSand, 1.1));
}

}  // namespace

void add_hives(const Look& look, Modeller& to) {
    const double half = 29;
    to.block({-half, -10.4, 0}, {half, -9.0, 19}, 0.4, wood(Box::kDriftDark, 0.8));
    add_low_roof(look, half + 4, -17, -1.5, 18.2, 9.5, to);
    for (const double side : {-1.0, 1.0}) to.block({side * half - 0.9, -9.6, 0}, {side * half + 0.9, -1.0, 18.6}, 0.5, wood(Box::kDriftDark, 1, true));
    for (const double x : {-25.0, 0.0, 25.0}) to.block({x - 1.3, -5, 0}, {x + 1.3, 6.4, 5.8}, 0.6, wood(Box::kDriftDark, 0.9, true));
    to.block({-half + 1, -6.5, 5.6}, {half - 1, 8.4, kStand}, 0.6, wood(Box::kDrift));
    for (int i = 0; i < kHives; i++) {
        const double x = (i - 1) * kApart, y = 1;
        add_hive(x, y, kStand, hash(i, 4, 71), to);
        for (const double side : {-1.0, 1.0}) {
            const Vector out{side * kSide, std::sqrt(1 - kSide * kSide), 0}, at = Vector{x, y, kStand + kHole} + out * (kWide - 0.05);
            to.ball(at, {1.9, 1.75, 1.75}, painted(Box::kDaub, Matter::kPlaster, 1.05));
            to.ball(at + out * 0.75, {1.25, 1.2, 1.2}, painted(Box::kIndoors, Matter::kEarth, 0.3));
            to.rod({{at + out * 0.6 + Vector{0, 0, -1.7}, 0.62}, {at + out * 3.6 + Vector{0, 0, -2.0}, 0.55}}, wood(Box::kPlank));
        }
    }
}

}  // namespace reclaim
