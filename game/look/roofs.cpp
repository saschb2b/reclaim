#include "game/look/roofs.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#include "game/rules/numbers.h"
#include "view/paint_box.h"

namespace reclaim {

using namespace beyond;

namespace {

using Box = PaintBox;
using Paint = Modeller::Paint;

// Straw has fibres as wood has, and they run down the slope.
Paint stalks(Box::Colour colour, double light) { return painted(colour, Matter::kWood, light, 0.75, 0); }

// The skin of a roof. A place on it is so many pixels along its eaves, which go from the middle of the back over the west, the front and the east, and so far down:
// 0 at the ridge, 1 at the lip of the eaves, and up to 2 around that lip and back below it.
class Skin {
public:
    explicit Skin(const Roof& roof) : roof_(roof), ridge_(roof.half - roof.shorter), deep_((roof.front - roof.back) / 2), round_(std::min(deep_ * 0.62, roof.shorter * 1.5)) {
        // Its plan is a box with round corners, and each of its places knows the one on the ridge from which its stalks come down.
        const double wide = roof.half - round_, far = deep_ - round_, middle = (roof.front + roof.back) / 2;
        const Vector corners[] = {{-wide, -far, 0}, {-wide, far, 0}, {wide, far, 0}, {wide, -far, 0}};
        line_.push_back({0, roof.back, 0});
        for (int i = 0; i < 4; i++) {
            constexpr int kSteps = 10;
            for (int step = 0; step <= kSteps; step++) {
                const double angle = -kPi / 2 - (i + static_cast<double>(step) / kSteps) * kPi / 2;
                line_.push_back({corners[i].x + std::cos(angle) * round_, middle + corners[i].y + std::sin(angle) * round_, 0});
            }
        }
        line_.push_back(line_.front());
        far_.push_back(0);
        for (size_t i = 1; i < line_.size(); i++) far_.push_back(far_.back() + length(line_[i] - line_[i - 1]));
    }

    double around() const { return far_.back(); }
    double down() const { return std::hypot(deep_, roof_.rises); }  // as long as its stalks lie, in pixels
    // Where along the eaves one is below this place of the ridge, at the front
    double at_front(double x) const { return around() / 2 + x; }

    // How high the ridge is there. An old house sinks a little between its walls.
    double ridge(double x) const {
        const double part = clamp(x / ridge_, -1, 1);
        return roof_.top() - 0.055 * roof_.rises * (1 - part * part) - 1.6 * (noise(x / 26, roof_.own, 611) - 0.5);
    }

    // Its surface, and `out` of it
    Vector at(double along, double down, double out) const {
        const Vector foot = foot_at(along);
        const double x = ridge_ * clamp(foot.x / (roof_.half - 0.7 * round_), -1, 1), part = std::min(down, 1.0);
        const Vector top{x, roof_.middle + 2.0 * clamp((foot.y - roof_.middle) / 8, -1, 1), ridge(x)};
        const Vector away = unit(foot - Vector{top.x, top.y, 0});
        // Thick straw bulges, and it sags between the rafters.
        const double swells = 2.6 * std::sin(kPi * part) + 2.2 * (noise(along / 21, part * 2.4 + roof_.own, 612) - 0.5) * smooth(0, 0.25, part);
        const double groove = relief(along, down) + out + swells, steep = length(foot - Vector{top.x, top.y, 0}) / down_(top);
        Vector here{lerp(top.x, foot.x, part), lerp(top.y, foot.y, part), lerp(top.z, roof_.eaves + 2.2, part)};
        double push = groove * 0.55, lifts = groove * 0.83 * std::min(steep * 1.6, 1.0);
        if (down > 1) {
            // Around the lip, which was cut by hand, and back to the wall
            const double turn = (down - 1) * 1.15 * kPi, thick = 2.9 + 0.9 * (noise(along / 9, roof_.own, 613) - 0.5);
            push += std::sin(turn) * 1.5 - std::max(down - 1.62, 0.0) * 13;
            lifts += -thick * (1 - std::cos(turn));
        }
        here.x += away.x * push, here.y += away.y * push, here.z += lifts;
        return here;
    }

