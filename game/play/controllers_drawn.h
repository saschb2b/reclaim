// The twelve kinds of controllers as lines, true in their outlines and in the places of all buttons, without the signs of their makers. Our own, from
// Beyond (its NovaPadShapes.gml, NovaPad.gml and NovaPen.gml). New here: the names around them, and the lines that lead there.
// Nothing here draws or asks a device, so a test can look at all twelve (play_controllers).
#pragma once

#include <array>
#include <string_view>
#include <vector>

#include "game/play/buttons.h"
#include "game/rules/numbers.h"

namespace reclaim {

using Path = std::vector<Point>;

// The buttons by their places, in the order of the engine from Controllers::kFirstButton on
enum PadPlace { kPadBelow, kPadRight, kPadLeft, kPadAbove, kPadL1, kPadR1, kPadL2, kPadR2, kPadSelect, kPadStart, kPadL3, kPadR3, kPadUp, kPadDown, kPadWest, kPadEast, kPadCross, kPadBody };

struct PadLine {
    Path path;
    double alpha = 1;
    int place = kPadBody;  // the button that it draws. The body has none.
};

// The name of a button beside the controller. `path` leads from it to the button.
struct PadName {
    Key key;
    std::string_view word;
    Path path;
    Point at;          // the middle of its first letter's height, at its left end, or at its right one if `to_left`
    bool to_left = false;
    bool has_sign = false;  // the sign of the button stands before the word, for on the shoulder itself there is no room
};

struct PadDrawing {
    std::vector<PadLine> lines;  // from the back to the front
    std::array<Point, 4> faces;  // the middle of the four buttons, by their places
    double face = 0;             // how high the sign of each is
    struct Stick { Point at; double ring = 0, cap = 0; } sticks[2];
    Point cross; double arm = 0;
    bool has_sticks = true;
    std::vector<PadName> names;
};

constexpr double kPadSign = 13.5;  // so much room the sign of a shoulder gets before its word

// In numbers of a page that is 300 high and `wide` wide, around the middle of the page. `is_small`: it has no sticks.
PadDrawing draw_pad(beyond::ControllerKind kind, bool is_small, double wide);

// The keys of a keyboard that this game uses lie where Americans have them. Numbers of the engine, 0 for one that the game does not know, and their widths.
struct KeyPlace { int code; double left, top, wide; };
const std::vector<KeyPlace>& keyboard_places();  // in widths of a letter, which is 1 high, too
constexpr double kKeysWide = 15, kKeysHigh = 5;

}  // namespace reclaim
