// Only for --cost. Each row says where the time went and where she stood.
#pragma once

#include <cstdio>
#include <memory>

#include "draw/graphics.h"
#include "game/rules/rules.h"

namespace reclaim {

class Cost {
public:
    Cost(const char* path, beyond::Graphics& graphics, const std::string& mode);
    ~Cost();
    bool ready() const { return file_ && finish_; }
    void loading();
    void begin();
    void first();
    void note(const char* kind, const Rules& state, int step, double began);
    bool saved();

private:
    FILE* file_;
    beyond::Graphics& graphics_;
    std::string programs_;
    void (BEYOND_GL_CALL *finish_)();
    double last_ = 0;
    struct Timers;
    std::unique_ptr<Timers> timers_;
};

}  // namespace reclaim
