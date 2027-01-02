// The first page, pause, options and controls, and when the map opens (map_page.h). See docs/ENGINE.md for their places in Beyond.
#pragma once

#include <vector>

#include "draw/drawing.h"
#include "game/play/ink.h"
#include "game/play/page_way.h"
#include "game/play/save.h"
#include "game/rules/rules.h"
#include "system/window.h"

namespace reclaim {

struct PageSize;

class Pages {
public:
    enum Page { kPlay, kHome, kPause, kOptions, kControls, kLeave, kMap };
    enum Action { kNone, kTitle, kQuit, kNew };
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
    void ask() { ask(Asks::kDesktop); }
    // A new journey begins, or it does not, because the old one could not be set aside.
    void begin(bool can);
    int land(int w, int h);
    void draw(int canvas, const Rules& rules);
    void skip() { page_ = kPlay, fade_ = 0; }
    // Around the picture of the map and of the game: all pages fade into one another, and into the game.
    void remember(int canvas);  // what is on it now
    void fade(int canvas);

private:
    enum class Word { kPlay, kMap, kOptions, kControls, kTitle, kQuit, kStay, kLeave, kNew, kBegin };
    enum class Asks { kTitle, kDesktop, kNew };
    enum class Row { kFull, kSync, kSound, kSigns, kRumble };
    static const std::vector<Row> kRows;
    const std::vector<Word>& words() const;  // that one can choose on this page
    std::string_view name(Word word) const;
    int count() const;
    void go(Page page);
    void ask(Asks what);
    Action choose(Word word);
    void change(Row row, int by);  // 0 is the button: to the next one, and after the last to the first
    std::string_view trouble() const;
    void draw_beside(const PageSize& page, const Rules& rules);
    void draw_options(const PageSize& page);
    void draw_controls(const PageSize& page);
    void draw_controller(const PageSize& page);
    void draw_keyboard(const PageSize& page);
    beyond::Window& window_;
    beyond::Drawing& draw_;
    beyond::Input& devices_;
    Ink& ink_;
    beyond::PageWay way_;
    Page page_ = kHome, parent_ = kHome, return_ = kHome;
    int rows_[7]{}, family_ = 0, sound_ = Options().sound, fade_ = 0;
    bool rumble_ = true, sync_ = true, lost_ = false, stuck_ = false;
    Asks asks_ = Asks::kTitle;
    bool changed_ = false, map_of_pause_ = false;
    int land_ = 0, old_ = 0;
};

}  // namespace reclaim
