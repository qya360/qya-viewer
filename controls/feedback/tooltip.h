#pragma once

#include <string>

#include "base/widget.h"

namespace ui {

// Non-interactive tooltip bubble. Positioning and show/hide timing belong to the caller
// or PopupHost; the control only knows how to size and paint its text.
class Tooltip : public Widget {
public:
    explicit Tooltip(std::wstring text = L"");

    void setText(std::wstring text);
    const std::wstring& text() const { return text_; }
    // When > 0, text wraps across multiple lines inside this total bubble width.
    void setMaxWidth(float maxWidth);

    Size preferredSize() const override;

protected:
    void paintSelf(Painter& painter) override;

private:
    std::wstring text_;
    float maxWidth_ = 0.0f;
};

} // namespace ui