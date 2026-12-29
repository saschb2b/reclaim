#include "game/play/pages.h"

namespace reclaim {

void Pages::apply(const Options& values) {
    sync_ = values.sync;
    rumble_ = values.rumble;
    family_ = values.family;
    if (values.full != window_.full_screen()) window_.set_full_screen(values.full);
    window_.set_waiting(sync_);
    devices_.controllers.choose(signs(), true);
}

void Pages::go(Page page) {
    changed_ = true;
    const bool restart = page == kHome && page_ == kLeave && !desktop_;
    const bool map = page == kMap || page_ == kMap;
    fade_ = (page_ == kPlay || page == kPlay || restart) && !map ? 0 : 7;
    const bool reset = page_ == kPlay || page == kLeave || restart;
    from_map_ = page_ == kMap && page == kPause;
    page_ = page;
    if (reset) rows_[page] = 0;
}

void Pages::ask() {
    if (page_ == kLeave) return;
    desktop_ = true;
    return_ = open() ? page_ : kPause;
    go(kLeave);
}

void Pages::option(int change) {
    if (page_ == kPicture) {
        if (!rows_[page_]) window_.set_full_screen(!window_.full_screen());
        else window_.set_waiting(sync_ = !sync_);
    } else if (!rows_[page_]) {
        family_ = (family_ + change + 5) % 5;
        devices_.controllers.choose(signs(), true);
    } else {
        rumble_ = !rumble_;
        if (rumble_ && devices_.shows_controller()) devices_.controllers.rumble(devices_.controller_in_hand(), 0.4, 0.3, 0.15);
    }
}

// One reading of the thumb per step, even while the last page is still fading.
Pages::Action Pages::step(int step, bool panel) {
    if (fade_) fade_--;
    const int slot = devices_.shows_controller() ? devices_.controller_in_hand() : -1;
    const auto& pad = devices_.controllers;
    const auto& board = devices_.keyboard;
    const auto tap = [&](int place) { return pad.pressed(slot, beyond::Controllers::kFirstButton + place); };
    const bool pause = tap(9) || board.pressed('P');
    const bool escape = board.pressed(27);
    lost_ = devices_.lost_controller() != 0;
    const bool map = pad.pressed(slot, beyond::Controllers::kSelect) || board.pressed('M');
    if (!open()) {
        if (pause || (escape && !panel) || lost_) go(kPause);
        else if (map && !panel) go(kMap);
        return kNone;
    }
    if (page_ == kMap) {  // The same button closes it. The stick and the shoulders belong to the map.
        if (pause || lost_) go(kPause);
        else if (map || tap(1) || escape) go(kPlay);
        return kNone;
    }
    const bool yes = tap(0) || board.pressed('E') || board.pressed(13);
    const bool back = tap(1) || escape;
    const auto down = [&](int place, int key, int arrow) {
        return pad.down(slot, beyond::Controllers::kFirstButton + place) || board.down(key) || board.down(arrow);
    };
    const int dx = down(15, 'D', 39) - down(14, 'A', 37), dy = down(13, 'S', 40) - down(12, 'W', 38);
    const double x = dx || dy ? dx : pad.axis(slot, beyond::Controllers::kFirstAxis);
    const double y = dx || dy ? dy : pad.axis(slot, beyond::Controllers::kFirstAxis + 1);
    const bool new_x = tap(14) || tap(15) || board.pressed('A') || board.pressed('D') || board.pressed(37) || board.pressed(39);
    const bool new_y = tap(12) || tap(13) || board.pressed('W') || board.pressed('S') || board.pressed(38) || board.pressed(40);
    const auto way = way_.ask(step, {x, y, new_x, new_y, yes || back}, false);
    using To = beyond::PageWay::To;
    const int across = (way == To::kRight) - (way == To::kLeft);
    const int along = (way == To::kDown) - (way == To::kUp);
    int& row = rows_[page_];
    const int count = page_ == kHome ? 3 : page_ == kPause ? 5 : 2;
    row = (row + along + count) % count;
    if (page_ == kLeave) {
        if (across) row = 1 - row;
        if (back || (yes && !row)) go(return_);
        else if (yes) {
            if (desktop_) return kQuit;
            go(kHome);
            continuing = true;
            return kTitle;
        }
    } else if (page_ == kPicture || page_ == kControls) {
        if (back) go(parent_);
        else if (tap(4) || tap(5) || board.pressed('Q') || board.pressed('R'))
            go(page_ == kPicture ? kControls : kPicture);
        else if (across || yes) option(across ? across : 1);
    } else if (page_ == kPause && (pause || back || (yes && !row))) {
        go(kPlay);
    } else if (page_ == kHome && (back || (yes && row == 2))) {
        return kQuit;
    } else if (yes) {
        if (!row) go(kPlay);
        else if (row <= 2) {
            parent_ = page_;
            go(row == 1 ? kPicture : kControls);
        } else {
            ask();
            desktop_ = row == 4;
        }
    }
    return kNone;
}

}  // namespace reclaim
