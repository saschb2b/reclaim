#include "game/play/controllers_drawn.h"

#include <algorithm>
#include <cmath>

namespace reclaim {

namespace {

// --- The shapes of Beyond. Numbers count from the middle of a controller, which is 110 to 164 of them wide -----------------------------------------------

enum class Cross { kOne, kArrows, kButtons };  // in one piece, four arrows or four buttons
struct Block { double x, y, wide, high, round, turn; };

struct Shape {
    Path body;            // corners of the right half, from the middle of the upper edge to that of the lower one. The left half is its mirror image.
    bool apart;           // Both halves are pieces of their own, with corners all around.
    double screen[2];     // the size of its own screen
    double upper[3], lower[3];  // the shoulders: from where to where each lies on the edge, and how high it is. The lower one is behind the upper one.
    Cross cross;
    double way[3], faces[3];    // the middle of the cross and its size, that of the four buttons and how far each is from there
    double left[4], right[4];   // the sticks: the middle and two radii. A trackpad has only the outer one.
    Block start;          // Select is its mirror image.
    std::vector<Block> plates;  // more of that kind that are only to be seen
    std::vector<Path> open;     // lines on both sides
};

const Shape& shape_of(beyond::ControllerKind kind) {
    static const Shape shapes[beyond::kControllerKinds] = {
        {{{28, -51}, {55, -47}, {64, -36}, {70, -4}, {77, 30}, {74, 55}, {57, 57}, {46, 37}, {37, 21}}, false, {}, {25, 58, 5}, {32, 57, 14}, Cross::kOne, {-21, 1, 10}, {40, -19, 9.6},
         {-40, -19, 11, 7.5}, {21, 1, 11, 7.5}, {14, -33, 6, 6, 3, 0}, {{11, -20, 6, 6, 3, 0}, {-11, -20, 5.5, 5.5, 1, 0}}, {{{70, -14}, {58, -2}, {46, 12}, {37, 21}}}},
        {{{22, -50}, {48, -49}, {60, -38}, {68, -8}, {77, 28}, {75, 53}, {57, 56}, {45, 38}, {34, 22}}, false, {}, {21, 56, 5}, {29, 55, 14}, Cross::kOne, {-20, 1, 9}, {40, -22, 10},
         {-40, -22, 11, 7.5}, {20, 1, 11, 7.5}, {11, -22, 6, 6, 3, 0}, {{-20, 1, 25, 25, 12.5, 0}, {0, -37, 10, 10, 5, 0}}, {{{24, -48}, {18, -36}, {8, -28}, {0, -28}}}},
        {{{20, -45}, {38, -56}, {59, -50}, {68, -22}, {77, 20}, {76, 53}, {61, 60}, {46, 46}, {31, 29}, {14, 27}}, false, {}, {27, 58, 5}, {33, 57, 14}, Cross::kOne, {-18, 9, 8.5}, {42, -16, 11},
         {-42, -18, 11, 7.5}, {18, 9, 11, 7.5}, {17, -18, 7, 5, 2.5, 0}, {{-18, 9, 24, 24, 12, 0}, {0, -18, 15, 15, 7.5, 0}}, {}},
        {{{18, -35}, {28, -36}, {36, -49}, {56, -49}, {63, -32}, {70, -8}, {77, 28}, {70, 50}, {53, 48}, {44, 30}, {35, 20}, {28, 27}, {14, 27}, {9, 16}}, false, {}, {36, 57, 4}, {38, 56, 12},
         Cross::kArrows, {-45, -11, 11.5}, {45, -11, 11.5}, {-22, 10, 11.5, 8}, {22, 10, 11.5, 8}, {12, -17, 7, 4.5, 1, 0}, {{0, -4, 7, 7, 3.5, 0}}, {}},
        {{{34, -43}, {40, -47}, {55, -46}, {62, -34}, {70, -4}, {77, 27}, {71, 47}, {54, 46}, {45, 25}, {38, 13}, {30, 17}, {18, 17}, {12, 12}}, false, {}, {37, 57, 4}, {40, 56, 12},
         Cross::kArrows, {-47, -16, 11.5}, {47, -16, 11}, {-24, 1, 11.5, 8}, {24, 1, 11.5, 8}, {31, -34, 3.5, 7, 1.7, 0}, {{0, -28, 46, 27, 3, 0}, {0, 2, 7, 7, 3.5, 0}}, {}},
        {{{30, -52}, {57, -51}, {67, -36}, {74, -4}, {78, 28}, {70, 52}, {55, 52}, {46, 28}, {37, 12}, {24, 13}}, false, {}, {36, 58, 4.5}, {40, 57, 13}, Cross::kArrows, {-48, -21, 11.5}, {49, -21, 10.5},
         {-24, -2, 11, 7.5}, {24, -2, 11, 7.5}, {34, -39, 3.2, 7, 1.6, 12}, {{0, 3, 6, 5, 2, 0}}, {{{29, -51}, {28, -30}, {22, -19}, {0, -19}}, {{31, -50}, {27.5, -24}, {40, -5}, {51, 20}, {60, 50}}}},
        {{{26, -51}, {54, -56}, {64, -42}, {71, -8}, {78, 28}, {69, 54}, {50, 55}, {40, 34}, {28, 19}}, false, {}, {28, 59, 5}, {34, 58, 14}, Cross::kOne, {-41, -21, 7.5}, {18, 3, 10},
         {-18, 3, 9.5, 6.5}, {41, -21, 15.5, 0}, {13, -29, 7, 4.5, 2.2, 0}, {{-41, -21, 31, 31, 15.5, 0}, {0, -29, 9, 9, 4.5, 0}}, {}},
        {{{26, -50}, {54, -49}, {64, -34}, {72, 0}, {77, 32}, {68, 55}, {51, 55}, {45, 38}, {30, 34}}, false, {}, {29, 58, 4.5}, {35, 57, 13}, Cross::kOne, {-47, -27, 9.5}, {47, -27, 9},
         {-22, -17, 11, 7.5}, {22, -17, 11, 7.5}, {27, -38, 5, 5, 2.5, 0}, {{0, -28, 9, 9, 4.5, 0}, {29, 11, 28, 28, 5, -10}, {-29, 11, 28, 28, 5, 10}, {0, 12, 11, 4, 2, 0}}, {}},
        {{{44, -33}, {77, -34}, {82, -14}, {80, 12}, {74, 33}, {52, 31}}, false, {82, 52}, {54, 78, 4}, {60, 78, 10}, Cross::kOne, {-69, -19, 8}, {68.5, -19, 6.8},
         {-49.3, -17, 7.2, 4.9}, {49.3, -17, 7.2, 4.9}, {45.5, -27.5, 2.6, 4.6, 1.3, 0}, {{61, 7, 19, 19, 2.5, 0}, {-61, 7, 19, 19, 2.5, 0}}, {}},
        {{{62, -38}, {81, -38}, {81, -18}, {81, 18}, {81, 38}, {62, 38}}, false, {82, 60}, {52, 79, 4.5}, {60, 79, 11}, Cross::kOne, {-61, -16, 10}, {61, -16, 9.2},
         {-61, 17, 9.5, 6.5}, {61, 17, 9.5, 6.5}, {47, -29, 5, 3, 1.5, 0}, {}, {}},
        {{{15, -54}, {15, -54}, {34, -54}, {55, -54}, {55, -30}, {55, 30}, {55, 54}, {34, 54}, {15, 54}, {15, 54}}, true, {}, {18, 51, 4.5}, {26, 51, 13}, Cross::kButtons, {-35, 13, 9.4}, {35, -15, 9.4},
         {-35, -17, 10, 7}, {35, 15, 10, 7}, {23, -41, 5, 5, 2.5, 0}, {{23, 40, 6, 6, 3, 0}, {-23, 40, 5.5, 5.5, 1, 0}}, {}},
        {{{62, -34.5}, {81, -34.5}, {81, -14}, {81, 14}, {81, 34.5}, {62, 34.5}}, false, {98, 58}, {57, 79, 3}, {62, 79, 9}, Cross::kButtons, {-68.5, 4, 7}, {68.5, -15, 7},
         {-68.5, -15, 8, 5.6}, {68.5, 8, 8, 5.6}, {60.5, -27, 3.6, 3.6, 1.8, 0}, {{60.5, 24, 4, 4, 2, 0}, {-60.5, 24, 4, 4, 0.8, 0}}, {{{56.5, -34.5}, {56.5, 34.5}}}},
    };
    return shapes[static_cast<size_t>(kind)];
}

// --- The pen of Beyond -----------------------------------------------------------------------------------------------------------------------------------

Point between(const Point& a, const Point& b, double part) { return {lerp(a.x, b.x, part), lerp(a.y, b.y, part)}; }
bool same(const Point& a, const Point& b) { return a.x == b.x && a.y == b.y; }

// A line around these corners, rounded: it touches the middle of every side. A corner that is there twice in a row stays sharp. An open one begins at its first
// corner and ends at its last.
Path round_off(const Path& corners, bool closed, int steps = 10) {
    Path path;
    const size_t count = corners.size();
    for (size_t i = 0; i < count; i++) {
        const Point &before = corners[(i + count - 1) % count], &here = corners[i], &after = corners[(i + 1) % count];
        const bool sharp = same(here, after);
        if (sharp || (!closed && (i == 0 || i == count - 1))) {
            path.push_back(here);
            if (sharp) i++;
            continue;
        }
        const Point from = between(before, here, 0.5), to = between(here, after, 0.5);
        for (int s = 0; s <= steps; s++) {
            const double t = static_cast<double>(s) / steps;
            path.push_back(between(between(from, here, t), between(here, to, t), t));
        }
    }
    if (closed) path.push_back(path.front());
    return path;
}

// Around a box that has round corners and is turned by so many degrees. A radius of half its size makes a circle.
Path around(const Block& box) {
    constexpr double kSides[4][2] = {{1, -1}, {1, 1}, {-1, 1}, {-1, -1}};
    const double c = std::cos(box.turn * kPi / 180), s = std::sin(box.turn * kPi / 180);
    const int steps = box.round < 5 ? 8 : 14;
    Path path;
    for (int i = 0; i < 4; i++) {
        for (int k = 0; k <= steps; k++) {
            const double angle = kPi / 2 * (i - 1 + static_cast<double>(k) / steps);
            const double across = kSides[i][0] * (box.wide / 2 - box.round) + box.round * std::cos(angle), down = kSides[i][1] * (box.high / 2 - box.round) + box.round * std::sin(angle);
            path.push_back({box.x + across * c - down * s, box.y + across * s + down * c});
        }
    }
    path.push_back(path.front());
    return path;
}

Path circle(const Point& at, double radius) { return around({at.x, at.y, 2 * radius, 2 * radius, radius, 0}); }

constexpr Point kWays[4] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};

// A cross with sharp corners. `size` is how far its arms go out.
Path cross_of(const Point& at, double size) {
    const double half = 0.34 * size;
    Path corners;
    for (const Point& out : kWays) {  // the three corners of an arm and the one behind it
        const Point on{-out.y, out.x};
        for (const Point& one : {Point{out.x * size - on.x * half, out.y * size - on.y * half}, Point{out.x * size + on.x * half, out.y * size + on.y * half}, Point{(out.x + on.x) * half, (out.y + on.y) * half}})
            corners.push_back({at.x + one.x, at.y + one.y}), corners.push_back(corners.back());
    }
    return round_off(corners, true);
}

// The height of the upper edge of a body at this place
double edge_at(const Path& body, double x) {
    double edge = 0;
    for (size_t i = 0; i + 1 < body.size(); i++) {
        const Point &a = body[i], &b = body[i + 1];
        if (a.x == b.x || x < std::min(a.x, b.x) || x > std::max(a.x, b.x)) continue;
        edge = std::min(edge, lerp(a.y, b.y, (x - a.x) / (b.x - a.x)));
    }
    return edge;
}

// And that of its lower edge, between both hands
double body_foot(const Path& body, double x) {
    double foot = 1e9;
    for (size_t i = 0; i + 1 < body.size(); i++) {
        const Point &a = body[i], &b = body[i + 1];
        if (a.x == b.x || x < std::min(a.x, b.x) || x > std::max(a.x, b.x)) continue;
        const double y = lerp(a.y, b.y, (x - a.x) / (b.x - a.x));
        if (y > 0) foot = std::min(foot, y);
    }
    return foot;
}

// A shoulder: it follows the upper edge from one place to another, `low` to `high` above it, and is lower at its ends.
Path lid(const Path& body, double from, double to, double low, double high) {
    Path corners;
    for (int i = 0; i < 18; i++) {
        const double part = i < 9 ? i / 8.0 : (17 - i) / 8.0, x = lerp(from, to, part);
        const double lift = i < 9 ? 1 - std::max(0.0, std::abs(2 * part - 1) - 0.72) * 1.96 : 0;
        corners.push_back({x, edge_at(body, x) - lerp(low, high, lift)});
    }
    return round_off(corners, true, 4);
}

Path mirror(Path path) {
    for (Point& one : path) one.x = -one.x;
    return path;
}

void add(PadDrawing& to, Path path, double alpha, int place = kPadBody) { to.lines.push_back({std::move(path), alpha, place}); }

// Names below one another have at least `apart` between them and stay as close as they can to where they want to be.
void make_room(std::vector<double>& rows, double apart) {
    for (int round = 0; round < 400; round++) {
        for (size_t i = 0; i + 1 < rows.size(); i++) {
            const double lacks = apart - (rows[i + 1] - rows[i]);
            if (lacks > 0) rows[i] -= lacks / 2, rows[i + 1] += lacks / 2;
        }
    }
}

}  // namespace