    // Every few stalks lie in a bundle, and those are deeper or higher than the ones beside them.
    double relief(double along, double down) const {
        const double fine = noise(along / 1.5, down * 2.6 + roof_.own, 614) - 0.5, bundle = noise(along / 5.5, down * 1.7 + roof_.own, 615) - 0.5;
        return (0.95 * fine + 1.0 * bundle) * smooth(0, 0.12, down);
    }

    // One layer of it between these places along the eaves and down the slope. `lies(along, down)` is how far above the skin it is: whatever is below that is hidden.
    template <typename Lies, typename Light>
    void lay(const Paint& paint, double from, double till, double high, double low, double wide, double tall, Lies&& lies, Light&& light, Modeller& to) const {
        const int columns = std::max(static_cast<int>(std::lround((till - from) / wide)), 2), rows = std::max(static_cast<int>(std::lround((low - high) * down() / tall)), 2);
        std::vector<Modeller::Skin> all(static_cast<size_t>((columns + 1) * (rows + 1)));
        std::vector<double> above(all.size());
        const auto index = [&](int column, int row) { return static_cast<size_t>(row * (columns + 1) + column); };
        const double one = (till - from) / columns, next = (low - high) / rows;
        for (int row = 0; row <= rows; row++) {
            for (int column = 0; column <= columns; column++) {
                const double along = from + column * one, way = high + row * next, out = lies(along, way);
                above[index(column, row)] = out;
                Modeller::Skin& skin = all[index(column, row)];
                skin.at = at(along, way, out);
                const Vector right = at(along + one / 2, way, lies(along + one / 2, way)) - at(along - one / 2, way, lies(along - one / 2, way));
                const double up = std::max(way - next / 2, 0.0), below = way + next / 2;
                skin.facing = unit(cross(right, at(along, below, lies(along, below)) - at(along, up, lies(along, up))));
                skin.light = light(along, way);
                skin.wood = {way * down(), along};
            }
        }
        for (int row = 0; row < rows; row++) {
            for (int column = 0; column < columns; column++) {
                const size_t places[] = {index(column, row), index(column + 1, row), index(column + 1, row + 1), index(column, row + 1)};
                if (above[places[0]] < -0.5 && above[places[1]] < -0.5 && above[places[2]] < -0.5 && above[places[3]] < -0.5) continue;
                to.face({all[places[0]], all[places[1]], all[places[2]], all[places[3]]}, paint);
            }
        }
    }

private:
    double down_(const Vector& top) const { return top.z - roof_.eaves; }
    Vector foot_at(double along) const {
        const double there = along - std::floor(along / around()) * around();
        const size_t i = std::min(static_cast<size_t>(std::upper_bound(far_.begin(), far_.end(), there) - far_.begin()), far_.size() - 1);
        const double part = (there - far_[i - 1]) / std::max(far_[i] - far_[i - 1], 1e-9);
        return line_[i - 1] * (1 - part) + line_[i] * part;
    }

