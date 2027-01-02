// Follow a point in the middle of each sole through the pose that reaches the screen.
#include "game/look/taper.h"
#include "game/look/run_view.h"
#include "game/play/hand.h"
#include "system/real_files.h"
#include "system_checks.h"
#include "view/camera.h"

namespace {

using namespace reclaim;
using beyond::check;

struct Foot {
    std::vector<Point> ground;
    double worst = 0;
    int plants = 0;

    void follow(const beyond::HeroBody& body, int index, const std::vector<float>& rows, double position) {
        const auto& at = body.bones[static_cast<size_t>(index)].at;
        const auto row = [&](int i) {
            const float* p = rows.data() + 12 * index + 4 * i;
            return p[0] * at[0] + p[1] * (at[1] - 1.55) + p[2] * (at[2] + 0.95) + p[3];
        };
        // At rest the ankle is 1.55 above the sole. Its centre is 0.95 ahead.
        const double height = row(1);
        if (height > 0.25) {
            if (ground.size() >= 2) plants++;
            ground.clear();
            return;
        }
        check(height > -0.25, "the boot stays above the ground");
        const Point spot{row(0), position + row(2)};
        for (const Point& before : ground) worst = std::max(worst, length(spot.x - before.x, spot.y - before.y));
        ground.push_back(spot);
    }
};

enum Way { kWalks, kRuns, kChanges };  // The last one walks, runs for a second and walks on.

void walk(const beyond::HeroBody& body, int percent, Way way = kWalks) {
    const bool running = way != kWalks;
    beyond::Input devices;
    devices.start(false);
    const int until = way == kRuns ? 122 : way == kChanges ? 172 : 182, from = way == kChanges ? 47 : 2, to = way == kChanges ? 107 : until;
    devices.controllers.add_script({{0, binding(Key::kLeft).pad, 1}, {from, binding(Key::kRun).pad, running ? to : from}});
    devices.controllers.push_sticks({{2, 0, percent / 100.0, 182}});
    devices.begin_step(0);
    devices.begin_step(1);
    Hand hand;
    Rules game;
    game.start_home();
    game.cut = {};
    RunView view;
    view.begin(game.hero);
    Taper taper;
    beyond::HeroMotion motion;
    motion.begin(body);
    Foot left, right;
    std::vector<float> rows;
    const auto start = game.hero.x;
    double last = start;
    const double push = clamp((percent - 18) / 78.0, 0, 1);
    const double gap = 30 * lerp(20, 28.8, push) / 28.8;
    for (int step = 2; step < until; step++) {
        devices.begin_step(step);
        game.events.clear();
        game.step(1.0 / 60, hand.read(devices, game));
        if (std::any_of(game.events.begin(), game.events.end(), [](const Event& e) { return e.kind == Event::kFoot; })) {
            check(game.hero.x - last >= gap - 1e-8 && (!running || game.hero.run < 1 || game.hero.x - last <= 1.5 * gap + 3), "one sound per stretch of ground");
            const double reach = reclaim::carries(game.underfoot(game.hero.x, game.hero.y));
            check(game.heard.size() == 1 && (running ? game.heard.front().r >= reach : game.heard.front().r == reach), "a run carries at least as far as a step");
            last = game.hero.x;
        }
        check(running || game.hero.x - last <= gap + 1e-8, "the next sound comes with the shorter stride");
        view.step(game.hero, 1.0 / 60);
        if (step == 100 || (way == kChanges && step == 160)) {
            const Point by = view.offset(game.hero);
            if (way == kChanges && step == 100)
                check(by.x > 26 && by.x < 80 && std::abs(by.y) < 0.01, "a short run still earns room");
            else
                check(std::abs(by.x - (way == kRuns ? 80 : 26)) < 0.1 && std::abs(by.y) < 0.01, "extra room only on a run");
        }
        taper.step(game, 1.0 / 60);
        const auto shown = taper.moment(game);
        check(shown.act == beyond::HeroMoment::kWalk || (running && shown.act == beyond::HeroMoment::kRun), "on the path");
        motion.step(body, shown, 1);
        body.bend(motion.pose(), rows, {});
        left.follow(body, body.bone("foot_l"), rows, game.hero.x);
        right.follow(body, body.bone("foot_r"), rows, game.hero.x);
    }
    if (way == kRuns) check(game.hero.run == 1, "reached full running speed");
    devices.stop();
    printf("%s %d%%  %.2f pixels/s  %d plants  left %.3f  right %.3f pixels\n", way == kRuns ? "run" : way == kChanges ? "walk, run, walk" : "walk", percent,
           (game.hero.x - start) * 60 / (until - 2), left.plants + right.plants, left.worst, right.worst);
    check(left.plants >= 4 && right.plants >= 4, "both feet touch down");
    check(std::max(left.worst, right.worst) <= 1, "a planted boot stays within one pixel");
}

void against_the_edge() {
    Rules game;
    game.start_heath();
    Taper taper;
    auto& h = game.hero;
    h.x = 668.5, h.y = 558.6;
    for (int step = 0; step < 60; step++) {
        game.step(1. / 60, {0, 1});
        taper.step(game, 1. / 60);
        check(taper.moment(game).act == beyond::HeroMoment::kPush, "she leans into the blocked step");
    }
    check(!h.moves && h.walked == 0 && h.still == 0 && game.heard.empty(), "no footfall against a wall");
    game.step(1. / 60, {});
    taper.step(game, 1. / 60);
    check(taper.moment(game).act == beyond::HeroMoment::kStand && h.still > 0, "let go and stand");
}

void camera() {
    Hero h;
    RunView view;
    view.begin(h);
    Point eye;
    double previous = 0;
    double climb = 0;
    for (int step = 0; step < 240; ++step) {
        h.moves = step < 132;
        h.run = h.moves ? 1 : 0;
        if (h.moves) h.x += 2.5;
        view.step(h, 1. / 60);
        const Point by = view.offset(h);
        if (step == 132) climb = view.climbing_steps(30);
        if (step >= 132) climb -= view.climbing_steps(1);
        const Point next = view.follow(eye, {h.x + by.x, h.y + by.y}, 1);
        const double speed = (next.x - eye.x) * 60;
        check(std::abs(speed - previous) < 25, "change speed gently on a start and a stop");
        if (step >= 146) {
            check(speed == 0, "the view rests with her");
            check(view.climbing_steps(1) == 0 && std::abs(climb) < 1e-8, "the climb stops with her at any picture rate");
        }
        if (step == 131) check(next.x - h.x > 21, "gain a quarter second over the old view");
        previous = speed;
        eye = next;
    }
    h.moves = true;
    h.dir = kPi;
    h.x -= 7;
    view.step(h, 1. / 60);
    check(view.follow(eye, {h.x + view.offset(h).x, h.y}, 1).x < eye.x, "follow the first steps back");
}

void hunted() {
    Rules game;
    Hero& h = game.hero;
    h.dir = -kPi / 2, h.moves = true, h.run = 1;
    Beast& wolf = game.wolves.emplace_back();
    wolf.state = Beast::kChase;
    RunView view;
    view.begin(h);
    Point eye{0, -10};
    for (int step = 0; step < 180; ++step) {
        h.y -= 2.5;
        wolf.y = h.y + 100;
        view.step(h, 1. / 60, game.is_hunted());
        const Point by = view.offset(h);
        eye = view.follow(eye, {h.x + by.x, h.y - 10 + by.y}, 1);
    }
    beyond::TiltedCamera lens;
    lens.aim(0);
    lens.look_at(eye.x - 128, eye.y - 112);
    const double row = lens.project(wolf.x, wolf.y, 0).y / lens.height();
    check(row > 0.85 && row < 0.96, "a hunter 100 pixels behind is still in the picture");
}

void stays_down(const beyond::HeroBody& body) {
    using M = beyond::HeroMoment;
    beyond::HeroMotion motion;
    motion.begin(body);
    M shown;
    shown.act = M::kStand;
    motion.step(body, shown, 1);
    shown.act = M::kKneel;
    for (int step = 0; step < 90; ++step) motion.step(body, shown, 1);
    for (auto act : {M::kPour, M::kKneel, M::kPourGlad}) {
        shown.act = act;
        for (int step = 0; step < 90; ++step) {
            motion.step(body, shown, 1);
            check(motion.has_hat_off(), "the hat stays down from the first drop to the first look");
        }
    }
}

void corrections() {
    Hero h;
    RunView view;
    view.begin(h);
    for (int step = 0; step < 48; ++step) {
        h.moves = step % 12 < 2;
        h.run = h.moves ? h.run + 1. / 21 : 0;
        if (h.moves) h.x += step / 12 % 2 ? -1.65 : 1.65;
        view.step(h, 1. / 60);
        check(view.waiting() && std::abs(h.x + view.offset(h).x) < 1e-8, "tiny taps leave the aim alone");
    }
    h.roll = 0.5, h.dir = 0;
    view.step(h, 1. / 60);
    check(!view.waiting() && view.offset(h).x == 26, "a dodge takes the view at once");
}

}  // namespace

int main() {
    beyond::HeroBody body;
    std::vector<uint8_t> file;
    std::string error;
    if (!beyond::read_file(std::string(RECLAIM_FOLDER) + "/game/models/heroes/taper.glb", file) ||
        !body.read({file.data(), file.size()}, error)) return 1;
    for (int percent : {20, 35, 50, 75, 100}) walk(body, percent);
    for (Way way : {kRuns, kChanges}) walk(body, 100, way);
    stays_down(body);
    against_the_edge();
    corrections();
    camera();
    hunted();
    return beyond::result();
}
