#include "system/while_loading.h"

#include <SDL.h>

#include "system/window.h"

namespace beyond {

namespace {

struct Job {
    SDL_Window* window;
    SDL_GLContext context;
    const std::function<void()>& work;
    std::atomic<bool> done{false};

    static int SDLCALL run(void* argument) {
        auto& self = *static_cast<Job*>(argument);
        const bool current = SDL_GL_MakeCurrent(self.window, self.context) == 0;
        if (current) {
            self.work();
            SDL_GL_MakeCurrent(self.window, nullptr);
        }
        self.done = true;
        return current ? 1 : 0;
    }
};

}  // namespace

bool while_loading(Window& window, const std::function<void()>& work, const std::function<void(const std::atomic<bool>&)>& show) {
    const SDL_GLContext original = SDL_GL_GetCurrentContext();
    if (!original) return false;
#if !defined(_WIN32)
    if (window.can_lose_context()) return false;
#endif
    // EGL needs a different surface on each thread. The worker draws into its own framebuffers.
    SDL_Window* surface = SDL_CreateWindow("", 0, 0, 1, 1, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    if (!surface) return false;
    Job job{surface, original, work};
    const SDL_GLContext loading = SDL_GL_CreateContext(window.handle());
    if (!loading) {
        SDL_DestroyWindow(surface);
        return false;
    }
    constexpr size_t kStack = 8 * 1024 * 1024;
    int ran = 0;
    if (SDL_Thread* thread = SDL_CreateThreadWithStackSize(Job::run, "first picture", kStack, &job)) {
        show(job.done);
        SDL_WaitThread(thread, &ran);
    }
    SDL_GL_MakeCurrent(window.handle(), original);
    SDL_GL_DeleteContext(loading);
    SDL_DestroyWindow(surface);
    return ran != 0;
}

}  // namespace beyond
