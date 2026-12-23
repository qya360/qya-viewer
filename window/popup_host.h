#pragma once

#include <functional>
#include <memory>

#include "base/geometry.h"
#include "window/timer.h"

namespace ui {

class Page;

namespace platform {

class WindowHost;

// Top-level layered popup window: renders content in its own OS window so it
// is never clipped by sibling widgets; flips above the anchor when there is no room below,
// and closes when it loses activation or Escape is pressed.
class PopupHost {
public:
    PopupHost();
    ~PopupHost();
    PopupHost(const PopupHost&) = delete;
    PopupHost& operator=(const PopupHost&) = delete;

    enum class HorizontalAlign {
        Start,  // popup's left edge aligns with the anchor's left edge
        End,    // popup's right edge aligns with the anchor's right edge (menus)
        Center  // popup is centered under the anchor (tooltips)
    };

    // `content` must stay alive while the popup is open (caller owns it).
    // `anchor` is the trigger rect in logical screen coordinates; `scale` is the owner window's DPI scale.
    bool open(Page* content, const Rect& anchor, float scale, HorizontalAlign align = HorizontalAlign::Start,
              float gap = 6.0f, bool draggable = false);
    void close();
    bool isOpen() const { return open_; }
    void setOnClosed(std::function<void()> callback);
    // Called by any WindowHost on pointer-down so open popups dismiss when the owner
    // (including non-activating panels) is clicked outside the popup rect.
    static void notifyPointerDown(void* sourceWindow, int screenX, int screenY);

private:
    void dismissIfOutside(void* sourceWindow, int screenX, int screenY);
    std::unique_ptr<WindowHost> host_;
    Timer watchTimer_;
    bool open_ = false;
    bool watchArmed_ = false;
    bool watchHadFocus_ = false;
    std::function<void()> onClosed_;
};

} // namespace platform
} // namespace ui