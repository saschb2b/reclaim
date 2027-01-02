// How a corner of the land looks while the water comes back slowly: nothing of it changes outside of the time that it names, and it begins dry and ends green.
#include <algorithm>
#include <cmath>

#include "game/rules/coming.h"
#include "system_checks.h"

using beyond::check;
using namespace reclaim;

// How much darker the ground gets on one pixel, across the four lines at which the rules stop asking for the ditch, and where its damp ends. At the bank of the
// lake it does so for good reason.
double edge_of_damp(double days) {
    const auto wet = [&](double x, double y) {
        const double inside = bed_at(x, y);
        const Coming coming = coming_at(x, y);
        return wet_there({x, y, inside, coming.water, coming.green, low_at(x, y, inside)}, days);
    };
    double most = 0;
    const auto cross = [&](double x, double y, double across, double down) {
        if (std::fabs(water_at(x, y).inside) > 4) most = std::max(most, std::fabs(wet(x + across, y + down) - wet(x - across, y - down)));
    };
    for (const double x : {400, 740, 299, 865}) for (double y = 620; y < 1035; y += 4) cross(x, y, 0.5, 0);
    for (const double y : {725, 925, 617, 1035}) for (double x = 300; x < 865; x += 4) cross(x, y, 0, 0.5);
    return most;
}

int main() {
    double edge = 0;
    for (double days = 0.3; days < 1.4; days += 0.01) edge = std::max(edge, edge_of_damp(days));
    printf("The darkest step beside the ditch: %.3f\n", edge);
    check(edge < 0.1, "the damp around the ditch ends nowhere in a line");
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
