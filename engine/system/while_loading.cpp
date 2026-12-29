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
    Job job{window.handle(), SDL_GL_GetCurrentContext(), work};
    if (!job.context) return false;
#if !defined(_WIN32)
    if (window.can_lose_context()) return false;
#endif
    const SDL_GLContext loading = SDL_GL_CreateContext(job.window);
    if (!loading) return false;
    constexpr size_t kStack = 8 * 1024 * 1024;
    int ran = 0;
    if (SDL_Thread* thread = SDL_CreateThreadWithStackSize(Job::run, "first picture", kStack, &job)) {
        show(job.done);
        SDL_WaitThread(thread, &ran);
    }
    SDL_GL_MakeCurrent(job.window, job.context);
    SDL_GL_DeleteContext(loading);
    return ran != 0;
}

}  // namespace beyond
