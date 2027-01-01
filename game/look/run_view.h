// The camera looks along a run. It measures the ground Taper covered, never the stick.
#pragma once

#include "game/rules/state.h"

namespace reclaim {

class RunView {
public:
    void begin(const Hero& h) {
        last_ = rest_ = {h.x, h.y};
        room_ = {};
        waiting_ = true;
        coast_ = -1;
    }

    void step(const Hero& h, double seconds, bool hunted = false) {
        const Point travel{h.x - last_.x, h.y - last_.y};
        last_ = {h.x, h.y};
        // She can make a small correction at rest without pulling the view from side to side.
        if (h.roll > 0 || length(h.x - rest_.x, h.y - rest_.y) > 6) waiting_ = false;
        if (!waiting_ && !h.moves && !h.roll) rest_ = last_, waiting_ = true;

        // Carry the lead into a dodge and let it go as she lands.
        if (h.roll > 0) {
            const double keep = std::exp(-seconds / 0.18);
            room_.x *= keep, room_.y *= keep;
            return;
        }
        const double far = length(travel.x, travel.y);
        if (!h.run || !h.moves || !far || far > 151 * seconds) {
            room_ = {};
            return;
        }
        const double scale = (hunted ? 27 : 54) * smooth(98, 150, far / seconds) / far;
        // Give back the old lead twice as fast as she earns a new one.
        const double seconds_to_turn = travel.x * room_.x + travel.y * room_.y < 0 ? 0.08 : 0.16;
        const double part = 1 - std::exp(-seconds / seconds_to_turn);
        room_.x += (scale * travel.x - room_.x) * part;
        room_.y += (scale * travel.y - room_.y) * part;
    }

    bool waiting() const { return waiting_; }
    // Let the climb come to rest at the same time as the view across the ground.
    double climbing_steps(int steps) const {
        if (!waiting_ || coast_ < 0) return steps;
        double moving = 0;
        for (int i = 1; i <= steps && i < coast_; ++i) moving += smooth(0, kStop, coast_ - i);
        return moving;
    }

    Point offset(const Hero& h) const {
        if (waiting_) return {rest_.x - h.x, rest_.y - h.y};
        constexpr double kAhead = 26;
        return {std::cos(h.dir) * kAhead + room_.x, std::sin(h.dir) * kAhead * 0.7 + room_.y};
    }

    void place(Point at) {
        aim_ = pace_ = at;
        speed_ = {};
        coast_ = -1;
    }

    // Let the aim take the turn first. Two short waits round off the start and the stop.
    Point follow(Point at, Point to, int steps) {
        for (int i = 0; i < steps; ++i) {
            // Come to rest with her. Let the next step bring her back to the middle.
            if (waiting_ && coast_ >= 0) {
                if (!coast_) break;
                const double part = smooth(0, kStop, --coast_);
                at.x += speed_.x * part, at.y += speed_.y * part;
                aim_ = pace_ = at;
                continue;
            }
            double part = 0.075;
            const double speed = 60 * part * length(to.x - aim_.x, to.y - aim_.y);
            // Ease into a limit of 220 px/s in a hard turn.
            if (speed > 170) part *= (170 + 50 * (1 - std::exp((170 - speed) / 50))) / speed;
            aim_ = towards(aim_, to, part);
            pace_ = towards(pace_, aim_, 0.17);
            const Point next = towards(at, pace_, 0.17);
            speed_ = {next.x - at.x, next.y - at.y};
            if (!waiting_) coast_ = kStop;
            at = next;
        }
        return at;
    }

private:
    static Point towards(Point a, Point b, double part) {
        return {lerp(a.x, b.x, part), lerp(a.y, b.y, part)};
    }
    static constexpr int kStop = 14;
    int coast_ = -1;  // A cut or a new place can still bring the view to her.
    Point aim_{}, pace_{}, speed_{};
    Point last_{}, rest_{}, room_{};
    bool waiting_ = true;
};

}  // namespace reclaim
