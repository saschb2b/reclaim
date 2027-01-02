// Only for --cost. Each row says where the time went and where she stood.
#pragma once

#include <cstdio>
#include <memory>

#include "draw/graphics.h"
#include "game/rules/rules.h"
#include "view/quality.h"

namespace reclaim {

class Cost {
public:
    Cost(const char* path, beyond::Graphics& graphics, const std::string& mode);
    ~Cost();
    bool ready() const { return file_ && finish_; }
    void loading(bool notice = false);
    void begin();
    void sent();
    void mark(const char* name);
    beyond::Quality quality = beyond::Quality::kFull;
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
    struct Stage {
        const char* name;
        double wall, driver, cpu;
    };
    std::vector<Stage> stages_;
    size_t late_before_ = 0;
    double before_ = 0, cpu_ = 0;
};

}  // namespace reclaim
