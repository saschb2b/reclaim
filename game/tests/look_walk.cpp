// Follow a point in the middle of each sole through the pose that reaches the screen.
#include "game/look/taper.h"
#include "game/play/hand.h"
#include "system/real_files.h"
#include "system_checks.h"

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
            check(game.heard.size() == 1 && (running ? game.heard.front().r >= 38 : game.heard.front().r == 38), "a run carries at least as far as a step");
            last = game.hero.x;
        }
        check(running || game.hero.x - last <= gap + 1e-8, "the next sound comes with the shorter stride");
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

}  // namespace

int main() {
    beyond::HeroBody body;
    std::vector<uint8_t> file;
    std::string error;
    if (!beyond::read_file(std::string(RECLAIM_FOLDER) + "/game/models/heroes/taper.glb", file) ||
        !body.read({file.data(), file.size()}, error)) return 1;
    for (int percent : {20, 35, 50, 75, 100}) walk(body, percent);
    for (Way way : {kRuns, kChanges}) walk(body, 100, way);
    return beyond::result();
}
