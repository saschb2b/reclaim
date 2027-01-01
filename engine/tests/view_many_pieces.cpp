// A land of our own has as many pieces as it is large. Loading asks Rills for one after the other until none is left, so it has to come to an end.
#include <cstdio>
#include <memory>
#include <string>

#include "draw_context.h"
#include "system_checks.h"
#include "view/rills.h"
#include "view/water.h"
#include "world/world.h"

using namespace beyond;

namespace beyond {
struct Engine {};  // No calls to the library.
}  // namespace beyond

namespace {

constexpr int kPieces = 40;  // more than it once kept

int prepare(Rills& rills) {
    int times = 0;
    while (times < 3 * kPieces && rills.prepare()) times++;
    return times;
}

void show(RoomModels& rooms) {
    for (int i = 0; i < kPieces; i++) {
        auto piece = std::make_unique<RoomModel>();
        piece->index = i, piece->floor = kOwnLand;
        piece->props.width = piece->props.height = 1;
        piece->props.cells.resize(2);
        rooms.show(std::move(piece));
    }
}

void test_loading(Drawing& drawing) {
    Game game;
    Memory memory;
    Engine engine;
    Scripts scripts(memory, engine);
    World world(game, memory, scripts, drawing);
    RoomModels rooms(world, drawing.graphics);
    rooms.settle(kOwnLand);
    ShaderSet shaders(drawing.graphics);
    shaders.choose(Quality::kSmallest);
    Rills rills(drawing.graphics, shaders, rooms);
    show(rooms);
    check_same(prepare(rills), kPieces, "each piece is prepared once, and then it ends");
    check_same(prepare(rills), 0, "nothing is left to do");

    rooms.renew(*rooms.find_own(7));
    check_same(prepare(rills), 1, "a piece that has changed is the only one that is made again");
    check_same(rills.count(), kPieces, "and what it had before is gone");

    rooms.clear();
    rooms.settle(kOwnLand);
    show(rooms);
    check_same(prepare(rills), kPieces, "another land is prepared as well");
    check_same(rills.count(), kPieces, "and the first one is forgotten");
    rills.close();
    rooms.clear();
}

}  // namespace

int main() {
    if (!test::open_context(64, 64, false)) return 1;
    {
        Drawing drawing;
        std::string error;
        if (!drawing.graphics.start(test::find, error)) return printf("%s\n", error.c_str()), 1;
        test_loading(drawing);
        drawing.graphics.stop();
    }
    test::close_context();
    return result();
}
