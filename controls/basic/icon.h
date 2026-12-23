#pragma once

#include <string>

#include "base/color.h"
#include "base/widget.h"

namespace ui {

// Vector icon drawn from an SVG path string (24x24 viewBox). Parsing is cached process-wide.
class Icon : public Widget {
public:
    explicit Icon(std::wstring svgPath = L"", Color color = Color());

    void setPath(std::wstring svgPath);
    const std::wstring& path() const { return path_; }
    void setColor(const Color& color);
    void setStrokeWidth(float strokeWidth);

    Size preferredSize() const override;

protected:
    void paintSelf(Painter& painter) override;

private:
    std::wstring path_;
    Color color_;
    bool customColor_ = false;
    float strokeWidth_ = 0.0f; // 0 = token default
};

} // namespace ui