// The first page, pause and options, and when the map opens (map_page.h). See docs/ENGINE.md for their places in Beyond.
#pragma once

#include "draw/drawing.h"
#include "game/play/ink.h"
#include "game/play/page_way.h"
#include "game/play/save.h"
#include "game/rules/rules.h"
#include "system/window.h"

namespace reclaim {

class Pages {
public:
    enum Page { kPlay, kHome, kPause, kPicture, kControls, kLeave, kMap };
    enum Action { kNone, kTitle, kQuit };
    Pages(beyond::Window& window, beyond::Drawing& draw, beyond::Input& devices, Ink& ink)
        : window_(window), draw_(draw), devices_(devices), ink_(ink) {}
    Page page() const { return page_; }
    bool open() const { return page_ != kPlay; }
    Options options() const { return {window_.full_screen(), sync_, rumble_, family_, sound_}; }
    void apply(const Options& values);
    bool continuing = false, settings_failed = false, unsaved = false;
    Read journey = Read::kEmpty;
    bool vibrates() const { return rumble_; }
    beyond::ControllerFamily signs() const { return static_cast<beyond::ControllerFamily>(family_); }
    Action step(int step, bool panel);
    void ask();
    int land(int w, int h);
    void prepare_background(int canvas);
    void draw(int canvas, const Rules& rules);
    void skip() { page_ = kPlay; }
    // Around the picture of the map, and of the game after it: they fade into one another as the pages do.
    bool remember(int canvas);  // what is on it now. True if this is the first time, or another size
    void fade(int canvas);

private:
    void go(Page page);
    void option(int change);
    void backdrop(int canvas);
    void paint(const Rules& rules);
    beyond::Window& window_;
    beyond::Drawing& draw_;
    beyond::Input& devices_;
    Ink& ink_;
    beyond::PageWay way_;
    Page page_ = kHome, parent_ = kHome, return_ = kHome;
    int rows_[7]{}, family_ = 0, sound_ = Options().sound, fade_ = 0;
    bool rumble_ = true, sync_ = true, desktop_ = false, lost_ = false;
    int land_ = 0, blur_ = -1, half_ = 0, soft_ = 0, temp_ = 0, old_ = 0;
    bool changed_ = false, from_map_ = false;  // the pause has no soft picture of the land yet
    double s_ = 0, x_ = 0, y_ = 0;
};

}  // namespace reclaim
