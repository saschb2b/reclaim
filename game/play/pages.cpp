#include "game/play/pages.h"

#include <algorithm>

#include "game/play/hand.h"

namespace reclaim {

const std::vector<Pages::Row> Pages::kRows = {Row::kFull, Row::kSync, Row::kSound, Row::kSigns, Row::kRumble};

const std::vector<Pages::Word>& Pages::words() const {
    static const std::vector<Word> home = {Word::kPlay, Word::kOptions, Word::kControls, Word::kQuit}, none,
        again = {Word::kPlay, Word::kNew, Word::kOptions, Word::kControls, Word::kQuit}, anew = {Word::kStay, Word::kBegin},
        pause = {Word::kPlay, Word::kMap, Word::kOptions, Word::kControls, Word::kTitle, Word::kQuit},
        title = {Word::kStay, Word::kLeave}, desktop = {Word::kStay, Word::kQuit};
    if (page_ == kHome) return continuing ? again : home;
    if (page_ == kPause) return pause;
    return page_ != kLeave ? none : asks_ == Asks::kNew ? anew : asks_ == Asks::kDesktop ? desktop : title;
}

int Pages::count() const { return static_cast<int>(page_ == kOptions ? kRows.size() : words().size()); }

void Pages::apply(const Options& values) {
    sync_ = values.sync;
    rumble_ = values.rumble;
    sound_ = values.sound;
    family_ = values.family;
    if (values.full != window_.full_screen()) window_.set_full_screen(values.full);
    window_.set_waiting(sync_);
    devices_.controllers.choose(signs(), true);
}

void Pages::go(Page page) {
    changed_ = true;
    const bool restart = page == kHome && page_ == kLeave && asks_ == Asks::kTitle;
    fade_ = restart ? 0 : 7;
    if (page_ == kPlay || page == kLeave || restart) rows_[page] = 0;
    map_of_pause_ = page == kMap && page_ == kPause;
    page_ = page;
}

void Pages::ask(Asks what) {
    if (page_ == kLeave) return;
    asks_ = what;
    return_ = open() ? page_ : kPause;
    go(kLeave);
}

void Pages::begin(bool can) {
    stuck_ = !can;
    go(can ? kPlay : kHome);
}

void Pages::change(Row row, int by) {
    switch (row) {
    case Row::kFull: return window_.set_full_screen(!window_.full_screen());
    case Row::kSync: return window_.set_waiting(sync_ = !sync_);
    case Row::kSound:
        sound_ = by ? std::clamp(sound_ + by, 0, 10) : (sound_ + 1) % 11;
        return;
    case Row::kSigns:
        family_ = (family_ + (by ? by : 1) + 5) % 5;
        return devices_.controllers.choose(signs(), true);
    case Row::kRumble:
        rumble_ = !rumble_;
        if (rumble_ && devices_.shows_controller()) devices_.controllers.rumble(devices_.controller_in_hand(), 0.4, 0.3, 0.15);
    }
}

Pages::Action Pages::choose(Word word) {
    stuck_ = false;
    switch (word) {
    case Word::kPlay: go(kPlay); break;
    case Word::kMap: go(kMap); break;
    case Word::kStay: go(return_); break;
    case Word::kOptions:
    case Word::kControls:
        parent_ = page_;
        go(word == Word::kOptions ? kOptions : kControls);
        break;
    case Word::kTitle:
        ask(Asks::kTitle);
        break;
    case Word::kNew:
        ask(Asks::kNew);
        break;
    case Word::kBegin: return kNew;
    case Word::kQuit:
        if (page_ != kPause) return kQuit;
        ask();
        break;
    case Word::kLeave:
        go(kHome);
        continuing = true;
        return kTitle;
    }
    return kNone;
}

// One reading of the thumb per step, even while the last page is still fading.
Pages::Action Pages::step(int step, bool panel) {
    if (fade_) fade_--;
    const int slot = devices_.shows_controller() ? devices_.controller_in_hand() : -1;
    const auto tap = [&](Key key) { return binding(key).pressed(devices_, slot); };
    const bool pause = tap(Key::kPause), map = tap(Key::kMap), back = tap(Key::kBack);
    lost_ = devices_.lost_controller() != 0;
    if (!open()) {
        const bool escape = devices_.keyboard.pressed(binding(Key::kBack).key);
        if (pause || (escape && !panel) || lost_) go(kPause);
        else if (map && !panel) go(kMap);
        return kNone;
    }
    if (page_ == kMap) {  // The same button closes it. The stick and the shoulders belong to the map.
        if (pause || lost_) go(kPause);
        else if (map) go(kPlay);
        else if (back) go(map_of_pause_ ? kPause : kPlay);
        return kNone;
    }
    const bool yes = tap(Key::kUse) || devices_.keyboard.pressed(13);
    const auto down = [&](Key key) { return binding(key).down(devices_, slot); };
    const int dx = down(Key::kRight) - down(Key::kLeft), dy = down(Key::kDown) - down(Key::kUp);
    const Point tilt = stick(devices_.controllers, slot);
    const double x = dx || dy ? dx : tilt.x;
    const double y = dx || dy ? dy : tilt.y;
    const bool new_x = tap(Key::kLeft) || tap(Key::kRight);
    const bool new_y = tap(Key::kDown) || tap(Key::kUp);
    const auto way = way_.ask(step, {x, y, new_x, new_y, yes || back}, false);
    using To = beyond::PageWay::To;
    const int across = (way == To::kRight) - (way == To::kLeft);
    const int along = (way == To::kDown) - (way == To::kUp);
    int& row = rows_[page_];
    if (const int n = count()) row = (row + along + n) % n;
    const auto at = static_cast<size_t>(row);
    switch (page_) {
    case kOptions:
        if (back) go(parent_);
        else if (across || yes) change(kRows[at], across);
        return kNone;
    case kControls:
        if (back) go(parent_);
        return kNone;
    case kLeave:
        if (back) return go(return_), kNone;
        break;
    case kPause:
        if (pause || back) return go(kPlay), kNone;
        if (map) return go(kMap), kNone;
        break;
    default:
        if (back) return kQuit;
    }
    return yes ? choose(words()[at]) : kNone;
}

}  // namespace reclaim
