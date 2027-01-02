// What grows on a piece of the land: where it stands, how high, and when the water brings it or takes it (land_model.h).
#include <algorithm>
#include <cmath>
#include <numeric>

#include "game/look/her_room.h"
#include "game/look/land_model.h"
#include "game/look/things.h"
#include "game/look/undergrowth.h"
#include "game/rules/coming.h"

namespace reclaim {

using namespace beyond;

void LandModel::plant(Piece& piece, RoomModel& model) {
    using U = Undergrowth;
    Planter planter(piece.top, piece.rows * kCell);
    U(land_, *cover_, static_cast<int>(piece.left) / kCell, static_cast<int>(piece.top) / kCell, piece.columns, piece.rows, piece.bed).plant(planter);
    model.meadow = planter.take();
    const bool leaves = rooms_.has_leaves();
    std::vector<const Thing*> ledges;
    for (const Thing& thing : land_.things) {
        const double wide = std::fabs(thing.r) + (thing.kind == Thing::kBank ? 10 : 0);
        if ((thing.kind == Thing::kLedge || thing.kind == Thing::kBank) && thing.x + wide > piece.left && thing.x - wide < piece.left + piece.columns * kCell) ledges.push_back(&thing);
    }
    // The ground is raised a little where something grows, and all of it stands on that.
    piece.raised.clear();
    for (int row = 0; row <= piece.rows; row++) for (int column = 0; column <= piece.columns; column++) piece.raised.push_back(static_cast<float>(cover_->raises(cover_->at(piece.left + column * kCell, piece.top + row * kCell))));
    model.meadow.take_out([&](const Corner& root) {  // Nothing grows out of a stone, or on her floor.
        const double x = static_cast<double>(root.x), y = static_cast<double>(root.y);
        if ((land_.is_home && Floor::has(x, y)) || land_.boards.carry(x, y)) return true;
        return cover_->is_stone(x, y) || std::any_of(ledges.begin(), ledges.end(), [&](const Thing* ledge) { return turf_over(land_, *ledge, x, y) == -2; });
    });
    piece.grass = model.meadow.corners;

    // Which of them wait for the water, and in which cell each stands that can burn
    const size_t cells = static_cast<size_t>(piece.columns * piece.rows);
    const auto cell_at = [&](double x, double y) {
        return static_cast<uint32_t>(std::clamp(static_cast<int>((y - piece.top) / kCell), 0, piece.rows - 1) * piece.columns + std::clamp(static_cast<int>((x - piece.left) / kCell), 0, piece.columns - 1));
    };
    const auto is_stalks = [](const Corner& corner) { return (corner.colour >> 24 & 7) == static_cast<uint32_t>(MeadowCard::kFrond) && corner.colour >> 29 == static_cast<uint32_t>(MeadowCard::kStalks - 1); };
    piece.stalks.clear();
    std::vector<uint32_t> cell_of(piece.grass.size() / 4, ~0u);
    piece.starts.assign(cells + 1, 0);
    for (size_t card = 0; card < cell_of.size(); card++) {
        Corner* const corner = &piece.grass[card * 4];
        const double at_x = static_cast<double>(corner->x), at_y = static_cast<double>(corner->y);
        const float grows = corner->z;
        double high = land_.height_at(at_x, at_y) + at_corner(piece.raised, piece, at_x, at_y);
        const double over = std::accumulate(ledges.begin(), ledges.end(), -1.0, [&](double most, const Thing* ledge) { return std::max(most, turf_over(land_, *ledge, at_x, at_y)); });
        const bool is_on_rock = over > high && !leaves;
        high = std::max(high, over);
        const float ground = static_cast<float>(high);
        for (int i = 0; i < 4; i++) corner[i].z = ground;
        if (is_stalks(*corner)) {
            Stalks stalks;
            stalks.cell = cell_at(at_x, at_y), stalks.card = static_cast<uint32_t>(card);
            find_ends(stalks, *corner);
            piece.stalks.push_back(stalks);
            continue;
        }
        if (grows < U::kIsDry / 2) {
            for (int i = 0; i < 4 && is_on_rock; i++) corner[i].v -= Meadow::kOnRock;
            continue;
        }
        const bool is_awake = grows > (U::kIsDry + U::kIsAwake) / 2;
        const double x = static_cast<double>(corner->x), y = static_cast<double>(corner->y);
        Meadow::Growing how = is_awake ? Meadow::kComes : Meadow::kGoes;
        double when = std::max(at_corner(piece.when, piece, x, y) + 0.05 * hash(x, y, 44), 0.0);
        if (land_.comes_slowly) {
            const int kind = static_cast<int>(corner->colour >> 24 & 7);
            const double own = hash(x, y, 44), water = at_corner(piece.when, piece, x, y), green = at_corner(piece.green, piece, x, y);
            // One kind after the other: grass, what lies low, clover, ferns, and flowers at last
            constexpr struct { double from, over; } kTurn[] = {{0.30, 0.45}, {1.75, 0.9}, {0.5, 0.6}, {0.7, 0.7}, {1.7, 0.8}, {0.35, 0.7}, {0, 0}, {0, 0.55}};
            if (grows > (U::kIsTaken + U::kIsShoot) / 2) how = Meadow::kComes, when = green - 0.06 + 0.12 * own;
            else if (grows > (U::kIsLeft + U::kIsTaken) / 2) how = Meadow::kPasses, when = water + 0.001 * own;
            else if (grows > (U::kIsAwake + U::kIsLeft) / 2) how = Meadow::kLands, when = water + 0.003;
            else if (is_awake) when = at_corner(piece.inside, piece, x, y) > 0 ? green + 0.65 + 0.35 * own : green + kTurn[kind].from + kTurn[kind].over * own;  // Reed has to come up from below the water.
            else when = at_corner(piece.bed, piece, x, y) > -3 ? water + 0.01 * own : green + (own < 0.36 ? 0.1 : 0.7 + 1.2 * own);  // The night's rain lays a third of the straw flat. The rest stays until the green is higher.
            // Where the lake has left its reed, some of it stands dead and the rest is gone. Right at the old shore a little still finds water.
            if (const double bed = at_corner(piece.bed, piece, x, y); land_.shores_lost && at_corner(piece.inside, piece, x, y) < 0.5 && land_.reed[static_cast<size_t>(land_.at(x, y))] > 0) {
                const bool is_dead = smooth(-12, 1, bed) > hash(x, y, 46);
                if (is_awake && kind == MeadowCard::kBlades && is_dead) when = kNeverComes;
                if (!is_awake && kind == MeadowCard::kStraw && is_dead && hash(x, y, 47) < 0.55) when = kNeverComes;
            }
            when = std::min(when, kNeverComes);
        }
        // In the pictures of the lighter qualities straw is greener than the straw of the others.
        const bool is_straw = (corner->colour >> 24 & 7) == static_cast<uint32_t>(MeadowCard::kStraw);
        for (int i = 0; i < 4 && is_straw && !leaves; i++) corner[i].colour = (corner[i].colour & ~0xffu) | std::min(corner[i].colour & 0xffu, 20u);
        for (int i = 0; i < 4; i++) corner[i].v = leaves ? Meadow::growing(how, when, false) : Meadow::growing(how, when, corner[i].v) - (is_on_rock ? Meadow::kOnRock : 0);
        const uint32_t cell = cell_at(x, y);
        cell_of[card] = cell;
        piece.starts[cell + 1]++;
    }
    for (size_t i = 0; i < cells; i++) piece.starts[i + 1] += piece.starts[i];
    piece.cards.resize(piece.starts[cells]);
    std::vector<uint32_t> next = piece.starts;
    for (size_t card = 0; card < cell_of.size(); card++) if (cell_of[card] != ~0u) piece.cards[next[cell_of[card]]++] = static_cast<uint32_t>(card);
    piece.singed.assign(piece.cards.size(), 0);
    std::sort(piece.stalks.begin(), piece.stalks.end(), [](const Stalks& a, const Stalks& b) { return a.cell != b.cell ? a.cell < b.cell : a.card < b.card; });
    piece.strewn.assign(piece.stalks.size(), 0), piece.is_strewn = false;
    model.meadow.corners = piece.grass;
}

}  // namespace reclaim
