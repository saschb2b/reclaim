// What the view has for a land that no game has made (RoomModels::settle): a wind that turns, clouds that go with it, a weather that somebody else makes, plants that
// wait for the water, and pieces of a floor that go on in the next one.
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "system_checks.h"
#include "view/flora.h"
#include "view/ground_form.h"
#include "view/ground_styles.h"
#include "view/hours.h"
#include "view/meadow.h"
#include "view/model_pieces.h"
#include "view/paint_box.h"
#include "view/plants.h"
#include "view/tones.h"
#include "view/water.h"
#include "view/wind.h"
#include "view/wood.h"

using namespace beyond;

namespace {

void test_wind() {
    check(Wind::across == -0.96f && Wind::down == 0.28f, "nobody has turned it");
    const float across = Wind::across, down = Wind::down;
    Wind::across = 0, Wind::down = 1;
    float along = 0, beside = 0;
    for (float time = 0; time < 3000; time += 7) {
        along = std::max(along, std::fabs(Wind::gust(100, 0, time) - Wind::gust(100, 280, time + 280 / Wind::kPace)));
        beside = std::max(beside, std::fabs(Wind::gust(100, 0, time) - Wind::gust(100, 280, time)));
    }
    check(along < 0.35f && beside > 0.6f, "a gust goes to the south now, and is there when it has got so far: " + std::to_string(along) + " and " + std::to_string(beside));
    Wind::across = across, Wind::down = down;
}

void test_clouds() {
    const Clouds::Way before = Clouds::at(1000);
    check(std::fabs(before.across - 0.31f) < 1e-5f && std::fabs(before.down - 0.12f) < 1e-5f, "their shadows go the way that they always went");
    Clouds::is_own = true, Clouds::own = {0.25f, -0.5f};
    check(Clouds::at(1000).across == 0.25f && Clouds::at(1000).down == -0.5f, "or as far as somebody says");
    Clouds::is_own = false;
}

void test_weather() {
    const Hour wet = hour_at(36, Shower{0.9f, 0.7f, 0.8f}), dry = hour_at(36, Shower{}), as_ever = hour_at(36);
    check(wet.clouds == 0.9f && wet.rain == 0.7f && wet.wet == 0.8f, "it rains when somebody says so");
    check(dry.rain == 0 && dry.wet == 0 && dry.clock == as_ever.clock && dry.dark == as_ever.dark && dry.stars == as_ever.stars && dry.sun.much == as_ever.sun.much, "else it is a day like any other");
    check(hour_at(26, Shower{}).dark > 0.9f && hour_at(-3, Shower{}).clock == 0, "with a night, and it begins at midnight");
}

void test_plants() {
    for (const Meadow::Growing how : {Meadow::kAlways, Meadow::kComes, Meadow::kGoes, Meadow::kGone, Meadow::kBurns}) {
        for (const bool mirrored : {false, true}) {
            for (const double when : {0.0, 0.4, 1.0, 1.6}) {
                // As kMeadowCorner takes it apart
                const float packed = Meadow::growing(how, when, mirrored), grows = std::floor(packed * 0.5f), side = packed - 2 * grows, since = (packed - std::floor(packed)) * 4;
                check(grows == static_cast<float>(how) && (side < 1) == mirrored && std::fabs(static_cast<double>(since) - when) < 1e-4, "a card knows whether and when it comes or goes");
                float read = -1;
                const float burnt = Meadow::changed(Meadow::kBurns, 0.5, packed);
                check(Meadow::growing_of(packed, read) == how && std::fabs(static_cast<double>(read) - when) < 1e-4 && burnt == Meadow::growing(Meadow::kBurns, 0.5, mirrored), "and can be told to burn instead");
                // In the lighter qualities it has a picture instead, and says both.
                for (const int picture : {0, 7, 60}) {
                    const float card = static_cast<float>(-1 - 2 * picture - (mirrored ? 1 : 0)), both = -1 - Meadow::growing(how, when, card), whole = std::floor(both / 256) * 2, rest = std::fmod(both, 256.0f);
                    const float after = (both - std::floor(both)) * 4;
                    check(whole == static_cast<float>(how) && std::floor(rest) == -1 - card && std::fabs(static_cast<double>(after) - when) < 1e-3, "and so does one with a picture");
                    const float other = Meadow::growing(how, when, card);
                    check(Meadow::growing_of(other, read) == how && Meadow::changed(Meadow::kBurns, 0.5, other) == Meadow::growing(Meadow::kBurns, 0.5, card), "which can burn as well");
                    const float on_rock = other - Meadow::kOnRock;
                    check(Meadow::growing_of(on_rock, read) == how && std::fabs(static_cast<double>(read) - when) < 3e-3 && Meadow::changed(Meadow::kBurns, 0.5, on_rock) == Meadow::growing(Meadow::kBurns, 0.5, card) - Meadow::kOnRock, "and it stays on its rock");
                }
            }
        }
    }
    int dead = 0, shown = 0;
    for (const Tree& tree : all_trees(kOwnLand)) dead += tree.is_bare, shown |= 1 << tree.picture;
    check(dead == 1 && (shown >> kDeadCrown & 1) && (shown >> kDeadBush & 1) && (shown >> kCactusPicture & 1) && (shown >> kOakCrown & 1), "the lighter qualities have pictures of all that grows there, and of what has died");
    for (const Corner& corner : grow_tree(dead_tree(), 0).crown) if (!is_wood(corner)) return check(false, "a dead tree has no leaf");
    check(flora_of(kOwnLand).tints[5].width > 0 && flora_of(0).tints[5].width == 0 && flora_of(6).tints[5].width == 0, "only there the cactuses have a green of their own");
}

void test_ground() {
    GroundForm form;
    form.columns = 2, form.rows = 1;
    for (int i = 0; i < 6; i++) form.heights.push_back(static_cast<float>(i));
    check(form.height(1, 1) == 4 && form.height(-1, 0) == 0 && form.height(3, 0) == 0, "a room ends at its walls");
    form.around = 1, form.heights.clear();
    for (int i = 0; i < 20; i++) form.heights.push_back(static_cast<float>(i));
    check(form.height(0, 0) == 6 && form.height(-1, -1) == 0 && form.height(3, 2) == 19 && form.height(2, 1) == 13, "a piece of a land knows how high the next one begins");
    check(form.height(4, 0) == 0 && form.height(0, -2) == 0, "and no more than that");
    for (const int kind : {GroundStyle::kDust, GroundStyle::kGround, GroundStyle::kMud}) check(style_of(kind).outdoors && style_of(kind).keeps > 0.5f, "what lies loose on it keeps prints");
    check(tone_of(kOwnLand).much == plain_tone().much && tone_of(kOwnLand).green.green == plain_tone().green.green && tone_of(kOwnLand).green.blue == plain_tone().green.blue, "and it is lit as a land, not as a cellar");
    check(look_of(Liquid::kBlue, kOwnLand, true).ground[3] <= 0, "its water lies on its own ground and brings none");
}

void test_pieces() {
    std::vector<Corner> corners(4 * 40);
    for (size_t i = 0; i < corners.size(); i++) corners[i].x = static_cast<float>(i % 4), corners[i].y = static_cast<float>(i / 4);
    ModelPieces pieces;
    pieces.measure(corners, 40);
    const float before = pieces.boxes()[0].high[2];
    ModelPieces::Box higher;
    higher.take(0, 35, 50);
    pieces.let_move(33, 2, higher);
    check(pieces.boxes().size() == 2 && pieces.boxes()[1].high[2] == 50 && pieces.boxes()[0].high[2] == before, "a wing that will turn is seen wherever it gets");
    pieces.let_move(0, 0, higher);
    check(pieces.boxes()[0].high[2] == before, "nothing moves by nothing");
}

void test_wood() {
    constexpr double kPlaces = 1024;
    const auto wide = [&](const Corner* quad, bool mirrored) {
        double least = kPlaces, most = 0;
        for (int i = 0; i < 4; i++) {
            Corner corner = quad[i];
            if (mirrored) mirror_wood(corner);
            const double at = std::fmod(static_cast<double>(corner.u), kPlaces);
            least = std::min(least, at), most = std::max(most, at);
        }
        return most - least;
    };
    std::vector<Corner> wood;
    add_stake(wood, {0, 0, 0}, {0, 0, 40}, 12, 3);  // thicker, and its bark would run around its picture more than once
    const std::vector<Corner> before = wood;
    int squeezed = 0, wrong = 0, others = 0;
    for (size_t at = 0; at + 4 <= wood.size(); at += 4) squeezed += kind_of_wood(wood[at]) == WoodKind::kBark && wide(&before[at], true) != wide(&before[at], false);
    begin_again(wood);
    for (size_t at = 0; at + 4 <= wood.size(); at += 4) {
        if (kind_of_wood(wood[at]) != WoodKind::kBark) continue;
        wrong += wide(&wood[at], true) != wide(&before[at], false);
        for (size_t i = at; i < at + 4; i++) others += std::fmod(static_cast<double>(before[i].u - wood[i].u), kPlaces / 4) != 0;
    }
    check(squeezed > 0, "on the far side of thick wood a mirror squeezes the bark");
    check(wrong == 0 && others == 0, "but not where it begins again, and one sees the same bark: " + std::to_string(wrong) + " and " + std::to_string(others));

    Corner bark = before[0];
    const double moss = std::floor(static_cast<double>(bark.u) / kPlaces / kPlaces);
    change_bark(bark, BarkSort::kBare, 0);
    check(std::floor(static_cast<double>(bark.u) / kPlaces / kPlaces) == 0 && std::fmod(static_cast<double>(bark.u), kPlaces) == std::fmod(static_cast<double>(before[0].u), kPlaces) && kind_of_wood(bark) == kind_of_wood(before[0]),
          "dry wood has no moss, before it had " + std::to_string(moss));
}

void test_colours() {
    const Pixels picture = PaintBox::picture();
    const auto at = [&](PaintBox::Colour colour) {
        const int x = colour % PaintBox::kPerRow * PaintBox::kField, y = colour / PaintBox::kPerRow * PaintBox::kField;
        const uint8_t* const rgba = &picture.rgba[static_cast<size_t>(4 * (y * picture.width + x))];
        return rgba[0] << 16 | rgba[1] << 8 | rgba[2];
    };
    check(at(PaintBox::kOfLand) == 0xB3A898 && at(PaintBox::kBlownSand) == 0xC4A268, "a land of our own has its colours in the box");
}

}  // namespace

int main() {
    test_wind();
    test_clouds();
    test_weather();
    test_plants();
    test_ground();
    test_pieces();
    test_wood();
    test_colours();
    return result();
}
