// Everybody else who lives here, besides the heroes: bodies in the same files (hero_body.h) and with the same line and light as a hero of our own (hero_figure.h), but as many of them at
// once as there are, and each kind only once on the graphics chip. It knows nothing of what they do: whoever puts one there says how its bones lie.
//
// All of them are drawn side by side at once, so another one costs its triangles and its place and no more.
#pragma once

#include <array>
#include <string>
#include <vector>

#include "draw/graphics.h"
#include "view/camera.h"
#include "view/hero_body.h"

namespace beyond {

struct Stand;

// One body that many may have
class LivingKind {
public:
    // From FOLDER/NAME.glb, for a picture with so many rows. Its pictures are NAME-colour.png and NAME-shape.png, or those of `clay` as long as it has none. False if there is no such body.
    bool open(Graphics& graphics, const std::string& name, int rows);
    void close(Graphics& graphics);
    bool is_there() const { return mesh != 0; }
    HeroBody body;
    int mesh = 0, colour = 0, shape = 0;
};

// And one who has it, in this picture
struct Living {
    const LivingKind* kind = nullptr;
    HeroPose pose;
    double turned = 0;  // in degrees, 0 to the south and 90 to the east
    float size = 1;     // beside others of its kind
    float line = 1;     // how wide the lines around it and in it are. 0: it has none, like the land
    float presses = 0;  // So far around it the grass of the meadow lies flat, away from it. 0: it stands there.
    float ahead = 0;    // and so far ahead of it the middle of that is
    int number = 0;     // of what grows on it: each piece of the land has something else
    bool in_ground = false;  // What of it is below the ground is hidden there,
    float buried = 0;        // and what is lower than this in the mound around it.
    // Where a piece of it is missing, so that one looks inside: around this place at rest, so far, and which way that is from its middle (0 is ahead, then to its left)
    struct Gap {
        float at[3] = {}, wide = 0, way = 0;
    };
    static constexpr size_t kGaps = 3;  // The shader has room for so many (hero_shaders.h).
    std::vector<Gap> gaps{};
    float lain = 0;          // What grows on its left side is pressed flat, up to 1, because it has lain on that.
    float earth[3] = {}, cracks = 0;  // Dry earth sticks to it in three pieces that go from its middle outwards: over its right half, over its left one, and behind. So much of each is there, and so far they have come apart
    float combs[2] = {};     // Which way the grass there is combed, on it too, to the east and to the south, up to 1
    // What it has in its hands: parts of another body, as large as it is and turned as it is, drawn on the same piece of the page. So a hand lies before it and a belly behind it.
    struct Holds {
        const LivingKind* kind = nullptr;
        int part = -1;  // of its bones, and the mesh with the same name
        Quaternion turn;
        float at[3] = {};  // where that bone is, from the middle between the feet of who holds it
        bool is_there() const { return kind && kind->is_there() && part >= 0; }
    };
    std::array<Holds, 2> holds{};  // one for each hand, or one for both
};

class LivingPage {
public:
    explicit LivingPage(Graphics& graphics) : graphics_(graphics) {}
    void close();

    // Finds a place for each that can be seen, with so many pixels for one of the game, on a piece of the page that is as wide as this or wider.
    void lay(const std::vector<Stand>& stands, const TiltedCamera& camera, int fine, int wide);
    int width() const { return wide_; }    // of that piece,
    int height() const { return high_; }   // which does not get lower as long as anybody is there
    int grass() const { return grass_; }   // the mesh with all that grows on them, as cards of a meadow (meadow.h). Stand::grass says which of them are whose
    // Tells the next one of them, in the same order, where that is. It begins in this row of the page.
    void give(Stand& stand, int top, float feet);
    // Draws them there, onto both of the pages. No `shapes`: 0
    void draw(int colours, int shapes, int top);
    // For FirstUses, before anybody steps onto the page. Only the programs used by this quality.
    void ask_for(std::vector<int>& programs, bool shapes);

private:
    enum Shader { kColours, kSlopes, kPaint, kShape, kShaders };
    struct One {
        const LivingKind* kind;
        std::vector<float> turns;
        HeroBody::Sizes sizes;
        float size;
        Vector right, up, eye;
        int left, top, width, height;  // the box around it, in whole pixels of the game from the middle of its feet
        Area cell;                     // Nothing: nobody can see it.
        float line, ground;            // below that height it is hidden
        std::array<float, 4 * Living::kGaps> gaps;
        std::array<float, 4> earth;
        uint32_t first, behind, before;  // of the cards that grow on it: those behind it and those before it
        std::array<const Living::Holds*, 2> holds;  // or nullptr
    };
    void add_shaders();
    void draw_bodies(int surface, Shader shader);
    void draw_held(const Living::Holds& held, Shader shader);
    void plant(One& one, const Stand& stand, const TiltedCamera& camera);
    void finish(int to, Shader shader, int top, int painted);

    Graphics& graphics_;
    std::vector<One> all_;
    size_t next_ = 0;
    double rows_ = 1;  // how much taller the picture is than they are
    int fine_ = 1, wide_ = 0, high_ = 0;
    int shaders_[kShaders] = {-1, -1, -1, -1};
    std::vector<std::string> texts_;
    int seen_[2] = {}, depths_[2] = {}, made_wide_ = 0, made_high_ = 0;  // their colours and the ways of their surface, on the way to the page
    std::vector<float> bent_;
    std::vector<Corner> cards_;
    int grass_ = 0;
    size_t room_ = 0;  // cards that the mesh has room for
};

}  // namespace beyond
