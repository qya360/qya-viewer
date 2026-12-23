#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <string>

#include "base/geometry.h"

namespace ui {

class Page;
class Painter;

namespace platform {

struct WindowDesc {
    float width = 0.0f;   // logical content size (excluding transparent margin)
    float height = 0.0f;
    float margin = 0.0f;  // transparent outer margin for the shadow-less glass edge, logical px
    bool topMost = true;
    // Keeps the window at the bottom of the normal Z-order (desktop widgets): visible
    // over the desktop/shell layer, but covered by ordinary application windows.
    bool stayOnBottom = false;
    bool noActivate = true;
    bool toolWindow = true;
    bool draggable = true; // drag by pressing on the background (unhandled area)
    bool snapToWorkArea = false; // snap to work-area edges after a drag
    float snapThreshold = 18.0f; // logical px from an edge that triggers snapping
    float snapInset = 16.0f;     // logical px kept between a snapped edge and the window
    bool quitOnDestroy = true; // post WM_QUIT to the calling thread when the window is destroyed
    bool dismissOnDeactivate = false; // destroy the window when it loses activation (popup menus/dropdowns)
    std::wstring title;
};

// Owns one layered top-level OS window and translates Win32 messages into Page events.
// It knows nothing about pages/products/configuration; callers inject root and backdrop.
class WindowHost {
public:
    explicit WindowHost(const WindowDesc& desc);
    virtual ~WindowHost();
    WindowHost(const WindowHost&) = delete;
    WindowHost& operator=(const WindowHost&) = delete;

    void setRoot(Page* root); // non-owning; the caller keeps the page alive longer than the window
    void setBackdrop(std::function<void(Painter&, const Rect&)> backdrop);
    void setKeyHook(std::function<bool(unsigned key)> hook); // host-level shortcut before Page routing
    // Enables or disables the system IME association for this window. Non-text widgets
    // turn it off so single-key shortcuts are not swallowed by the active IME.
    void setImeEnabled(bool enabled);
    void setOnClosed(std::function<void()> callback); // invoked after the OS window is destroyed
    void setOnMoved(std::function<void(Point)> callback); // invoked after drag ends (snapped position)
    // Optional region filter in logical content coordinates: points for which it
    // returns false are reported as HTTRANSPARENT so clicks pass through to windows
    // underneath (used by desktop partition overlays whose body must keep desktop
    // icons clickable).
    void setHitTestFilter(std::function<bool(float, float)> filter);
    void setDraggable(bool draggable);
    // Optional first-chance hook for app-defined (registered) window messages.
    // Returns true when the message was consumed.
    void setMessageHook(std::function<bool(unsigned, std::uintptr_t, std::intptr_t)> hook);

    bool create();
    void show();
    void activate(); // show if hidden and bring to the foreground
    void hide();
    void close();
    void moveTo(float x, float y);
    Point position() const;
    void resize(float logicalWidth, float logicalHeight);
    void requestRepaint();
    void* nativeHandle() const;
    float dpiScale() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace platform
} // namespace ui