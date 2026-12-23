#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "base/widget.h"
#include "window/popup_host.h"

namespace ui {

class Page;

// Dropdown selection control. The closed state is a framed text field with a chevron;
// opening it shows the option list in a top-level PopupHost window (never clipped by
// sibling widgets, closes on outside click / Escape).
class Select : public Widget {
public:
    explicit Select(std::wstring placeholder = L"请选择");
    ~Select() override;

    void setOptions(std::vector<std::wstring> options);
    const std::vector<std::wstring>& options() const { return options_; }
    void setSelectedIndex(int index);
    int selectedIndex() const { return selected_; }
    void setPlaceholder(std::wstring placeholder);
    void setOnChanged(std::function<void(int)> callback);

    void open();
    void close();
    bool isOpen() const { return popup_.isOpen(); }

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
    class OptionList;
    void selectIndex(int index);

    std::vector<std::wstring> options_;
    int selected_ = -1;
    std::wstring placeholder_;
    bool hover_ = false;
    bool pressed_ = false;
    std::function<void(int)> onChanged_;
    platform::PopupHost popup_;
    std::unique_ptr<Page> popupPage_;
    OptionList* list_ = nullptr;
};

} // namespace ui