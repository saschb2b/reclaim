// The baseline is ten units below the top. A round pen, a broad nib and the cut ends of letters in stone.
#pragma once
#include <algorithm>
#include <cmath>
#include <string_view>
#include <vector>

namespace reclaim {

enum class Face { kInk, kStone, kRound };

struct Stroke {
    double x, y, to_x, to_y, radius;
};

class Letters {
public:
    explicit Letters(Face face) : face_(face) {}

    double write(std::string_view text) {
        lines.clear();
        at_ = 0;
        for (char c : text) {
            if (face_ == Face::kStone && c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
            at_ += draw(c) + (face_ == Face::kStone ? 3.1 : face_ == Face::kInk ? 2.45 : 2.65);
        }
        return at_ - 2.6;
    }
    std::vector<Stroke> lines;

private:
    void m(double x, double y) { x_ = x, y_ = y; }
    void l(double x, double y, double weight = 1) {
        const double dx = x - x_, dy = y - y_;
        const double lean = face_ == Face::kInk ? 0.165 : 0;
        const double width = face_ == Face::kInk ? 0.96 : face_ == Face::kStone ? 0.84 : 1;
        const double length = std::hypot(dx, dy);
        const double vertical = length > 0 ? std::abs(dy / length) : 1;
        const double nib = length > 0 ? std::abs((dy + 0.46 * dx) / length) : 1;
        const double radius = face_ == Face::kInk ? 0.38 + 0.49 * nib : face_ == Face::kStone ? 0.42 + 0.32 * vertical : 0.855;
        lines.push_back({at_ + x_ * width + (10 - y_) * lean, y_, at_ + x * width + (10 - y) * lean, y, radius * weight});
        m(x, y);
    }
    void q(double cx, double cy, double x, double y) {
        const double a = x_, b = y_;
        for (int i = 1; i <= 12; i++) {
            const double t = i / 12.0, s = 1 - t;
            l(s*s*a + 2*s*t*cx + t*t*x, s*s*b + 2*s*t*cy + t*t*y);
        }
    }
    void bar(double x, double y, double end, double down, double weight = 1) { m(x,y); l(end,down,weight); }
    void serif(double x, double y) {
        if (face_ == Face::kStone) bar(x-1.1,y,x+1.1,y,0.94);
    }
    void stem(double x) { bar(x,0,x,10); serif(x,0); serif(x,10); }
    void bowl(double w, double top = 3) {
        const double mid = (top+10)/2;
        m(w/2,top); q(w,top,w,mid); q(w,10,w/2,10); q(0,10,0,mid); q(0,top,w/2,top);
    }
    double draw(char c);

    Face face_;
    double at_ = 0, x_ = 0, y_ = 0;
};

}  // namespace reclaim
