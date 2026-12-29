// The game can keep its own surfaces and programs while another picture moves in the window.
#include <SDL.h>

#include "system/while_loading.h"
#include "system/window.h"
#include "system_checks.h"

using namespace beyond;

int main() {
    Window window;
    WindowSettings settings;
    settings.hidden = true;
    settings.full_screen = false;
    settings.width = settings.height = 64;
    std::string error;
    if (!window.open(settings, error)) {
        printf("No OpenGL window here: %s\n", error.c_str());
        return result();
    }
    const auto context = SDL_GL_GetCurrentContext();
    const auto owner = SDL_ThreadID();
    std::atomic<bool> seen{false};
    bool took = false, met = false;
    const bool ran = while_loading(window, [&] {
        took = SDL_ThreadID() != owner && SDL_GL_GetCurrentContext() == context;
        for (int i = 0; i < 1000 && !seen; ++i) SDL_Delay(1);
        met = seen;
    }, [&](const std::atomic<bool>& done) {
        check(SDL_ThreadID() == owner && SDL_GL_GetCurrentContext() && SDL_GL_GetCurrentContext() != context, "the window has its own context");
        seen = true;
        while (!done) SDL_Delay(1);
    });
    check(ran && took && met, "the worker had the game while the window drew");
    check(SDL_GL_GetCurrentContext() == context, "the game context came back");
    window.close();
    return result();
}