PadDrawing draw_pad(beyond::ControllerKind kind, bool is_small, double wide) {
    constexpr double kLid = 1.6;  // between a shoulder and the body
    const Shape& shape = shape_of(kind);
    PadDrawing out;
    out.has_sticks = !is_small;
    Path corners = shape.body;
    if (!shape.apart) for (size_t i = shape.body.size(); i-- > 0;) corners.push_back({-shape.body[i].x, shape.body[i].y});
    const Path body = round_off(corners, true);
    Point way{shape.way[0], shape.way[1]};
    const Point stick{shape.left[0], shape.left[1]};
    if (is_small && stick.y < way.y) way = stick;  // Without sticks the cross has the better place, where one of them would be above it.

    for (const Path& line : shape.open) for (const bool left : {false, true}) add(out, left ? mirror(round_off(line, false)) : round_off(line, false), 0.45);
    if (shape.screen[0] > 0) add(out, around({0, 0, shape.screen[0], shape.screen[1], 2, 0}), 0.5);
    for (const Block& plate : shape.plates) add(out, around(plate), 0.5);

    // The ways of the cross in the order of the engine: up, down, left, right
    constexpr int kPlaces[] = {kPadUp, kPadEast, kPadDown, kPadWest};
    if (shape.cross == Cross::kOne) add(out, cross_of(way, shape.way[2]), 0.85, kPadCross);
    else for (int i = 0; i < 4; i++) {
        const Point on{-kWays[i].y, kWays[i].x};
        if (shape.cross == Cross::kButtons) {
            add(out, circle({way.x + kWays[i].x * shape.way[2], way.y + kWays[i].y * shape.way[2]}, 0.45 * shape.way[2]), 0.85, kPlaces[i]);
            continue;
        }
        constexpr double kArrow[5][2] = {{1, -0.31}, {1, 0.31}, {0.5, 0.31}, {0.2, 0}, {0.5, -0.31}};  // outwards and aside
        Path arrow;
        for (const auto& one : kArrow) {
            arrow.push_back({way.x + (kWays[i].x * one[0] + on.x * one[1]) * shape.way[2], way.y + (kWays[i].y * one[0] + on.y * one[1]) * shape.way[2]});
            arrow.push_back(arrow.back());
        }
        add(out, round_off(arrow, true), 0.85, kPlaces[i]);
    }
    const double* const up = shape.upper;
    const double* const low = shape.lower;
    if (!is_small) {
        const Path trigger = lid(body, low[0], low[1], 1.8 + kLid + up[2], kLid + low[2]);
        add(out, trigger, 0.85, kPadR2), add(out, mirror(trigger), 0.85, kPadL2);
    }
    const Path shoulder = lid(body, up[0], up[1], kLid, kLid + up[2]);
    add(out, shoulder, 0.85, kPadR1), add(out, mirror(shoulder), 0.85, kPadL1);
    add(out, body, 0.85);
    if (shape.apart) add(out, mirror(body), 0.85);
    const Path small = around(shape.start);
    add(out, small, 0.85, kPadStart), add(out, mirror(small), 0.85, kPadSelect);

    // --- The names, still in the numbers of the shape ---
    double widest = 0, lowest = 0, highest = 0;
    for (const PadLine& line : out.lines) for (const Point& one : line.path) widest = std::max(widest, one.x), lowest = std::max(lowest, one.y), highest = std::min(highest, one.y);
    constexpr double kNameWide = 88, kHigh = 197, kMost = 262;  // the room for a sign, a word and the edge on each side, and for the whole of it
    const double unit = std::min(std::min(kMost, wide - 2 * kNameWide) / (2 * widest), kHigh / (lowest - highest));
    const double beyond_it = std::min(14.0, wide / 2 - widest * unit - kNameWide + 10);

    const Point faces{shape.faces[0], shape.faces[1]};
    const double apart = shape.faces[2], high_mid = 0.5 * (up[0] + up[1]), low_mid = 0.5 * (low[0] + low[1]);
    // The lines to both shoulders keep apart by as much as two names need, if the shoulders are high enough for that.
    constexpr double kApart = 13;
    Point r1{high_mid, edge_at(body, high_mid) - kLid - 0.5 * up[2]}, r2{low_mid, edge_at(body, low_mid) - kLid - 0.5 * (up[2] + low[2]) - 0.3};
    const double lacks = std::max(0.0, kApart / unit - (r1.y - r2.y));
    r1.y += std::min(0.5 * lacks, 0.3 * up[2]), r2.y -= std::min(0.5 * lacks, 0.3 * (low[2] - up[2]));
    struct Ask { Key key; Path path; double row; bool has_sign; };
    std::vector<Ask> asks;
    const auto ask = [&](Key key, Path path, bool has_sign) { asks.push_back({key, std::move(path), 0, has_sign}), asks.back().row = asks.back().path.back().y; };
    if (!is_small) ask(Key::kRun, {r2}, true);
    ask(Key::kStone, {r1}, true);
    ask(Key::kEmber, {{faces.x, faces.y - apart}}, false);
    ask(Key::kRoll, {{faces.x + apart, faces.y}}, false);
    ask(Key::kUse, {{faces.x, faces.y + apart}}, false);
    // Down past the lowest of the four, and clear of the stick and of the lower edge
    double under = faces.y + apart + std::max(0.83 * apart, kApart / unit), beside = faces.x - apart;
    const double foot = body_foot(body, faces.x);
    if (std::abs(under - foot) < 4) under = foot + 5;
    const double dy = under - shape.right[1], reach = std::abs(dy) < shape.right[2] ? shape.right[0] + std::sqrt(shape.right[2] * shape.right[2] - dy * dy) : -1e9;
    if (shape.right[0] < beside) beside += clamp(reach + 1.2 - beside, 0.0, 0.25 * apart);
    ask(Key::kSweep, {{beside, faces.y}, {beside, under}}, false);
    std::vector<double> rows;
    for (const Ask& one : asks) rows.push_back(one.row * unit);
    make_room(rows, kApart - 0.01);

    // It stands in the middle of the page, with the two words above it.
    const double above = highest * unit - 9, middle = -0.5 * (above + lowest * unit) + 3;
    const auto put = [&](const Point& one) { return Point{one.x * unit, one.y * unit + middle}; };
    const double end = widest * unit + 2, column = end + beyond_it;
    for (size_t i = 0; i < asks.size(); i++) {
        PadName name{asks[i].key, binding(asks[i].key).verb, {}, {column + 3 + kPadSign, rows[i] + middle}, false, asks[i].has_sign};
        for (const Point& one : asks[i].path) name.path.push_back(put(one));
        // A step of a pixel would look like a mistake, so a line that is almost level becomes level.
        if (std::abs(name.path.back().y - name.at.y) < 1.5) name.path.back().y = name.at.y;
        const double leaves = name.path.back().y;
        name.path.push_back({end, leaves});
        if (std::abs(leaves - name.at.y) > 0.01) name.path.push_back({column - 2, name.at.y});
        name.path.push_back({asks[i].has_sign ? column : name.at.x - 3.5, name.at.y});
        out.names.push_back(std::move(name));
    }

    // To the left goes the line of whatever walks. It passes the cross, or below it if both lie side by side.
    {
        const Point from = is_small ? way : stick;
        const double ring = is_small ? shape.way[2] : shape.left[2], low_end = way.y + shape.way[2], head = way.y - shape.way[2];
        Path path{{from.x - ring, from.y}};
        if (!is_small && way.x < from.x && from.y < low_end + 2.5 && from.y > head - 2.5) {
            const double down = low_end + 3 - from.y;
            if (from.x - ring - 2 - down > way.x + 0.34 * shape.way[2] + 1) path.push_back({from.x - ring - 2, from.y}), path.push_back({from.x - ring - 2 - down, low_end + 3});
            else path = {{from.x, from.y + ring}, {from.x, std::max(low_end, from.y + ring) + 3}};
        }
        PadName name{Key::kMove, "Walk", {}, {-column - 3, 0}, true, false};
        for (const Point& one : path) name.path.push_back(put(one));
        name.at.y = name.path.back().y;
        name.path.push_back({name.at.x + 3.5, name.at.y});
        out.names.push_back(std::move(name));
    }

    // The two small buttons in the middle: their words stand above, between the shoulders or beside them.
    {
        const double x = shape.start.x;
        const bool is_free = x < up[0] - 0.8;
        const double rises = is_free ? x : shape.apart ? 9 : up[0] - 4, says = above + middle;
        for (const bool left : {true, false}) {
            const double side = left ? -1 : 1;
            PadName name{left ? Key::kMap : Key::kPause, binding(left ? Key::kMap : Key::kPause).verb, {}, {}, left, false};
            if (is_free) name.path.push_back(put({side * x, shape.start.y - shape.start.high / 2}));
            else name.path.push_back(put({side * (x - shape.start.wide / 2), shape.start.y})), name.path.push_back(put({side * rises, shape.start.y}));
            name.path.push_back({side * rises * unit, says + 7.5});
            name.at = {side * (rises * unit - 5), says};
            out.names.push_back(std::move(name));
        }
    }

    for (PadLine& line : out.lines) for (Point& one : line.path) one = put(one);
    out.faces = {put({faces.x, faces.y + apart}), put({faces.x + apart, faces.y}), put({faces.x - apart, faces.y}), put({faces.x, faces.y - apart})};
    out.face = 1.36 * apart * unit;
    out.sticks[0] = {put(stick), shape.left[2] * unit, shape.left[3] * unit};
    out.sticks[1] = {put({shape.right[0], shape.right[1]}), shape.right[2] * unit, shape.right[3] * unit};
    out.cross = put(way), out.arm = shape.way[2] * unit;
    return out;
}

