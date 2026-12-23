#pragma once

#include <functional>
#include <string>

#include "base/widget.h"

namespace ui {

class Checkbox : public Widget {
public:
    explicit Checkbox(std::wstring text = L"", bool checked = false);

    void setChecked(bool checked);
    bool checked() const { return checked_; }
    void setText(std::wstring text);
    const std::wstring& text() const { return text_; }
    void setOnChanged(std::function<void(bool)> callback);
    void toggle();

    Size preferredSize() const override;

    void onMouseEnter() override;
    void onMouseLeave() override;
    void onMouseDown(Event& event) override;
    void onMouseUp(Event& event) override;
    void onClick(Event& event) override;
    void onKeyDown(Event& event) override;
    CursorShape cursorAt(const Point&) const override { return CursorShape::Hand; }

protected:
    void paintSelf(Painter& painter) override;

private:
    std::wstring text_;
    bool checked_ = false;
    bool hover_ = false;
    bool pressed_ = false;
    std::function<void(bool)> onChanged_;
};

} // namespace ui