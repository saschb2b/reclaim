// Her house: one walks in and out by the door in the lee, what stands in there is in the way, and the wind stays outside.
#include "play.h"

using namespace reclaim;
using beyond::check;

namespace {

struct House : Play {
    // In the autumn nobody says when one may go in.
    House() : Play(1) {
        start_home();
        cut = {};
        autumn = true, story.at = 9;
        people.clear();
        put(Indoors::door(1).x + 6, Indoors::door(1).y);
        run(0.1);
    }
    bool has_room(double x, double y) const { return fits(kHouse.x + x, Indoors::kFront + y, 5, kAsHero); }
};

void doors() {
    House g;
    for (const bool lee_is_east : {false, true, false}) {
        g.blow(lee_is_east ? 0 : kPi);
        g.run(0.1);
        check(Indoors::is_open(g.land, lee_is_east) && !Indoors::is_open(g.land, !lee_is_east), "only the door in the lee is open");
    }
    g.start_home();
    g.cut = {};
    g.run(0.1);
    check(Indoors::is_open(g.land, 0) && !Indoors::is_open(g.land, 1), "and it is open from the first moment on");
    g.put(Indoors::door(0).x - 6, Indoors::door(0).y);
    check(g.wait(3, [&] { return g.indoors.much == 1; }, {1, 0}) && g.story.at == 0 && !g.cut.on(), "whoever wants to goes in, and nothing else happens");
}

void in_and_out() {
    House g;
    g.blow(0);
    g.run(0.1);
    const Point floor = Indoors::at(0, -32);
    check(g.underfoot(floor.x, floor.y) == Footing::kBoards, "boards underfoot even when leaves lie in the yard");
    // A step into the doorway and back again, as often as one likes
    const Input west{-1, 0}, east{1, 0};
    for (int i = 0; i < 4; i++) {
        double before = g.indoors.much;
        check(g.wait(2, [&] { return g.indoors.much > 0.4; }, west), "one goes in by the door");
        for (int step = 0; step < 90 && g.indoors.much > 0; step++) {
            before = g.indoors.much;
            g.press(east);
            check(std::fabs(g.indoors.much - before) < 0.05, "what one sees never jumps");
        }
        check(g.indoors.much == 0 && !g.cut.on(), "and is out again");
    }
    // On the stone the roof opens for whoever comes, and for nobody who only stands there.
    g.put(Indoors::door(1).x + 4, Indoors::door(1).y);
    g.run(1);
    check(g.indoors.much == 0, "nobody opens the roof by standing before the door");
    g.press(west), g.press(west);
    check(g.indoors.much > 0 && !Indoors::has(g.hero.x, g.hero.y), "it opens before one is below it");
    // With both doors open there is a way from one to the other, and she does not get caught in a door that shuts.
    g.run(0.8, west);
    g.blow(kPi);
    check(g.wait(8, [&] { return g.hero.x < Indoors::door(0).x; }, west), "in by one door and out by the other");
    check(g.wait(1, [&] { return g.indoors.much == 0; }), "outside");
}

void things() {
    House g;
    for (const Indoors::Box& box : Indoors::kBoxes) check(!g.has_room((box.left + box.right) / 2, (box.back + box.front) / 2), "nobody walks through what stands there");
    for (double x = -Indoors::kHalf + 22; x <= Indoors::kHalf - 22; x += 4) {
        check(g.has_room(x, -22) && g.has_room(x, -34), "two people pass each other between the doors");
    }
    for (const auto& bed : Indoors::kBeds) check(g.has_room((bed[0] + bed[1]) / 2, -58), "one gets to each bed");
    check(g.has_room(-16, -48) && g.has_room(-60, -50) && g.has_room(25, -44), "and to the fire, the table and the place beside her chair");
}

void still_air() {
    House g;
    for (const double way : {0.0, 1.0, kPi, 4.5}) {
        g.blow(way);
        for (double x = -70; x <= 70; x += 20) check(g.gust(kHouse.x + x, Indoors::kFront - 30) == 0, "the wind stays outside");
    }
    check(g.gust(560, 300) > 0.3, "where it blows");
}

}  // namespace

int main() {
    doors();
    in_and_out();
    things();
    still_air();
    return beyond::result();
}
