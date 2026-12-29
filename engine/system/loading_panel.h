// The Windows driver can stall every OpenGL context together on the first draw.
#pragma once

#include "core/png.h"

namespace beyond {

class Window;

class LoadingPanel {
public:
    explicit LoadingPanel(Window& window);
    ~LoadingPanel();
    LoadingPanel(const LoadingPanel&) = delete;
    LoadingPanel& operator=(const LoadingPanel&) = delete;
    bool open() const { return child_ != nullptr; }
    bool show(const Pixels& patch);

private:
    void* child_ = nullptr;
};

}  // namespace beyond
