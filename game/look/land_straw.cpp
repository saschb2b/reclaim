// The loose straw before her bench. It lies where the rules say that a step on it is loud, so what one sees there has to be true: a broom takes it away, and feet press it
// flat and push it apart. All its cards are there from the beginning (Undergrowth::plant_straw), and each of them is shown as long as enough lies in its cell.
#include <algorithm>
#include <cmath>

#include "game/look/land_model.h"

namespace reclaim {

using namespace beyond;

// Nobody may see straw where a step is quiet, so none of a card is there as soon as one of its ends would lie there. Where feet have been only a few stalks are left, and few
// from beside the track lie across it. But some always are, because a step there is still loud.
int LandModel::straw_at(const Rules& state, uint32_t middle, const Stalks& stalks) const {
    if (!is_straw(state, middle) || !is_straw(state, stalks.ends[0]) || !is_straw(state, stalks.ends[1])) return 0;
    int feet = trodden_[middle] ? 4 : 0;
    for (int side = 0; side < 2; side++) feet += (trodden_[stalks.halves[side]] ? 2 : 0) + (trodden_[stalks.ends[side]] ? 1 : 0);
    return std::max(kMostStraw - feet, 2);
}

bool LandModel::tread(const Rules& state) {
    bool is_new = false;
    const auto press = [&](const Body& who) {
        constexpr double kFoot = 6;
        state.land.each(who.x, who.y, kFoot, [&](int cell, double, double) {
            if (!is_straw(state, static_cast<uint32_t>(cell))) return;
            uint8_t& here = trodden_[static_cast<size_t>(cell)];
            is_new = is_new || !here, here = 1;
        });
    };
    press(state.hero);
    for (const Person& person : state.people) press(person);
    return is_new;
}

void LandModel::follow_straw(const Rules& state, const Rectangle& seen) {
    if (!land_.is_home || trodden_.size() != state.land.cells()) return;
    // Nearly always nothing has happened since the last picture, and then nobody has to look at a single card.
    const bool is_swept = swept_ != state.land.ground;
    if (is_swept) swept_ = state.land.ground;
    if (tread(state) || is_swept) for (Piece& piece : pieces_) piece.is_strewn = false;
    for (Piece& piece : pieces_) {
        if (piece.is_strewn || !piece.model || piece.left > seen.right || piece.top > seen.bottom || piece.left + piece.columns * kCell < seen.left || piece.top + piece.rows * kCell < seen.top) continue;
        piece.is_strewn = true;
        const bool is_in_props = !piece.places.empty();
        const int left = static_cast<int>(piece.left) / kCell, top = static_cast<int>(piece.top) / kCell;
        for (size_t i = 0; i < piece.stalks.size(); i++) {
            const Stalks& one = piece.stalks[i];
            const uint32_t middle = static_cast<uint32_t>((top + static_cast<int>(one.cell) / piece.columns) * land_.columns + left + static_cast<int>(one.cell) % piece.columns);
            const int much = straw_at(state, middle, one);
            if (!is_straw(state, middle)) trodden_[middle] = 0;
            if (piece.strewn[i] == much + 1) continue;
            Corner corner[4];
            std::copy_n(&piece.grass[one.card * 4], 4, corner);
            const double own = hash(static_cast<double>(corner[0].x), static_cast<double>(corner[0].y), 721);
            const auto is_there = [&](int of_it) { return own * kMostStraw < of_it; };
            const bool was_there = piece.strewn[i] == 0 || is_there(piece.strewn[i] - 1);
            piece.strewn[i] = static_cast<uint8_t>(much + 1);
            if (is_there(much) == was_there) continue;
            if (was_there) for (Corner& each : corner) each.v = Meadow::changed(Meadow::kGone, 0, each.v);
            graphics_.change_mesh(is_in_props ? piece.model->props_mesh : piece.model->meadow_mesh, is_in_props ? piece.places[one.card] : one.card, corner, 1);
        }
    }
}

// The ends of a card of stalks, as its corners say where it lies (kMeadowCorner). A few pixels may reach out of the straw.
void LandModel::find_ends(Stalks& stalks, const Corner& corner) const {
    constexpr double kOut = 2.5;
    const int size = static_cast<int>(corner.u);
    const double reach = std::max((size >> 6 & 127) / 8.0 * MeadowCard::kLongStalks / 2 - kOut, 0.0), turn = (size >> 13 & 63) / 63.0 * kTau;
    const auto cell_at = [&](double far) {
        const double x = static_cast<double>(corner.x) - std::sin(turn) * far, y = static_cast<double>(corner.y) + std::cos(turn) * far;
        return static_cast<uint32_t>(std::clamp(static_cast<int>(y / kCell), 0, land_.rows - 1) * land_.columns + std::clamp(static_cast<int>(x / kCell), 0, land_.columns - 1));
    };
    for (int side = 0; side < 2; side++) stalks.ends[side] = cell_at(side ? reach : -reach), stalks.halves[side] = cell_at((side ? 0.5 : -0.5) * reach);
}

}  // namespace reclaim
