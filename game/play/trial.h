// The same short walk with two pairs of hands. Count what the rules did and keep the pictures that a player saw.
#pragma once

#include <cstdio>

#include "draw/graphics.h"
#include "game/play/film.h"
#include "game/play/hand.h"
#include "game/play/journey.h"
#include "game/play/map_page.h"
#include "game/play/pages.h"

namespace reclaim {

class LandView;
int opening_pictures(bool six, bool hat);

class Trial {
public:
    Trial(const std::string& folder, Film& record) : opening(record), folder_(folder) {}
    ~Trial() { if (film_out_) opening.close(film_out_); }
    Film& opening;
    bool asleep = false, sip = false, six = false, hat = false;
    // After the first look, let her put the hat back on and the eye return to the heath.
    int drinker = 2;
    int pour_at() const { return drinker == 1 ? 604 : 728; }
    int walk_off() const { return pour_at() + LastSip::wakes + LastSip::gets_up(drinker) + 72; }
    int sip_steps() const { return (walk_off() + 91) / 2 * 2; }  // the film takes even steps only
    Input at_lake(int step) const;
    bool yard_frame(beyond::Graphics& graphics, int canvas, beyond::Size size, double began);
    bool finish_yard();
    bool film = false, buttons = false, turns = false;
    bool talks = false, night = false;  // people speak while she walks, by day or in a wet night
    bool okka = false, rows = false;    // or Okka and Taper speak in turn, or there are lines of up to four rows
    bool sound = false;  // of the last evening, into a file beside its pictures
    std::string path(const std::string& name) const { return folder_ + "/" + name; }
    int push = 0;  // percent of the stick for a walk
    EveningRun visit = EveningRun::kAll;
    static constexpr int kBegins = 134, kPauses = 338, kGoesOn = 503, kPages = 507;  // the steps of the presses
    void pages(beyond::Input& devices, bool keys);
    bool page(int step, const Pages& menu, const State& state, beyond::Graphics& graphics, int canvas, int width, int height);
    // A journey from a file goes on. Then a new one begins, and the old one has to be there still.
    static constexpr int kAgain = 470;
    void resume(beyond::Input& devices, bool keys);
    bool again(int step, const Pages& menu, const Rules& state, beyond::Graphics& graphics, int canvas, int width, int height);
    // A journey from a file goes on as after days away. She sits, says her sentence and gets up with the first push.
    static constexpr int kSaysIt = 200, kPushes = 260, kStands = 300;
    bool away = false;
    bool make_journey(double x, double y, double clock, int story);
    bool is_shown(int step) const { return step % 10 == 0 || step == kPushes + 1; }  // Where a processor draws, every picture costs a second or more.
    void come_back(beyond::Input& devices);
    bool came_back(int step, const Pages& menu, const Rules& state, beyond::Graphics& graphics, int canvas, int width, int height);
    // The Controls page with each of the twelve controllers in the hands, with the small ones, with buttons held down, and with keys
    static constexpr int kFirstLook = 45, kLook = 16;
    bool shows_controls = false;
    void controls(beyond::Input& devices);
    bool controls(int step, beyond::Input& devices, const Pages& menu, beyond::Graphics& graphics, int canvas, int width, int height, bool& done);
    // Three lands from above: the dry heath with the way to the lake behind her, her home, and the heath with its water.
    static constexpr int kHomeMap = 300, kWaterMap = 350, kMaps = 400;
    void maps(beyond::Input& devices, bool keys);
    bool map(int step, const Pages& menu, const MapPage& map, const State& state, beyond::Graphics& graphics, int canvas, int width, int height);
    void start(beyond::Input& devices, bool keys, bool wait);
    bool save(const std::string& name, beyond::Graphics& graphics, int canvas, int width, int height);
    bool picture(int step, const State& state, const LandView& view, bool sweep_sign, beyond::Graphics& graphics, int canvas, int width, int height);
    bool passed() const { return push ? walked_ : walked_ && strokes_ == 2 && thrown_ && swept_; }
    int last() const { return push ? 389 : first_ == 13 ? 660 : first_ + 350; }

private:
    FILE* film_out_ = nullptr;
    std::vector<uint8_t> pixels_;
    std::vector<double> costs_;
    std::string folder_;
    int first_ = 0;
    bool walked_ = false, thrown_ = false, swept_ = false;
    int strokes_ = 0;
    double paused_ = 0;
    std::vector<uint8_t> old_;
    Point stood_;
};

}  // namespace reclaim
