#include "system/loading_panel.h"

#include "system/window.h"
#include "system/windows_parts.h"

namespace beyond {

#if defined(_WIN32)

LoadingPanel::LoadingPanel(Window& window) {
    // Keep the game window and all input. Only this patch goes straight to the desktop.
    if (const HWND parent = handle_of(window.handle())) {
        child_ = CreateWindowExW(0, L"STATIC", nullptr, WS_CHILD | WS_DISABLED | WS_VISIBLE | SS_BLACKRECT,
                                 0, 0, 1, 1, parent, nullptr, GetModuleHandleW(nullptr), nullptr);
    }
}

LoadingPanel::~LoadingPanel() {
    if (child_) DestroyWindow(static_cast<HWND>(child_));
}

bool LoadingPanel::show(const Pixels& patch) {
    const HWND child = static_cast<HWND>(child_);
    RECT area{};
    if (!child || !GetClientRect(GetParent(child), &area) || patch.width <= 0 || patch.height <= 0) return false;
    if (patch.rgba.size() < size_t(patch.width) * size_t(patch.height) * 4) return false;
    const int w = area.right, h = area.bottom;
    RECT before{};
    GetClientRect(child, &before);
    if (before.right != w || before.bottom != h) MoveWindow(child, 0, 0, w, h, FALSE);
    const HDC dc = GetDC(child);
    if (!dc) return false;
    BITMAPV4HEADER info{};
    info.bV4Size = sizeof(info);
    info.bV4Width = patch.width;
    info.bV4Height = -patch.height;
    info.bV4Planes = 1;
    info.bV4BitCount = 32;
    info.bV4V4Compression = BI_BITFIELDS;
    info.bV4RedMask = 0xff;
    info.bV4GreenMask = 0xff00;
    info.bV4BlueMask = 0xff0000;
    const int x = (w - patch.width) / 2, y = (h - patch.height) / 2;
    const int rows = SetDIBitsToDevice(dc, x, y, static_cast<DWORD>(patch.width), static_cast<DWORD>(patch.height),
                                       0, 0, 0, static_cast<UINT>(patch.height), patch.rgba.data(), reinterpret_cast<const BITMAPINFO*>(&info), DIB_RGB_COLORS);
    const int saved = SaveDC(dc);
    ExcludeClipRect(dc, x, y, x + patch.width, y + patch.height);
    SetDCBrushColor(dc, RGB(patch.rgba[0], patch.rgba[1], patch.rgba[2]));
    FillRect(dc, &area, static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
    RestoreDC(dc, saved);
    ReleaseDC(child, dc);
    return rows != 0;
}

#else

LoadingPanel::LoadingPanel(Window&) {}
LoadingPanel::~LoadingPanel() = default;
bool LoadingPanel::show(const Pixels&) { return false; }

#endif

}  // namespace beyond
