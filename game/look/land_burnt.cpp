// What fire leaves of the land that one sees. The rules burn whole cells, but nobody should see those: each tuft burns for itself, from brown over black to nothing, and at the
// rim some stay half burnt. The soot on the ground ends in rags.
#include <algorithm>
#include <cmath>

#include "game/look/land_model.h"

namespace reclaim {

using namespace beyond;

namespace {

constexpr int kSteps = 12;           // in which a tuft burns. After the last one nothing of it is left.
constexpr int kStub = 10;            // One of a few stays as a black stub.
constexpr double kFresh = 0.6;       // As long as so much of the ash is there no grass has come back.
constexpr double kBare = 0.35, kFull = 0.7;  // of the grass of a cell: up to here nobody sees any, and from there on all of it
constexpr uint32_t kBlack = 0x181c22, kBrown = 0x1c3048, kGrey = 0x666c70;  // blue, green and red

uint32_t blend(uint32_t a, uint32_t b, double part) {
    uint32_t sum = 0;
    for (int shift = 0; shift < 24; shift += 8) sum |= static_cast<uint32_t>(std::lround(lerp(a >> shift & 255, b >> shift & 255, part))) << shift;
    return sum;
}

}  // namespace

LandModel::Burnt LandModel::burnt_at(const Rules& state, int column, int row) const {
    if (column < 0 || row < 0 || column >= land_.columns || row >= land_.rows) return {};
    const size_t cell = static_cast<size_t>(row * land_.columns + column);
    const double burns = static_cast<double>(state.fire[cell]), ash = static_cast<double>(state.ash[cell]), full = static_cast<double>(first_.land.full[cell]), grass = static_cast<double>(state.land.grass[cell]);
    Burnt burnt;
    burnt.is_fresh = burns > 0 || ash > kFresh;
    burnt.has_grass = full > 0;
    if (burns > 0) {
        const double eaten = 1 - smooth(0.10, 1.35, burns);
        burnt.soot = std::max(ash, 0.9 * eaten), burnt.grass = eaten;
    } else {
        burnt.soot = ash;
        if (full > 0 && grass < kFull * full) burnt.grass = ash > kFresh ? 1 : 1 - smooth(kBare, kFull, grass / full);
    }
    return burnt;
}

// The number of the step in which the tuft with these corners is, from 0 to kSteps
int LandModel::burnt_step(const Rules& state, const Corner& root) const {
    const double x = static_cast<double>(root.x), y = static_cast<double>(root.y), across = x / kCell - 0.5, down = y / kCell - 0.5;
    const int column = static_cast<int>(std::floor(across)), row = static_cast<int>(std::floor(down));
    double sum = 0, all = 0;
    bool is_fresh = false;
    for (int i = 0; i < 4; i++) {
        const Burnt one = burnt_at(state, column + i % 2, row + i / 2);
        if (!one.has_grass) continue;  // A path does not burn, and what stands beside it does.
        const double weight = (i % 2 ? across - column : 1 - across + column) * (i / 2 ? down - row : 1 - down + row);
        sum += weight * one.grass, all += weight, is_fresh |= one.is_fresh;
    }
    if (sum <= 0 || all <= 0) return 0;
    const double much = sum / all, own = hash(x, y, 45);
    if (!is_fresh) return much > 0.25 + 0.5 * own ? kSteps : 0;  // They come back one after the other.
    const double burnt = clamp(much + (own - 0.5) * 2.6 * much * (1 - much), 0, 1);
    const int step = static_cast<int>(std::lround(burnt * kSteps));
    return hash(x, y, 46) < 0.12 ? std::min(step, kStub) : step;
}

void LandModel::prepare_burnt(Piece& piece) {
    const int wide = piece.columns * kFine, tall = piece.rows * kFine;
    const size_t many = static_cast<size_t>(wide * tall);
    piece.grain.resize(many), piece.soot.assign(many, kBrown);
    piece.burnt.assign(static_cast<size_t>((piece.columns + 2) * (piece.rows + 2)), 0);
    for (int row = 0; row < tall; row++) {
        for (int column = 0; column < wide; column++) {
            const double x = piece.left + (column + 0.5) * kCell / kFine, y = piece.top + (row + 0.5) * kCell / kFine;
            piece.grain[static_cast<size_t>(row * wide + column)] = static_cast<uint8_t>(clamp(0.62 * noise(x / 11, y / 8, 47) + 0.38 * noise(x / 3.4, y / 2.6, 48), 0, 1) * 255);
        }
    }
    piece.ash = graphics_.add_empty_texture(wide, tall, false);
    graphics_.fill_texture(piece.ash, 0, tall, piece.soot.data());
}

void LandModel::blacken(const Rules& state, Piece& piece, int column, int row) {
    const int left = static_cast<int>(piece.left) / kCell + column, top = static_cast<int>(piece.top) / kCell + row;
    double around[3][3];
    for (int r = 0; r < 3; r++) for (int c = 0; c < 3; c++) around[r][c] = burnt_at(state, left + c - 1, top + r - 1).soot;
    for (int i = 0; i < kFine * kFine; i++) {
        const double x = (i % kFine + 0.5) / kFine + 0.5, y = (i / kFine + 0.5) / kFine + 0.5;  // from the middle of the first of them, in cells
        const int c = static_cast<int>(x), r = static_cast<int>(y);
        const double much = lerp(lerp(around[r][c], around[r][c + 1], x - c), lerp(around[r + 1][c], around[r + 1][c + 1], x - c), y - r);
        const size_t at = static_cast<size_t>((row * kFine + i / kFine) * piece.columns * kFine + column * kFine + i % kFine);
        // Where the grain is high it needs more, so the border is ragged, and later the ash goes in patches.
        const double grain = static_cast<double>(piece.grain[at]) / 255, least = clamp(1.5 * grain - 0.35, 0, 0.75), there = clamp((much - least) / (1 - least), 0, 1);
        const uint32_t colour = blend(blend(kBrown, kBlack, smooth(0.10, 0.55, there)), kGrey, 0.5 * smooth(0.60, 0.80, grain) * there);
        piece.soot[at] = colour | static_cast<uint32_t>(std::lround(there * (218 - 50 * grain))) << 24;
    }
}

void LandModel::singe(const Rules& state, Piece& piece, int column, int row) {
    const bool is_in_props = !piece.places.empty();
    const size_t cell = static_cast<size_t>(row * piece.columns + column);
    const double wake = state.awake ? state.wake : -1;
    for (uint32_t i = piece.starts[cell]; i < piece.starts[cell + 1]; i++) {
        const uint32_t card = piece.cards[i];
        Corner corner[4];
        std::copy_n(&piece.grass[card * 4], 4, corner);
        int step = burnt_step(state, corner[0]);
        // One that waits for the water, or has gone with it, is not there to burn.
        float when = 0;
        const Meadow::Growing how = Meadow::growing_of(corner[0].v, when);
        if (step < kSteps && ((how == Meadow::kComes && wake < static_cast<double>(when)) || (how == Meadow::kGoes && wake >= static_cast<double>(when)))) step = 0;
        if (step == piece.singed[i]) continue;
        piece.singed[i] = static_cast<uint8_t>(step);
        if (step > 0) for (Corner& one : corner) one.v = Meadow::changed(step == kSteps ? Meadow::kGone : Meadow::kBurns, static_cast<double>(step) / kSteps, one.v);
        graphics_.change_mesh(is_in_props ? piece.model->props_mesh : piece.model->meadow_mesh, is_in_props ? piece.places[card] : card, corner, 1);
    }
}

void LandModel::follow_fire(const Rules& state, const Rectangle& seen) {
    for (Piece& piece : pieces_) {
        if (!piece.model || piece.left > seen.right || piece.top > seen.bottom || piece.left + piece.columns * kCell < seen.left || piece.top + piece.rows * kCell < seen.top) continue;
        const int left = static_cast<int>(piece.left) / kCell, top = static_cast<int>(piece.top) / kCell, wide = piece.columns + 2;
        // Which cells have changed so much that one sees it, those just outside included. Whatever lies beside one of them changes, too.
        changed_.assign(static_cast<size_t>(piece.columns * piece.rows), 0);
        bool is_changed = false;
        for (int row = -1; row <= piece.rows; row++) {
            for (int column = -1; column <= piece.columns; column++) {
                // Nearly everywhere there is no fire, no ash and all of the grass.
                const int there = column + left < 0 || row + top < 0 || column + left >= land_.columns || row + top >= land_.rows ? -1 : (row + top) * land_.columns + column + left;
                const size_t cell = static_cast<size_t>(std::max(there, 0));
                const bool is_whole = there < 0 || (state.fire[cell] <= 0 && state.ash[cell] <= 0 && static_cast<double>(state.land.grass[cell]) >= kFull * static_cast<double>(first_.land.full[cell]));
                const Burnt now = is_whole ? Burnt{} : burnt_at(state, left + column, top + row);
                const uint8_t shown = is_whole ? 0 : static_cast<uint8_t>(std::lround(now.soot * 11) << 4 | std::lround(now.grass * 14) | (now.is_fresh && now.grass > 0 ? 1 : 0));
                uint8_t& before = piece.burnt[static_cast<size_t>((row + 1) * wide + column + 1)];
                if (shown == before) continue;
                before = shown, is_changed = true;
                for (int r = std::max(row - 1, 0); r <= std::min(row + 1, piece.rows - 1); r++) {
                    for (int c = std::max(column - 1, 0); c <= std::min(column + 1, piece.columns - 1); c++) changed_[static_cast<size_t>(r * piece.columns + c)] = 1;
                }
            }
        }
        if (!is_changed) continue;
        int first = piece.rows, last = -1;
        for (int row = 0; row < piece.rows; row++) {
            for (int column = 0; column < piece.columns; column++) {
                if (!changed_[static_cast<size_t>(row * piece.columns + column)]) continue;
                blacken(state, piece, column, row), singe(state, piece, column, row);
                first = std::min(first, row), last = row;
            }
        }
        if (last >= first) graphics_.fill_texture(piece.ash, first * kFine, (last - first + 1) * kFine, piece.soot.data() + first * kFine * piece.columns * kFine);
    }
}

}  // namespace reclaim
