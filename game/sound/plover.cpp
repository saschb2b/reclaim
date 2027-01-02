#include "game/sound/plover.h"

#include "game/sound/tools.h"

namespace reclaim {

namespace {
struct At { double t, hertz, loud; };  // A note goes through these, smoothly.
using Note = std::vector<At>;

double way(double from, double to, double part, bool by_steps) { return by_steps ? from * std::pow(to / from, part) : from + (to - from) * part; }
double along(const Note& note, double t, double At::*what, bool by_steps) {
    for (size_t i = 1; i < note.size(); i++) if (t <= note[i].t) return way(note[i - 1].*what, note[i].*what, soft(note[i - 1].t, note[i].t, t), by_steps);
    return 0;
}

// Real chicks let the tone fall when they are afraid and swing it up when all is well, so nobody has to learn that.
std::vector<Note> notes(SmallOne::Call call) {
    switch (call) {
    case SmallOne::kFoundYou:  // three quick notes, each begins higher, and the last one sinks into rest
        return {{{0, 2500, 0}, {.02, 2900, .6}, {.06, 3350, .7}, {.10, 3500, 0}}, {{.15, 2800, 0}, {.17, 3250, .8}, {.215, 3800, .9}, {.26, 3950, 0}}, {{.32, 3300, 0}, {.345, 3950, 1}, {.42, 3800, .8}, {.56, 2950, .35}, {.64, 2750, 0}}};
    case SmallOne::kSeesIt:    // a short one, and one that climbs and stays up, like a question
        return {{{0, 2900, 0}, {.012, 3150, .55}, {.045, 3250, .6}, {.075, 3050, 0}}, {{.15, 2850, 0}, {.17, 3000, .8}, {.25, 3300, 1}, {.33, 4050, .9}, {.40, 4250, 0}}};
    case SmallOne::kIsAfraid:  // both fall from as high as it can get, and the second one falls further
        return {{{0, 4250, 0}, {.008, 4300, .9}, {.05, 3850, .8}, {.09, 3300, 0}}, {{.15, 4350, 0}, {.16, 4400, 1}, {.25, 3900, .9}, {.40, 2850, .5}, {.48, 2500, 0}}};
    case SmallOne::kIsWell:    // a small low twitter. Each note swings up, and each is softer.
        return {{{0, 2450, 0}, {.03, 2550, .9}, {.07, 2900, .6}, {.10, 3000, 0}}, {{.19, 2500, 0}, {.22, 2600, 1}, {.26, 3000, .6}, {.29, 3100, 0}}, {{.37, 2450, 0}, {.40, 2550, .7}, {.44, 2850, .4}, {.47, 2950, 0}}, {{.60, 2400, 0}, {.64, 2450, .5}, {.69, 2650, .25}, {.73, 2700, 0}}};
    default:                   // one note that is pressed upwards, and lets go
        return {{{0, 2450, 0}, {.05, 2500, .6}, {.20, 2780, 1}, {.27, 3150, .7}, {.35, 2550, 0}}};
    }
}
}  // namespace

Wave plover(SmallOne::Call call, int k) {
    Rolls rolls(static_cast<uint32_t>(1500 + 10 * call + k));
    Wave to = shot(0.90);
    constexpr double kBegins = 0.03;
    const double own = rolls.between(0.97, 1.03), sways = call == SmallOne::kHeaves ? 0.014 : 0.004;  // Whoever pulls trembles.
    double turn = 0, sway = rolls.between(0, kTurn);
    for (const Note& note : notes(call)) {
        for (size_t i = static_cast<size_t>((kBegins + note.front().t) * kRate); i < to.size(); i++) {
            const double t = at_time(i) - kBegins;
            if (t > note.back().t) break;
            sway += kTurn * 27 / kRate, turn += kTurn * own * along(note, t, &At::hertz, true) * (1 + sways * std::sin(sway)) / kRate;
            to[i] += static_cast<float>(along(note, t, &At::loud, false) * (std::sin(turn) + 0.05 * std::sin(2 * turn + 0.5) + 0.015 * std::sin(3 * turn + 1.1)));
        }
    }
    float most = 0;
    for (const float one : to) most = std::max(most, std::fabs(one));
    for (float& one : to) one *= 0.5f / most;
    return to;
}

}  // namespace reclaim
