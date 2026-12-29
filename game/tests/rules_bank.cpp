// A bank breaks off on one side. Its edge is the line between seen and not seen, and she can lean on that.
#include "game/rules/bank.h"
#include "play.h"

using namespace reclaim;
using beyond::check;

int main() {
    Play g(1);
    g.start_heath();
    Land& land = g.land;
    const auto clear = [&] {
        land.high.clear(), land.things.clear();
        std::fill(land.solid.begin(), land.solid.end(), static_cast<uint8_t>(kFree));
        std::fill(land.ground.begin(), land.ground.end(), Ground::kGrass);
    };
    const auto sees = [&](Point from, Point to) {
        Body a, b;
        a.x = from.x, a.y = from.y, b.x = to.x, b.y = to.y;
        check(g.is_in_view(a, b) == g.is_in_view(b, a), "whoever sees somebody is seen");
        return g.is_in_view(a, b);
    };
    for (const bool to_west : {false, true}) {
        clear();
        // It falls off on the left hand of whoever walks along it.
        Bank bank{{{800, 330}, {800, 700}}};
        if (to_west) std::swap(bank.line[0], bank.line[1]);
        add_bank(land, bank);
        const double out = to_west ? -1 : 1;
        for (double y = 430; y <= 600; y += 17) {
            double edge = 0, least = 1e9;
            for (const Lip& lip : lip_of(bank)) {
                if (std::fabs(lip.at.y - y) < least) least = std::fabs(lip.at.y - y), edge = lip.at.x;
            }
            const Point guard{edge + out * 60, y};
            check(!sees(guard, {edge - out * 24, y}), "behind the edge nobody sees her from below");
            check(sees(guard, {edge + out * 16, y}), "before it she is seen");
            // Far enough from it that the next nose of the edge does not count
            check(land.height_at(edge - out * 14, y) > 14, "it is higher than the eyes of the pack");
            check(land.height_at(edge + out * 24, y) < 3, "and its foot is as low as the land");
        }
        // The way up is on its other side: from there she walks to the edge, and no further.
        check(!land.steep_at(800 - out * 40, 515), "one can walk up behind it");
        check(land.steep_at(800 + out * 4, 515), "it is too steep before it");
    }

    // Too steep is not the same as a rock.
    clear();
    land.solid[static_cast<size_t>(land.at(400, 400))] = kThere;
    check(!land.steep_at(400, 400) && !land.steep_at(-50, 400) && !land.steep_at(420, 400), "a rock, free ground and the land beyond the edge are not steep");
    return beyond::result();
}
