// The play screen. Time advances with the hand. Placement uses the last picture of the land.
#pragma once

#include "game/look/land_view.h"
#include "game/play/ink.h"
#include "game/play/meadow.h"

namespace reclaim {

class Screen {
public:
    Screen(beyond::Graphics& graphics, const beyond::Input& devices) : ink(graphics, devices), g_(graphics), devices_(devices) {}
    Ink ink;
    void resume(const Rules& state);
    Meadow meadow;
    void step(const Rules& state, const Input& input);
    void draw(const Rules& state, const LandView& view, beyond::Size size);
    bool speaking() const { return voice_.there() && !caption_ && voice_.t > 0.5; }
    bool quiet() const { return !voice_.there() && !pause_; }
    bool sweep_sign() const { return visibility_ > 0 && now_.key == Key::kSweep; }
    bool above() const { return above_; }
    void begin();  // a new journey: nothing is known of the last one

private:
    void words(const Rules& state, const LandView& view);
    void prompt(const Rules& state, const LandView& view);
    void hearts(const Rules& state, const LandView& view);
    void panel(const Rules& state);
    void piece(const Rules& state, Piece which);
    std::vector<std::string> lines(const std::string& text, double high, double wide) const;
    void passage(const std::string& text, double y, double high, double alpha, Face face = Face::kText);
    beyond::Graphics& g_;
    const beyond::Input& devices_;
    double w_ = 0, h_ = 0, stage_ = 0, top_ = 0, s_ = 0, hint_ = 0;
    double hp_ = kHearts, flash_ = 0, shine_ = 0;
    int health_ = kHearts, hidden_ = 0;
    Text voice_, waiting_;
    bool caption_ = false, waits_caption_ = false;
    int pause_ = 0, recent_ = 0;
    bool above_ = false, place_ = true;
    struct Prompt {
        std::string word;
        Key key = Key::kUse;
        Point at;
        double hold = 0;
        bool below = false;
    } now_;
    double visibility_ = 0;
    bool hops_ = false;
    int used_[beyond::kControllerKinds + 1][16]{};
    double lower_ = 0;
    bool was_hold_ = false;
    Act near_ = Act::kNone;
    int step_ = 0, side_ = -1, better_ = 0;
};

}  // namespace reclaim
