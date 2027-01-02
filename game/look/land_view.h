// The land as one sees it. Everything in this picture is the engine's (view/scene.h): this holds its parts together for a place that no game has made, as the title does
// (view/vista.h), gives them the model of the land, the hour, the wind and whoever is there, and lets the camera go with the hero.
#pragma once

#include <functional>
#include <vector>

#include "game/look/deeds.h"
#include "game/look/hearths.h"
#include "game/look/figures.h"
#include "game/look/land_model.h"
#include "game/look/low_air.h"
#include "game/look/run_view.h"
#include "game/look/snorer.h"
#include "game/look/taper.h"
#include "view/effects.h"
#include "view/first_uses.h"
#include "view/fitting.h"
#include "view/lens.h"
#include "view/lighting.h"
#include "view/scene.h"

namespace reclaim {

class LandView {
public:
    LandView(beyond::World& world, beyond::Drawing& drawing, beyond::ShaderSet& shaders);
    ~LandView() { close(); }
    LandView(const LandView&) = delete;
    LandView& operator=(const LandView&) = delete;

    // For a place of this size in the window. What was there before goes with another quality.
    void open(const beyond::Size& shown, beyond::Quality quality, bool yard = false);
    void close();
    // Another land, or the same one anew
    void begin(const Rules& state);
    // A portion of what is needed before anybody sees it. False if nothing was left to do.
    bool prepare(const Rules& state, bool title = false);
    // The title sees the closed roof. After it, try one link or draw per call before play begins.
    bool prepare_room();
    bool room_ready() const { return room_ready_; }
    double done() const { return 0.9 * land_.done() + (is_ready_ ? 0.1 : 0); }

    // After every step of the rules, so that nothing of what happens in it is lost
    void step(const Rules& state, double seconds);
    // The picture, into a part of what is being drawn now
    void draw(const Rules& state, const beyond::Rectangle& to);
    // For the map (land_map.h): a tile of the land from straight above, with nobody in it. Gives the canvas, whose colours are those of the scene. All tiles are drawn
    // between the first two, and the third says how much of the land each of them shows.
    void begin_above(const beyond::Size& pixels);
    // It has shadows of its own, all of the same sun: those of the game follow the sun around her, and those further away stay behind. A portion of them. False if
    // all are there.
    bool prepare_above(const Rules& state);
    int draw_above(const Rules& state, double left, double top);
    beyond::Rectangle above() const;
    void end_above();
    const beyond::TiltedCamera& camera() const { return scene_.camera; }
    // Where the picture shows a place of the land that is so high over the ground, from 0 to 1
    beyond::TiltedCamera::Point seen(double x, double y, double z = 0) const;
    // Whoever comes back after days sees more of where she wants to go.
    static Point ahead_of(const State& state) {
        constexpr double kAhead = 54;
        return state.after_days.sits ? Point{std::cos(state.hero.dir) * kAhead, std::sin(state.hero.dir) * kAhead * 0.7} : Point{};
    }
    void look_at(double x, double y) { look_ = {x, y}, run_.place(look_), is_new_ = false, is_ground_new_ = true; }
    void look_closely(double x, double y, double size) { close_to_ = {x, y}, close_ = size; }  // at one place, so many times as large. Less than 1: no longer
    double magnification() const { return closer_; }
    beyond::Quality quality() const { return quality_; }
    void go_with(const SmallOne* one, const SmallOne* other = nullptr) { figures_.small_one = one, figures_.other_one = other; }  // Nobody goes with her until somebody says so.
    const Snorer& snorer() const { return snorer_; }  // which one of the pack one sees breathe deeply, and how far that breath is
    int64_t steps() const { return steps_ % 100000; }  // the time of the gusts that one sees (view/wind.h)
    void set_air(double much) { much_air_ = much; }    // that lies where the ground is low, from 0 to 1
    void set_clouds(double much) { much_clouds_ = much; }  // so much of their shadows there is beside usual, for whoever wants to see the land without them
    // The timing run listens after each part of the picture.
    std::function<void(const char*)> after;
    // For a trial, so the game leaves both as they are. The camera may draw back by so much, which has to be said before open(), and what lies beyond the edge of the land is
    // drawn over the scene.
    beyond::TiltedCamera::Sides slack;
    void draw_back(const beyond::TiltedCamera::Sides& more);  // no more than that, and only until the next open()
    std::function<void(const beyond::Hour&)> over_the_edge;
    // An eye low over the ground, for the scenes of the story. `is_wanted` before open() has the land ready for it, and from then on `part` may be another one in every picture:
    // 0 is the game's own view, 1 is `at`, whose height counts from the ground, and what lies between them is the way down. seen() goes with it.
    struct LowEye {
        bool is_wanted = false;
        bool all_sides = false;  // The land has its backs, too, for an eye that looks another way than to the north. In the game's own view its trees then look cut off.
        double part = 0;
        beyond::TiltedCamera::Follow at;
        float dust_from = 65, dust_over = 80, dust_most = 0.97f, dust_light = 1.1f;  // what is that far away sinks into the air, and how light that is. So are the hills, and the sky over them has 2.2.
        bool camp = false;  // Its fire is a small light far away on the left.
        int fine = 48;  // pixels of a figure for one of the game
    } low_eye;

private:
    bool prepare_land(const Rules& state);
    bool prepare_draws(bool home);
    void prepare_shore();
    void follow(const Rules& state, int passed);
    void light(const Rules& state, int passed);
    void set_stands(const Rules& state);
    void put_dark(const Rules& state);
    void go_low(bool low);
    void take_low(const Rules& state);
    void set_low();
    bool try_low(const Rules& state);
    void draw_afar();  // behind the land for the low eye: the sky, a line of hills and the plain before them

