// From her house to the garden. We only read the land and press buttons, even when a try goes wrong.
#include "play.h"

using namespace reclaim;

namespace {

struct Story : Play {
    using Play::Play;

    void act() { press(button(&Input::act)); }
    void settle() { wait(20, [&] { return !cut.on(); }); }
    void aim(Point at, bool Input::*key) {
        Input in = to(at.x, at.y);
        in.*key = true;
        press(in);
    }

    bool home() {
        start_home();
        settle();
        for (const Point& leaf : kLeaves) {
            walk(leaf.x + 22, leaf.y);
            aim(leaf, &Input::sweep);
            run(0.5);
        }
        if (story.at < 1 || !wait(20, [&] { return people.at(0).inside; })) return false;
        walk(261, 220);
        act();
        if (story.at != 2 || near.act != Act::kOpen || !saying.there()) return false;
        walk(399, 218);
        act();
        settle();
        if (story.at != 4) return false;
        walk(kHouse.step.x + 6, kHouse.step.y + 14);
        run(1.6, button(&Input::hold));
        if (!wait(6, [&] { return story.at == 6; })) return false;
        walk(kHouse.hearth.x - 82, kHouse.hearth.y + 24);
        aim(kHouse.hearth, &Input::ember);
        if (!wait(2, [&] { return hearth_lit; })) return false;
        const auto at_fire = [](const auto& one) { return one.x == kHouse.hearth.x && one.y == kHouse.hearth.y; };
        if (std::none_of(land.things.begin(), land.things.end(), [&](const Thing& t) { return t.kind == Thing::kFire && at_fire(t); })) return false;
        if (std::none_of(events.begin(), events.end(), [&](const Event& e) { return e.kind == Event::kKindle && at_fire(e); })) return false;
        run(1);
        if (!hearth_lit || !burning.empty() || people.at(0).dir != wind.a) return false;
        if (!wait(12, [&] { return autumn && story.at == 9 && !cut.on(); })) return false;
        if (hearth_lit || !burning.empty()) return false;
        walk(kHouse.bench.x + 8, kHouse.bench.y + 22);
        act();
        if (!hero.jar) return false;
        walk(750, 300);
        return wait(6, [&] { return !is_home() && !cut.on(); });
    }

    bool rest_until_night() {
        act();
        if (panel.kind != Panel::kResting) return false;
        if (panel.rows.front() == Panel::kUntilMorning) {
            act();
            settle();
            act();
        }
        if (panel.kind != Panel::kResting || panel.rows.front() != Panel::kUntilNight) return false;
        act();
        settle();
        return is_night();
    }

    bool stone() {
        walk(kFire.x, kFire.y + 26);
        if (!rest_until_night()) return false;
        // The pack sleeps where the last wind left it. Wait for a turn, then approach from downwind.
        for (int tries = 0; tries < 8 && !awake; tries++) {
            if (dead > 0) run(3);
            if (!is_night() || clock > 0.85) {
                walk(kShelter.x + 4, kShelter.y + 20, true);
                if (dead > 0) continue;
                if (!rest_until_night()) return false;
            }
            const auto ready = [&] {
                return wind.phase != Wind::kLull && std::fabs(turn(wind.a, wolves.at(2).wind)) >= 1.2 && wind.t < wind.next - 14;
            };
            for (int i = 0; i < 16 && clock < 0.85 && is_night() && !ready(); i++) run(4);
            if (!is_night() || !ready()) continue;
            const double c = std::cos(wind.a), s = std::sin(wind.a);
            walk(clamp(kSpring.x + c * 330, 900, 1560), clamp(kSpring.y + s * 260, 120, 620), true, true);
            const auto alarm = [&] { return dead > 0 || hunted(); };
            if (!alarm()) walk(kSpring.x + c * 14, 346, false, true);
            if (!alarm()) wait(3, [&] { return awake || alarm(); }, button(&Input::hold));
            if (!awake) for (int i = 0; i < 12 * 60 && dead <= 0; i++) press(to(700, 600));
        }
        return awake && wait(30, [&] { return panel.open(); }) && bind_roll(kWind);
    }

    bool bind_roll(Piece piece) {
        if (!have[piece] || panel.kind != Panel::kBind || panel.rows.front() != (piece == kWind ? Panel::kWindRow : Panel::kRootRow)) return false;
        for (int i = 0; i < kSkills && !has(piece, kRoll); i++) press(button(&Input::right));
        act();
        return has(piece, kRoll) && !panel.open();
    }

