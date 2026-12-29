#pragma once

#include <atomic>
#include <functional>

#include "game/play/ink.h"
#include "system/window.h"

namespace reclaim {

void first_still(beyond::Graphics& graphics, Ink& ink, int width, int height);

bool first_view(beyond::Window& window, beyond::Input& devices, beyond::Graphics& graphics, Ink& ink,
                const std::function<void(const std::atomic<bool>&, std::atomic<bool>&)>& work, const std::function<void(bool)>& shown);

}  // namespace reclaim