    beyond::Graphics& graphics_;
    beyond::ShaderSet& shaders_;
    beyond::FirstUses first_uses_{graphics_};
    std::vector<int> first_draws_;
    beyond::FirstUses::Place next_uses_ = beyond::FirstUses::kTitle;
    beyond::RoomModels rooms_;
    beyond::Lighting lighting_, above_lighting_;
    beyond::Effects effects_;
    beyond::Scene scene_;
    beyond::ShadeMaps above_shades_;
    beyond::Lens lens_;
    LandModel land_;
    Taper taper_;
    Deeds deeds_;
    Hearths hearths_;
    Snorer snorer_;
    Figures figures_;  // everybody else
    beyond::Quality quality_ = beyond::Quality::kFull;
    beyond::Size shown_;
    bool yard_ = false, is_open_ = false, is_ready_ = false, is_new_ = true, room_ready_ = false;
    LowAir low_air_;
    double much_air_ = 0.34, much_clouds_ = 1;
    RunView run_;
    Point look_{};                          // what would lie in the middle of the picture out of doors,
    Point middle_{};                        // and what does
    Point company_{};
    double attention_ = 0, closer_ = 1;
    Point close_to_{};                      // what it looks at closely, and how much
    double close_ = 0;
    double ground_ = 0;                     // and how high the camera takes the land to be there
    bool is_ground_new_ = true;
    int64_t steps_ = 0;                     // of the rules, and up to which of them there was a picture
    int64_t drawn_ = 0;
    std::vector<beyond::Stand> stands_;
    const std::vector<beyond::Fall> falls_;
    beyond::Stage stage_;
    beyond::Size before_above_{};
    beyond::TiltedCamera::Sides usual_;
    beyond::TiltedCamera game_view_;
    bool drawn_low_ = false, is_low_ready_ = false;
    int low_tried_ = 0;
    beyond::TiltedCamera::Sides most_{};  // and what it had for that view
    beyond::Size usual_size_{}, low_size_{};
    beyond::Hour hour_;
};

}  // namespace reclaim