    // Find a shore from which the wind will carry her to the isle.
    bool glide() {
        if (!wait(80, [&] { return wind.phase == Wind::kBlows && wind.t < wind.next - 16; })) return false;
        const double a = wind.a;
        Point shore;
        double best = 1e9;
        for (int k = -24; k < 24; k++) for (int r = 90; r < 260; r += 6) {
            const double x = kIsle.x - std::cos(a + k / 40.0) * r, y = kIsle.y - std::sin(a + k / 40.0) * r;
            const double cost = std::abs(k) + r / 9.0;
            if (cost < best && depth_at(x, y) < 0.45 && fits(x, y, 6, kAsHero)) best = cost, shore = {x, y};
        }
        if (best == 1e9 || !walk(shore.x, shore.y)) {
            run(dead > 0 ? 3 : 20);
            return false;
        }
        if (std::fabs(turn(a, wind.a)) > 0.3 || wind.phase != Wind::kBlows) return false;
        aim({kIsle.x, kIsle.y}, &Input::roll);
        run(1.5);
        return kIsle.inside(hero.x, hero.y) > -10;
    }

    bool isle() {
        for (int tries = 0; tries < 10; tries++) {
            if (!glide()) continue;
            walk(kPod.x, kPod.y + 20);
            run(1.2, button(&Input::hold));
            return bind_roll(kRoot);
        }
        return false;
    }

    // Make noise on the north shore. Dodge the jump and strike while the old one is stuck.
    Input fight(int& side) const {
        const Beast& one = old.front();
        const Input toward = to(one.x, one.y);
        const bool roll = hero.cool[kRoll] <= 0;
        if (one.state == Beast::kStuck) {
            if (length(one.x - hero.x, one.y - hero.y) > 58) return toward;
            return {toward.x * 0.2, toward.y * 0.2, hero.cool[kSweep] <= 0};
        }
        if (one.state == Beast::kJump && one.t > 0.42 && roll && length(one.to.x - hero.x, one.to.y - hero.y) < 80) {
            Input dodge{0.3 * side, -1};
            dodge.roll = true;
            return dodge;
        }
        if (one.state == Beast::kMouth) {
            Input dodge{-toward.y, toward.x};
            dodge.roll = one.t > 0.4 && roll;
            return dodge;
        }
        if (hero.x > 880) side = -1;
        if (hero.x < 800) side = 1;
        return {0.8 * side, (606 - hero.y) * 0.05};
    }

    bool lake() {
        run(3);
        if (old.empty()) return false;
        for (int tries = 0; tries < 5 && !old_rests(); tries++) {
            if (dead > 0) run(3);
            if (kIsle.inside(hero.x, hero.y) > -20) {
                for (int i = 0; i < 8 * 60 && hero.y >= 606 && dead <= 0; i++) {
                    Input in = to(980, 590);
                    in.roll = hero.cool[kRoll] <= 0;
                    press(in);
                }
            }
            if (dead > 0) continue;
            walk(850, 606);
            int side = 1;
            for (int i = 0; i < 150 * 60 && dead <= 0 && !old_rests(); i++) press(fight(side));
        }
        return old_rests() && garden == 3 && depth_at(kBed.x, kBed.y) < 0.1;
    }

    bool stay() {
        run(1);
        walk(1264, 350);
        if (dead > 0) {
            run(3);
            walk(1264, 350);
        }
        act();
        if (panel.kind != Panel::kResting || panel.place != Place::kAtGarden) return false;
        for (size_t i = 0; i < panel.rows.size() && panel.rows.at(static_cast<size_t>(panel.row)) != Panel::kStay; i++) press(button(&Input::down));
        act();
        if (!over) return false;
        run(2);
        act();
        const double before = clock;
        run(5);
        return !over && !panel.open() && clock != before;
    }
};

void play(int seed) {
    Story g(seed);
    const auto reached = [&](bool ok, const char* where) {
        printf("Seed %d, %s at %.0f s, %.0f %.0f, %d hearts, story %d, %d falls\n", seed, where, g.time, g.hero.x, g.hero.y, g.hero.hp, g.story.at, g.notes.fell);
        beyond::check(ok, std::string(where) + " from beginning " + std::to_string(seed));
        return ok;
    };
    if (!reached(g.home(), "heath")) return;
    if (!reached(g.stone(), "wind")) return;
    if (!reached(g.isle(), "root")) return;
    if (!reached(g.lake(), "old one asleep")) return;
    reached(g.stay(), "end and back");
}

}  // namespace

int main() {
    for (int seed : {1, 2, 3}) play(seed);
    return beyond::result();
}
