#pragma once

#include <string>

#include "base/color.h"
#include "base/widget.h"

namespace ui {

// Empty-state placeholder: a muted vector icon above a short description.
// Purely presentational, used when a list/table/grid has nothing to show.
class Empty : public Widget {
public:
    explicit Empty(std::wstring text = L"");

    void setText(std::wstring text);
    const std::wstring& text() const { return text_; }
    void setIcon(std::wstring svgPath);
    void setIconSize(float size);
    void setIconColor(const Color& color);

    Size preferredSize() const override;

protected:
    void paintSelf(Painter& painter) override;

private:
    std::wstring text_;
    std::wstring icon_;
    float iconSize_ = 36.0f;
    bool hasColor_ = false;
    Color iconColor_;
};

} // namespace ui