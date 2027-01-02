#include "game/rules/bank.h"

namespace reclaim {

namespace {
constexpr double kFalls = 12;  // from the edge down to its foot, seen from above
constexpr double kStep = 5;   // so long is a piece of it. Shorter than Taper is wide, or she would be drawn before or behind the wrong one.
}  // namespace

std::vector<Lip> lip_of(const Bank& bank) {
    double whole = 0;
    for (size_t i = 1; i < bank.line.size(); i++) whole += length(bank.line[i].x - bank.line[i - 1].x, bank.line[i].y - bank.line[i - 1].y);
    std::vector<Lip> lips;
    double gone = 0, slip = 0, till = 0;
    int number = 0;
    size_t i = 1;
    for (double along = 0; along <= whole; along += kStep) {
        double span = length(bank.line[i].x - bank.line[i - 1].x, bank.line[i].y - bank.line[i - 1].y);
        while (along > gone + span && i + 1 < bank.line.size()) gone += span, i++, span = length(bank.line[i].x - bank.line[i - 1].x, bank.line[i].y - bank.line[i - 1].y);
        const Point a = bank.line[i - 1], b = bank.line[i], down{(b.x - a.x) / span, (b.y - a.y) / span}, out{down.y, -down.x};
        // Each piece that still stands comes out slowly towards the south and ends there with a bite.
        if (along >= till) slip = till, till += 26 + 50 * std::pow(hash(++number, bank.line[0].x, 91), 1.4);
        const double part = (along - slip) / (till - slip), deep = std::min(5 + 11 * hash(number, bank.line[0].y, 92), 0.30 * (till - slip)), bites = 0.58 + 0.16 * hash(number, 5, 92);
        const double way = down.y >= 0 ? part : 1 - part, bite = deep * (way < bites ? smooth(0, bites, way) : 1 - smooth(bites, 1, way)) - deep * 0.5;
        const double t = (along - gone) / span, ends = smooth(0, 70, along) * smooth(0, 70, whole - along), ragged = 2.4 * (noise(along / 7, bank.line[0].x, 93) - 0.5);
        lips.push_back({{lerp(a.x, b.x, t) + out.x * (bite + ragged), lerp(a.y, b.y, t) + out.y * (bite + ragged)}, out, bank.high * ends});
    }
    // Earth has no corners: each place takes a little from its neighbours, and the way down turns slowly.
    const std::vector<Lip> sharp = lips;
    const int last = static_cast<int>(sharp.size()) - 1;
    for (int n = 0; n <= last; n++) {
        Point at, out;
        double much = 0;
        for (int near = -3; near <= 3; near++) {
            const Lip& other = sharp[static_cast<size_t>(std::clamp(n + near, 0, last))];
            const double part = 4 - std::abs(near), close = std::abs(near) < 2 && n > 0 && n < last ? 2 - std::abs(near) : near == 0 ? 1 : 0;
            at.x += other.at.x * close, at.y += other.at.y * close, much += close, out.x += other.out.x * part, out.y += other.out.y * part;
        }
        const double long_ = std::max(length(out.x, out.y), 1e-6);
        lips[static_cast<size_t>(n)].at = {at.x / much, at.y / much}, lips[static_cast<size_t>(n)].out = {out.x / long_, out.y / long_};
    }
    return lips;
}

void add_bank(Land& land, const Bank& bank) {
    const std::vector<Lip> lips = lip_of(bank);
    if (lips.size() < 2) return;
    // How far a place lies outside the edge, below 0 behind it, and how high that is
    const auto beside_it = [&](double x, double y) {
        double least = 1e9, out = 0, high = 0;
        for (size_t i = 0; i < lips.size(); i++) {
            const double dx = x - lips[i].at.x, dy = y - lips[i].at.y, far = length(dx, dy);
            if (far < least) least = far, high = lips[i].high, out = (dx * lips[i].out.x + dy * lips[i].out.y >= 0 ? 1 : -1) * far;
        }
        return Point{out, high};
    };
    const size_t wide = static_cast<size_t>(land.columns + 1);
    if (land.high.empty()) land.high.assign(wide * static_cast<size_t>(land.rows + 1), 0);
    for (size_t i = 0; i < land.high.size(); i++) {
        const Point here = beside_it(static_cast<double>(i % wide) * kCell, static_cast<double>(i / wide) * kCell);
        const double part = here.x > 0 ? 1 - here.x / kFalls : std::min(1.0, 1 + (here.x + kCell) / bank.back);  // The heights know one place in each cell: up to the edge it stays as high.
        if (part > 0) land.high[i] += static_cast<float>(here.y * (here.x > 0 ? part : part * part * (3 - 2 * part)));
    }
    for (size_t i = 0; i < land.cells(); i++) {
        const Point middle = land.middle(static_cast<int>(i)), here = beside_it(middle.x, middle.y);
        if (here.y < 3 || here.x < -bank.back || here.x > 40) continue;
        const double much = here.y / bank.high;
        const bool grows = land.ground[i] == Ground::kGrass;
        if (here.x > -2 && here.x < kFalls) {
            land.ground[i] = Ground::kBare, land.grass[i] = land.full[i] = land.reed[i] = 0;
            if (here.y > 8 && !land.solid[i]) land.solid[i] = kSheer;
        } else if (grows && here.x < 0) {
            // The wind takes the soil from the top. There the grass is short, and at places only earth is left.
            const double top = smooth(-26, -6, here.x) * much;
            land.full[i] = static_cast<float>(lerp(static_cast<double>(land.full[i]), 0.06, top));
            if (top > 0.6 && noise(middle.x / 13, middle.y / 13, 94) > 0.62) land.ground[i] = Ground::kBare, land.full[i] = 0;
        } else if (grows) {
            land.full[i] = static_cast<float>(std::max(static_cast<double>(land.full[i]), 1.15 * much * smooth(40, 20, here.x)));  // calm and damp
        }
        land.grass[i] = std::min(land.grass[i], land.full[i]);
        if (here.x > kFalls) land.grass[i] = land.full[i];
    }
    for (size_t i = 0; i + 1 < lips.size(); i++) {
        const Lip &a = lips[i], &b = lips[i + 1];
        const double high = (a.high + b.high) / 2;
        if (high < 3) continue;
        // The way down is the same for both ends of a piece. It turns so slowly that the next one fits to it.
        land.things.push_back({Thing::kBank, a.at.x, a.at.y, b.at.x - a.at.x, b.at.y - a.at.y, high, std::atan2(a.out.y, a.out.x) / (2 * kPi) + 0.5});
    }
}

}  // namespace reclaim
