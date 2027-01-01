#include "game/play/first.h"

#include <algorithm>

#include "game/look/land_view.h"
#include "game/play/loading.h"
#include "system/clock.h"
#include "system/loading_panel.h"
#include "system/while_loading.h"

namespace reclaim {

using namespace beyond;

namespace {

// Keep the game's letters while the game itself has no time for them.
Pixels words(Graphics& graphics, Ink& ink, bool first) {
    Pixels patch{256, 144, {}};
    patch.rgba.resize(256 * 144 * 4);
    const int surface = graphics.add_surface(patch.width, patch.height);
    graphics.set_target(surface);
    graphics.clear(0xff100c09);
    graphics.set_filter(true);
    ink.text("Getting ready", 128, 115, 12, kCream, 0.85);
    if (first) ink.text("The first start takes a little longer", 128, 135, 9, kCream, 0.74);
    graphics.set_filter(false);
    graphics.reset_target();
    graphics.read(surface, {0, 0, patch.width, patch.height}, patch.rgba.data());
    graphics.remove_texture(surface);
    return patch;
}

void draw(Graphics& graphics, int w, int h, int texture, const Pixels& patch) {
    graphics.clear(0xff100c09);
    graphics.fill_texture(texture, 0, patch.height, patch.rgba.data());
    const float x = float((w - patch.width) / 2), y = float((h - patch.height) / 2);
    const float r = x + float(patch.width), b = y + float(patch.height);
    Vertex* out = graphics.quads(1, texture);
    out[0] = {x, y, 0xffffffff, 0, 0};
    out[1] = {r, y, 0xffffffff, 1, 0};
    out[2] = {r, b, 0xffffffff, 1, 1};
    out[3] = {x, b, 0xffffffff, 0, 1};
}

}  // namespace

void first_still(Graphics& graphics, Ink& ink, int width, int height) {
    Pixels patch = words(graphics, ink, true);
    grass(patch, 0);
    const int texture = graphics.add_empty_texture(patch.width, patch.height, false);
    draw(graphics, width, height, texture, patch);
    graphics.remove_texture(texture);
}

bool first_view(Window& window, beyond::Input& devices, Graphics& graphics, Ink& ink,
                const std::function<void(const std::atomic<bool>&, std::atomic<bool>&)>& work, const std::function<void(bool)>& shown) {
    const Pixels still = words(graphics, ink, false), slow = words(graphics, ink, true);
    std::atomic<bool> stop{false}, drawing{false};
    return while_loading(window, [&] { work(stop, drawing); }, [&](const std::atomic<bool>& done) {
        LoadingPanel panel(window);
        Graphics other;
        std::string error;
        if (!panel.open() && !other.start(Window::find_function, error)) return;
        const int texture = panel.open() ? 0 : other.add_empty_texture(still.width, still.height, false);
        const double began = Clock::now();
        double started = 0;
        Pixels patch;
        do {
            const double now = Clock::now();
            take_events(window, devices);
            if (window.closing()) {
                stop = true;
                break;
            }
            // A new folder or driver can make the first draw slow again. Loading the land does not count.
            if (!started && drawing) started = now;
            const bool notice = started && now - started >= 1;
            patch = notice ? slow : still;
            grass(patch, now - began);
            if (panel.open()) panel.show(patch);
            else {
                const int w = std::max(1, window.width()), h = std::max(1, window.height());
                other.set_window(w, h);
                draw(other, w, h, texture, patch);
                other.end_picture();
                window.swap();
            }
            if (shown) shown(notice);
            Clock::sleep(now + 1. / 60 - Clock::now());
        } while (!done);
        if (!panel.open()) other.stop();
    });
}

// Between Play and the first step, keep the same grass moving as on the way to the title.
void first_room(Window& window, beyond::Input& devices, Graphics& graphics, Ink& ink, LandView& view) {
    const auto work = [&](const std::atomic<bool>& stop, std::atomic<bool>& drawing) {
        drawing = true;
        while (!stop && view.prepare_room()) {}
    };
    if (first_view(window, devices, graphics, ink, work, {})) return;
    // Some windows cannot lend their context. Show the still before the first link and keep taking events.
    first_still(graphics, ink, window.width(), window.height());
    graphics.end_picture();
    window.swap();
    while (!window.closing() && view.prepare_room()) take_events(window, devices);
}

}  // namespace reclaim
