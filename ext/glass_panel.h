#pragma once

#include <string>

#include "base/widget.h"

namespace ui {

// Translucent deep-blue rounded surface used by desktop partitions (fences) and other
// floating panels: gradient body, hairline border, optional header divider, title text
// and a bottom-right resize grip. It is purely visual; hit testing is disabled so the
// owning page/container receives background clicks (drag, right-click, resize).
class GlassPanel : public Widget {
public:
    GlassPanel();

    void setTitle(std::wstring title);
    void setCollapsed(bool collapsed);
    void setLocked(bool locked);
    void setHeaderHeight(float height) { headerHeight_ = height; invalidate(); }
    void setCornerRadius(float radius) { cornerRadius_ = radius; invalidate(); }

    Size preferredSize() const override;

protected:
    void paintSelf(Painter& painter) override;

private:
    std::wstring title_;
    bool collapsed_ = false;
    bool locked_ = false;
    float headerHeight_ = 34.0f;
    float cornerRadius_ = 10.0f;
};

} // namespace ui