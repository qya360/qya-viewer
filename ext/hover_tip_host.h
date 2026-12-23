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
    void hide();
    bool visible() const { return visible_; }

private:
    std::unique_ptr<Page> page_;
    Tooltip* tip_ = nullptr;
    std::unique_ptr<platform::WindowHost> host_;
    float lastWidth_ = 0.0f;
    float lastHeight_ = 0.0f;
    bool visible_ = false;
};

} // namespace ext
} // namespace ui