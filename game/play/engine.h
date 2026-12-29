// The small part of the engine that the land needs, for both play and still pictures.
#pragma once

#include "script/memory.h"
#include "script/scripts.h"
#include "world/world.h"

namespace beyond {
// What the engine's picture asks about a game. There is none here: no scripts, no rooms, no instances.
struct Engine {
    Engine(Game the_game, Drawing& drawing) : game(std::move(the_game)), scripts(memory, *this), world(game, memory, scripts, drawing) {}
    Game game;
    Memory memory;
    Scripts scripts;
    World world;
};
inline Game make_game() {
    Game game;
    game.general.name = "reclaim";
    game.general.display_name = "Reclaim";
    game.general.steps_per_second = 60;
    Game::Texture page;
    page.width = page.height = 64;
    page.patches.push_back({0, 0, Pixels{64, 64, std::vector<uint8_t>(64 * 64 * 4, 255)}});
    game.textures.push_back(page);
    return game;
}

}  // namespace beyond
