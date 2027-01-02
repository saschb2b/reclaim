// What somebody says stands above their head, with a thin line down to it (docs/research/words.md). One voice at a time.
#pragma once

#include "game/look/land_view.h"
#include "game/play/speech.h"

namespace reclaim {

class Voices {
public:
    void resume(const State& state);
    void step(const State& state);
    void draw(Ink& ink, const State& state, const LandView& view, const PageSize& page);
    bool quiet() const { return !now_.there() && !pause_; }
    bool speaking() const { return now_.there() && now_.t > 0.5; }
    const Text& now() const { return now_; }
    const Box& box() const { return box_; }  // of the last picture
    const Box& body() const { return body_; }
    bool covers() const { return covers_; }  // somebody else, in the last picture
    int rows() const { return rows_; }

private:
    Text now_, waiting_;
    int pause_ = 0;
    bool covers_ = false;
    int rows_ = 0;
    bool talks_ = false;  // two in turn, as the rules have it
    Speech speech_;
    Box box_, body_;
};

}  // namespace reclaim
