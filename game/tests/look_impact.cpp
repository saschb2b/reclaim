// What one sees of Taper when her blade meets somebody: she stands still as long as the rules hold her. Then the blade goes on through what is soft, and from what is
// too hard for it, it comes back and throws her a little.
#include <algorithm>
#include <cmath>
#include <string>

#include "game/look/taper.h"
#include "system_checks.h"

using namespace reclaim;
using beyond::check;

namespace {

constexpr double kStep = 1.0 / 60;

void strikes(double dir, bool is_hard) {
    const std::string how = std::string(is_hard ? ", too hard" : ", soft") + ", to " + std::to_string(dir);
    Rules rules;
    rules.start_heath();
    rules.cut = {};
    rules.hero.x = 880, rules.hero.y = 650, rules.hero.dir = dir;
    if (is_hard) {
        rules.wolves.clear(), rules.wake_old();
        Beast& old = rules.old.front();
        old.x = 880 + 50 * std::cos(dir), old.y = 650 + 50 * std::sin(dir), old.under = false, old.state = Beast::kMouth, old.dir = dir + kPi, old.bit = true;  // It has bitten already.
    } else {
        rules.wolves.resize(1);
        Beast& wolf = rules.wolves.front();
        wolf.x = 880 + 26 * std::cos(dir), wolf.y = 650 + 26 * std::sin(dir), wolf.under = false, wolf.state = Beast::kPant, wolf.t = 0;
    }
    Taper taper;
    taper.begin();
    const auto step = [&](bool sweeps) {
        Input pressed;
        pressed.sweep = sweeps;
        rules.events.clear();
        rules.step(kStep, pressed);
        taper.step(rules, kStep);
    };
    step(true);
    int waits = 0;
    while (rules.hero.hit_stop <= 0 && waits < 20) step(false), waits++;
    check(rules.hero.hit_stop > 0, "the blade meets it" + how);
    const float met = taper.moment(rules).picture;
    const double turned = taper.moment(rules).turned;
    bool stands = true;
    int held = 0;
    for (; rules.hero.hit_stop > 0 && held < 20; held++) stands = stands && taper.moment(rules).is_held && taper.moment(rules).picture == met, step(false);
    check(stands && held >= 4 && held <= 7, "she stands still for a moment and no longer, " + std::to_string(held) + how);
    double back = 0, aside = 0, most = 0, was = taper.stand(rules).x, was_y = taper.stand(rules).y;
    float least = met, highest = met;
    for (int i = 0; i < 40; i++) {
        step(false);
        const beyond::Stand stand = taper.stand(rules);
        most = std::max(most, length(stand.x - was, stand.y - was_y)), was = stand.x, was_y = stand.y;
        back = std::max(back, (rules.hero.x - stand.x) * std::cos(dir) + (rules.hero.y - stand.y) * std::sin(dir));
        const beyond::HeroMoment moment = taper.moment(rules);
        if (moment.act != beyond::HeroMoment::kSword) continue;
        least = std::min(least, moment.picture), highest = std::max(highest, moment.picture), aside = std::max(aside, std::fabs(moment.turned - turned));
    }
    if (is_hard) check(highest <= met && least < met && back > 2 && back < 6 && aside > 20, "it comes back and throws her" + how);
    else check(least >= met && highest > met && back < 0.1 && aside < 1, "it goes on" + how);
    check(most < 3, "without a jump, " + std::to_string(most) + how);
    check(taper.moment(rules).act == beyond::HeroMoment::kStand && length(was - rules.hero.x, was_y - rules.hero.y) < 0.1, "soon she stands where she is" + how);
}

}  // namespace

int main() {
    for (const double dir : {0.0, kPi / 2, kPi, -kPi / 2}) strikes(dir, true), strikes(dir, false);
    return beyond::result();
}
