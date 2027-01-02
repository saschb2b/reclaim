// The loose straw before her bench. It lies where the rules say that a step on it is loud, so what one sees there has to be true: a broom takes it away, and feet press it
// flat and push it apart. All its cards are there from the beginning (Undergrowth::plant_straw), and each of them is shown as long as enough lies in its cell.
#include <algorithm>
#include <cmath>

#include "game/look/land_model.h"

namespace reclaim {

using namespace beyond;

int LandModel::straw_at(const Rules& state, int column, int row) const {
    const auto lies = [&](int c, int r) { return c >= 0 && r >= 0 && c < land_.columns && r < land_.rows && state.land.ground[static_cast<size_t>(r * land_.columns + c)] == Ground::kStraw; };
    if (!lies(column, row)) return 0;
    int around = 0;
    for (int down = -1; down <= 1; down++) for (int across = -1; across <= 1; across++) around += lies(column + across, row + down);
    // It gets a little thinner at its edge, but there is no cell that is loud and looks bare.
    const double much = 0.55 + 0.45 * smooth(4, 9, around), left = trodden_[static_cast<size_t>(row * land_.columns + column)] ? 0.40 : 1;
    return std::max(1, static_cast<int>(std::lround(much * left * kMostStraw)));
}

void LandModel::tread(const Rules& state) {
    const auto press = [&](const Body& who) {
        constexpr double kFoot = 5;
        state.land.each(who.x, who.y, kFoot, [&](int cell, double, double) { trodden_[static_cast<size_t>(cell)] = 1; });
    };
    if (state.hero.moves) press(state.hero);
    for (const Person& person : state.people) if (!person.seat) press(person);
}

void LandModel::follow_straw(const Rules& state, const Rectangle& seen) {
    if (!land_.is_home || trodden_.size() != state.land.cells()) return;
    tread(state);
    // Where a broom has been, or nothing lies any more, new straw will lie as the wind has left it.
    for (Piece& piece : pieces_) {
        if (!piece.model || piece.left > seen.right || piece.top > seen.bottom || piece.left + piece.columns * kCell < seen.left || piece.top + piece.rows * kCell < seen.top) continue;
        const bool is_in_props = !piece.places.empty();
        const int left = static_cast<int>(piece.left) / kCell, top = static_cast<int>(piece.top) / kCell;
        uint32_t cell = ~0u;
        int much = 0;
        for (size_t i = 0; i < piece.stalks.size(); i++) {
            const Stalks& one = piece.stalks[i];
            if (one.cell != cell) {
                cell = one.cell;
                const int column = left + static_cast<int>(cell) % piece.columns, row = top + static_cast<int>(cell) / piece.columns;
                much = straw_at(state, column, row);
                if (much == 0) trodden_[static_cast<size_t>(row * land_.columns + column)] = 0;
            }
            if (piece.strewn[i] == much + 1) continue;
            Corner corner[4];
            std::copy_n(&piece.grass[one.card * 4], 4, corner);
            const double own = hash(static_cast<double>(corner[0].x), static_cast<double>(corner[0].y), 720);
            const auto is_there = [&](int lies) { return own * kMostStraw < lies; };
            const bool was_there = piece.strewn[i] == 0 || is_there(piece.strewn[i] - 1);
            piece.strewn[i] = static_cast<uint8_t>(much + 1);
            if (is_there(much) == was_there) continue;
            if (was_there) for (Corner& each : corner) each.v = Meadow::changed(Meadow::kGone, 0, each.v);
            graphics_.change_mesh(is_in_props ? piece.model->props_mesh : piece.model->meadow_mesh, is_in_props ? piece.places[one.card] : one.card, corner, 1);
        }
    }
}

}  // namespace reclaim
