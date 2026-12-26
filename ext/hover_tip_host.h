#pragma once

#include <memory>
#include <string>

#include "base/geometry.h"

namespace ui {

class Page;
class Tooltip;

namespace platform {
class WindowHost;
}

namespace ext {

// Small non-activating hover tip rendered in its own top-level window so it is not
// clipped by the compact home panel. It always matches its visible bubble bounds.
class HoverTipHost {
public:
    HoverTipHost();
    ~HoverTipHost();
    HoverTipHost(const HoverTipHost&) = delete;
    HoverTipHost& operator=(const HoverTipHost&) = delete;

    // `anchor` is the hovered control's screen rect in physical pixels.
    void show(const std::wstring& text, const Rect& anchor, float scale);
    // Places the bubble beside a floating panel (left when there is room, otherwise
    // right) and vertically centers it on the hovered control.
    void showBeside(const std::wstring& text, const Rect& anchor, float scale, const Rect& panel, bool preferLeft);
    void hide();
    bool visible() const { return visible_; }

private:
    bool present(const std::wstring& text, float scale, float x, float y);

    std::unique_ptr<Page> page_;
    Tooltip* tip_ = nullptr;
    std::unique_ptr<platform::WindowHost> host_;
    float lastWidth_ = 0.0f;
    float lastHeight_ = 0.0f;
    bool visible_ = false;
};

} // namespace ext
} // namespace ui