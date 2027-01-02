// How a corner of the land looks while the water comes back slowly: nothing of it changes outside of the time that it names, and it begins dry and ends green.
#include <algorithm>
#include <cmath>

#include "game/rules/coming.h"
#include "system_checks.h"

using beyond::check;
using namespace reclaim;

int main() {
    double jump = 0;
    int corners = 0;
    bool rests = true, begins = true, ends = true;
    for (double y = 0; y < 1400; y += 32) {
        for (double x = 0; x < 1900; x += 32) {
            const Coming coming = coming_at(x, y);
            for (const double low : {0.0, 0.5, 1.0}) {
                const LandCorner at{x, y, water_at(x, y).inside, coming.water, coming.green, low};
                const Span wet = wet_time(at), green = green_time(at);
                corners++;
                begins &= wet_there(at, 0) == 0 && green_there(at, 0) == 0;
                ends &= green.last > 5 || green_there(at, green.last + 1e-6) == 1;
                for (double days = 0; days < 6; days += 0.013) {
                    const double now = wet_there(at, days), then = green_there(at, days);
                    rests &= days >= wet.first || now == 0, rests &= days <= wet.last || std::fabs(now - wet_there(at, 9)) < 1e-9;
                    rests &= days >= green.first || then == 0, rests &= days <= green.last || then == 1;
                    if (at.inside < -2) jump = std::max(jump, green_there(at, days + 0.013) - then);
                }
            }
        }
    }
    check(corners > 5000, "all over the land");
    check(begins, "before the stone is lifted all of it is dry");
    check(rests, "outside of its time nothing of a corner changes");
    check(ends, "and after it all of it is awake");
    check(jump < 0.06, "no place turns green at once");
    return beyond::result();
}
