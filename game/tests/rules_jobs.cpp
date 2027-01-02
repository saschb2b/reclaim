// Follow the miller and the shepherd from first light. The four sheep come only with green grass.
#include "play.h"

using namespace reclaim;
using beyond::check;

namespace {

Play start(bool wet, double wind) {
    Play g(3);
    g.start_heath(wet);
    g.hero.jar = false;
    g.blow(wind);
    g.clock = Rules::kDawn;
    g.put(286, 760);
    return g;
}

void round(bool wet, double wind) {
    auto g = start(wet, wind);
    const auto& t = g.people[2];
    const auto& j = g.people[3];
    g.run(30);
    const auto near = [](const Body& one, double x, double y) { return length(one.x - x, one.y - y); };
    std::printf("Water %d wind %.2f Jelle %.1f %.1f Tjark %.1f %.1f\n", wet, wind, j.x, j.y, t.x, t.y);
    check(j.hands() == (wet ? Person::kWatchesWheel : Person::kGreases) && near(j, 446, 957) < 16, "within reach of the axle, hands clear of a turning wheel");
    check(t.hands() == Person::kChecksFold && near(t, 352, 800) < 18, "he still looks in on dry ground");
    const auto gathered = [&] {
        if (g.sheep.size() != 4) return false;
        int apart = 0;
        for (const Sheep& s : g.sheep) {
            if (s.goes || near(s, kFold.x, kFold.y) > 76 || s.y < t.y + 10) return false;
            double closest = 80;
            for (const Sheep& other : g.sheep) if (&s != &other) {
                if (std::abs(turn(s.dir, other.dir)) < 0.4) return false;
                closest = std::min(closest, near(s, other.x, other.y));
            }
            if (closest < 22) return false;
            if (closest > 34) apart++;
        }
        return apart == 1;
    };
    check(wet ? gathered() : g.sheep.empty(), "the sheep sleep beside the camp once the pasture is green");
    g.run(23);
    if (wet) {
        check(near(t, 538, 770) < 18, "the shepherd goes ahead to pasture");
        for (const Sheep& s : g.sheep) check(near(s, s.home.x, s.home.y) < 30, "every sheep reaches its own patch");
        g.clock = Rules::kDawn - 1 + 152 / kDay;
        g.run(38);
        check(gathered() && near(t, 352, 800) < 18, "the four come back with him");
    }
    g.run(18);
    check(j.work == Person::kIdle && t.work == Person::kIdle && !j.walks && !t.walks, "the work is over before they gather at the fire");
}

void ask(int who) {
    auto g = start(false, 0);
    g.run(30);
    const auto& one = g.people[static_cast<size_t>(who)];
    g.put_near(one.x, one.y + 19);
    const double held = one.worked;
    g.press(button(&Input::act));
    g.run(0.5);
    check(g.saying.there() && g.saying.who == who && one.worked == held && !one.walks, "a question stops the job");
    check(g.wait(6, [&] { return one.worked > held; }), "then work goes on");
}

}  // namespace

int main() {
    for (bool wet : {false, true}) for (double wind : {0., kPi}) round(wet, wind);
    ask(2);
    ask(3);
    return beyond::result();
}
