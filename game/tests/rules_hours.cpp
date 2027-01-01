// Leave the pack alone for two days. At four hours try the same approaches on copies of that moment.
#include "play.h"

using namespace reclaim;
using beyond::check;

namespace {

constexpr double kHours[] = {0.14, 0.30, 0.56, 0.75};
constexpr const char* kNames[] = {"Morning", "Noon", "Dusk", "Night"};
constexpr const char* kWays[] = {"Straight", "Flank", "Throw", "Wide throw"};
constexpr int kCount = std::size(kWays);
constexpr Point kSides[] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};

bool pass(Play g, Point side, int way) {
    const double x = kSpring.x, y = 345;
    g.put_near(x + side.x * 260, y + side.y * 260);
    if (way) {
        const double angle = side.x < 0 ? 0.52 : 0.46;
        const double a = std::atan2(-side.y, -side.x) - angle;
        Input aim{std::cos(a), std::sin(a)};
        aim.stone = way >= 2;
        g.press(aim);
        g.run(1.3);
        // Give the pack two more cells of room on the loud ground.
        const double cross = (side.x < 0 ? 63 : 75) + (way == 3 ? 2 * kCell : 0);
        if (g.hunted() || !g.walk(x + side.x * 115 + side.y * cross, y + side.y * 115 - side.x * cross, false, true, 8)) return false;
    }
    if (!g.walk(x, y, false, true, 10)) return false;
    g.wait(4.5, [&] { return g.awake || g.hunted(); }, button(&Input::hold));
    return g.awake;
}

void hours() {
    int score[2][4][kCount][4]{};
    int both[4][kCount][4]{};
    for (int seed = 1; seed <= 20; seed++) {
        bool first[4][kCount][4]{};
        Play g(31 * seed);
        g.start_heath();
        for (int day = 0; day < 2; day++) for (int hour = 0; hour < 4; hour++) {
            const double until = kHours[hour] - g.clock;
            g.run((until < 0 ? 1 + until : until) * kDay);
            for (int way = 0; way < kCount; way++) for (int side = 0; side < 4; side++) {
                const bool laid = pass(g, kSides[side], way);
                score[day][hour][way][side] += laid;
                if (!day) first[hour][way][side] = laid;
                else both[hour][way][side] += laid && first[hour][way][side];
            }
        }
    }
    for (int hour = 0; hour < 4; hour++) {
        int open = 0;
        for (int side = 0; side < 4; side++) {
            // Call a way open if the same walk works at least five times on each day.
            bool works = false;
            for (int way = 0; way < kCount; way++) works |= score[0][hour][way][side] >= 5 && score[1][hour][way][side] >= 5;
            open += works;
        }
        check(hour < 2 ? open < 4 : open == 4, std::string(kNames[hour]) + " reflects who is still at the stone");
        for (int way = 0; way < kCount; way++) {
            printf("%s %s. N E S W, day one, two, both", kNames[hour], kWays[way]);
            for (int side = 0; side < 4; side++) {
                printf(" | %2d %2d %2d", score[0][hour][way][side], score[1][hour][way][side], both[hour][way][side]);
            }
            printf("\n");
        }
    }
}
}  // namespace

int main() {
    hours();
    return beyond::result();
}