    const Roof roof_;
    const double ridge_, deep_, round_;
    std::vector<Vector> line_;
    std::vector<double> far_;
};

}  // namespace

void add_roof(const Roof& roof, Modeller& to) {
    const Skin skin(roof);
    const double own = roof.own, coarse = to.is_fine() ? 1 : 2.2, around = skin.around(), side = (roof.front - roof.back) * 0.4;
    const auto flat = [](double, double) { return 0.0; };
    // No two bundles have had the same weather, and near the eaves it stays wet for longest.
    const auto weather = [&](double along, double down) {
        return 0.86 + 0.20 * noise(along / 2.1, down * 3 + own, 616) + 0.22 * (noise(along / 17, down * 2 + own, 617) - 0.3) - 0.10 * smooth(0.7, 1.0, down) - 0.45 * smooth(1.15, 1.6, down);
    };
    const Paint old = stalks(roof.is_old ? Box::kDrift : Box::kDaubDark, 1);
    // What nobody sees from the south has fewer faces.
    const double back = around / 4 - side / 2;
    for (const auto& [from, till, wide] : {std::array<double, 3>{0, back, 7}, {back, around - back, 1.5}, {around - back, around, 7}}) skin.lay(old, from, till, 0, 2, wide * coarse, 7 * coarse, flat, weather, to);

    // Where somebody has mended it, new straw lies over the old. Its stalks end where they end.
    const double places[][4] = {{-0.46, 0.42, 15, 0.30}, {0.33, 0.66, 11, 0.24}};
    for (const auto& [x, middle, wide, tall] : places) {
        const double centre = skin.at_front(x * (roof.half - roof.shorter) + 9 * (hash(own, x, 618) - 0.5)), part = roof.half < 60 ? 0.6 : 1;
        const auto lies = [&, middle = middle, wide = wide * part, tall = tall](double along, double down) {
            const double far = std::fabs(along - centre) / wide, end = tall * (0.62 + 0.75 * noise(along / 1.3, own, 619)) * std::sqrt(std::max(1 - far * far, 0.0));
            return far >= 1 ? -1.0 : clamp(0.55 - 5.0 * std::max(std::fabs(down - middle) - end, -0.05), -1, 0.7);
        };
        skin.lay(stalks(Box::kThatch, 0.94), centre - wide * part, centre + wide * part, std::max(middle - tall * 1.4, 0.02), std::min(middle + tall * 1.4, 0.99), 1.3 * coarse, 2.5 * coarse, lies, weather, to);
    }

    // Moss is a flat stain with a ragged edge, most where it stays wet, and here and there a low cushion.
    if (roof.is_old) {
        const auto lies = [&](double along, double down) {
            const double stain = noise(along / 19, down * skin.down() / 15 + own, 620), ragged = noise(along / 4.2, down * skin.down() / 5 + own, 621), grain = noise(along / 1.7, down * skin.down() / 2 + own, 622);
            const double much = stain + 0.42 * (ragged - 0.5) + 0.20 * (grain - 0.5) + 0.16 * smooth(0.45, 1.0, down) - 0.70;
            const double cushion = smooth(0.66, 0.9, noise(along / 7, down * skin.down() / 7 + own, 623));
            return clamp(much * 4.5, -1, 0.35) + (much > 0 ? std::min(much * 8, 1.0) * (1.3 * cushion + 0.35 * grain) : 0);
        };
        const auto light = [&](double along, double down) { return 0.80 + 0.35 * noise(along / 2.5, down * skin.down() / 3 + own, 624); };
        skin.lay(painted(Box::kMossStone, Matter::kEarth, 0.92, 0.8), back, around - back, 0.04, 1.35, 1.6 * coarse, 2.0 * coarse, lies, light, to);
    }

    // Its ridge is bound with a roll of turf, over which bent sticks go.
    const double ridge = roof.half - roof.shorter;
    std::vector<Modeller::Knot> roll;
    for (double part = -1; part < 1.01; part += 0.1) {
        const double x = part * (ridge + 1.5), ends = smooth(0.82, 1.0, std::fabs(part));
        roll.push_back({{x, roof.middle, skin.ridge(x) + 0.9 - 1.6 * ends}, 2.7 - 0.5 * ends + 0.7 * (noise(x / 8, own, 625) - 0.5)});
    }
    to.rod(roll, roof.is_old ? painted(Box::kMossyStone, Matter::kEarth, 0.92, 0.8) : stalks(Box::kThatchDark, 1.0));
    for (double x = -ridge + 3; x < ridge - 1; x += 7.5) {
        const double top = skin.ridge(x);
        to.rod({{{x - 1.6, roof.middle + 5.4, top - 1.6}, 0.45}, {{x, roof.middle + 2.0, top + 3.6}, 0.5}, {{x + 1.4, roof.middle - 2.4, top + 2.4}, 0.4}}, painted(Box::kDriftDark, Matter::kWood, 1, 0.75));
    }
}

}  // namespace reclaim
