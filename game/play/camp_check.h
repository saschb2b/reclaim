// Take Continue with a save on the heath. A fast driver can hide a first use, so count it.
#pragma once

#include <cstdio>
#include <set>
#include <string_view>

#include "draw/graphics.h"
#include "game/play/save.h"

namespace reclaim {

class CampCheck {
public:
    explicit CampCheck(beyond::Graphics& graphics) : graphics_(graphics) {}
    ~CampCheck() { if (active_) graphics_.on_draw = {}; }

    bool begin(Save& save, Rules& rules) {
        if (save.load(rules) != Read::kEmpty) return false;
        rules.start_heath();
        rules.hero.x = 1400, rules.hero.y = 640, rules.hero.safe = {1400, 640};
        rules.hero.dir = kPi;
        rules.clock = 0.25;
        if (!save.write(rules)) return false;
        active_ = true;
        graphics_.on_draw = [&](std::string_view name) {
            if (name.empty()) return;
            if (step < 0) drawn_.insert(name);
            else {
                if (!drawn_.count(name)) missing_.insert(name);
                if (name == "prints of feet" && footprint_ < 0) footprint_ = step;
                if (name == "the living on their page" && camp_ < 0) camp_ = step;
            }
        };
        return true;
    }

    void ready() {
        for (const int shader : graphics_.find_shaders("")) {
            if (graphics_.is_prepared(shader)) prepared_.insert(shader);
        }
        std::printf("Loading drew with %zu programs. %zu ready.\n", drawn_.size(), prepared_.size());
        step = 0;
    }

    void after(const char* who) {
        for (const int shader : graphics_.find_shaders("")) {
            if (graphics_.is_prepared(shader) && prepared_.insert(shader).second) {
                late("prepared", graphics_.shader_name(shader), who);
            }
        }
        for (const auto name : missing_) {
            late("first drew with", name, who);
            drawn_.insert(name);
        }
        missing_.clear();
    }

    static constexpr int kContinue = 12;
    void picture(double started, double now, bool playing) {
        const double ms = (now - started) * 1000;
        if (step == kContinue) pressed_ = started;
        if (playing && !pictures_) std::printf("Continue to heath %.3f ms\n", (now - pressed_) * 1000);
        if (playing) {
            pictures_++;
            if (ms > worst_) worst_ = ms, where_ = step;
        }
        if (!step || step == footprint_ || step == camp_) {
            std::printf("step %d %s %.2f ms\n", step, !step ? "title" : step == footprint_ ? "footprints" : "camp", ms);
            std::fflush(stdout);
        }
    }

    bool passed() const {
        std::printf("%d pictures in play. Worst %.2f ms at step %d.\n", pictures_, worst_, where_);
        if (camp_ < 0 || footprint_ < 0) std::puts("The walk missed the camp or the footprints.");
        return !late_ && camp_ >= 0 && footprint_ >= 0;
    }

    int step = -1;

private:
    void late(const char* what, std::string_view name, const char* who) {
        std::printf("step %d %s %s %.*s after loading\n", step, who, what, static_cast<int>(name.size()), name.data());
        late_ = true;
    }
    beyond::Graphics& graphics_;
    std::set<std::string_view> drawn_, missing_;
    std::set<int> prepared_;
    int footprint_ = -1, camp_ = -1, pictures_ = 0, where_ = 0;
    double pressed_ = 0, worst_ = 0;
    bool active_ = false, late_ = false;
};

}  // namespace reclaim
