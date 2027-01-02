// A bite must not put her on the far side of a wall, even if the ground there is clear.
#include "play.h"

using namespace reclaim;
using beyond::check;

namespace {

enum Barrier { kOpen, kWall, kWater, kEdge };

void bites(Barrier place) {
    Play g(1);
    g.start_heath();
    const double edge = place == kEdge ? g.land.width : 720;
    g.awake = place == kWater, g.wake = 1.5;
    g.land.each(edge, 700, 260, [&](int cell, double x, double) {
        const size_t i = static_cast<size_t>(cell);
        const bool strip = x >= edge && x < edge + kCell;
        g.land.solid[i] = strip && place == kWall;
        g.land.when[i] = 0;
        g.land.depth[i] = strip && place == kWater ? 1.f : 0.f;
    });

    int total = 0, wrong = 0, through = 0;
    for (double gap : {8, 16, 24, 32, 40, 48}) for (double far : {1, 5, 10, 14}) for (int side = 0; side < 8; side++) {
        const double x = edge - gap, a = kTau * side / 8;
        const double dx = std::cos(a), dy = std::sin(a);
        g.put(x, 700);
        g.hero.hp = kHearts, g.hero.immune = 0;
        check(g.hurt_hero(1, x - dx * far, 700 - dy * far), "the bite lands");
        const auto& h = g.hero;
        const bool beyond = place != kOpen && h.x + 5 >= edge;
        through += beyond || !g.fits(h.x, h.y, 5, Rules::kAsHero);
        const double moved = length(h.x - x, h.y - 700);
        const bool blocked = place != kOpen && x + 24 * dx + 5 >= edge;
        wrong += moved > 24.00001 || (!blocked && moved < 23.99999) ||
                 length(h.x - x - dx * moved, h.y - 700 - dy * moved) > 0.00001;
        total++;
    }
    const char* names[] = {"Open", "Wall", "Water", "Edge"};
    printf("%s. Unsafe %d/%d. Wrong distance or direction %d/%d.\n", names[place], through, total, wrong, total);
    check(!through && !wrong, "six steps along the first direction stop at the edge");
}
}  // namespace

int main() {
    for (Barrier place : {kOpen, kWall, kWater, kEdge}) bites(place);
    Play g(2);
    g.start_heath();
    g.put(320, 240);
    check(g.hurt_hero(1, 320, 240) && g.hero.x == 320 && g.hero.y == 240, "fire under her feet gives no direction");
    return beyond::result();
}