const std::vector<KeyPlace>& keyboard_places() {
    static const std::vector<KeyPlace> places = [] {
        struct One { int code; double wide; };
        const std::vector<One> rows[] = {
            {{0, 1}, {'1', 1}, {'2', 1}, {'3', 1}, {'4', 1}, {'5', 1}, {'6', 1}, {'7', 1}, {'8', 1}, {'9', 1}, {'0', 1}, {0, 1}, {0, 1}, {0, 2}},
            {{0, 1.5}, {'Q', 1}, {'W', 1}, {'E', 1}, {'R', 1}, {'T', 1}, {'Y', 1}, {'U', 1}, {'I', 1}, {'O', 1}, {'P', 1}, {0, 1}, {0, 1}, {0, 1.5}},
            {{0, 1.8}, {'A', 1}, {'S', 1}, {'D', 1}, {'F', 1}, {'G', 1}, {'H', 1}, {'J', 1}, {'K', 1}, {'L', 1}, {0, 1}, {0, 1}, {13, 2.2}},
            {{16, 2.3}, {'Z', 1}, {'X', 1}, {'C', 1}, {'V', 1}, {'B', 1}, {'N', 1}, {'M', 1}, {0, 1}, {0, 1}, {0, 1}, {16, 2.7}},
            {{0, 1.6}, {0, 1.2}, {0, 1.4}, {32, 6.4}, {0, 1.4}, {0, 1.4}, {0, 1.6}}};
        std::vector<KeyPlace> all;
        double top = 0;
        for (const auto& row : rows) {
            double left = 0;
            for (const One& one : row) all.push_back({one.code, left, top, one.wide}), left += one.wide;
            top++;
        }
        return all;
    }();
    return places;
}

}  // namespace reclaim
