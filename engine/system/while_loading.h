// On desktops the first use of a shader can stop a thread for seconds.
#pragma once

#include <atomic>
#include <functional>

namespace beyond {

class Window;

// The worker gets the game's OpenGL context. It may draw only off screen.
// The window keeps the events and draws with a temporary context until done.
// False if the work never started. Then the caller can load as usual.
bool while_loading(Window& window, const std::function<void()>& work, const std::function<void(const std::atomic<bool>& done)>& show);

}  // namespace beyond
