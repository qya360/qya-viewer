#pragma once

#include <functional>
#include <string>
#include <vector>

#include "base/widget.h"

namespace ui {

// Horizontal tab bar with a sliding accent underline.
// The control only reports the selected index; showing pages is the caller's job.
class Tabs : public Widget {
public:
    explicit Tabs(std::vector<std::wstring> items = {});

    void setItems(std::vector<std::wstring> items);
    const std::vector<std::wstring>& items() const { return items_; }
    void setSelectedIndex(int index);
    int selectedIndex() const { return selected_; }
    void setOnChanged(std::function<void(int)> callback);

    Size preferredSize() const override;

    void onMouseMove(Event& event) override;
    void onMouseLeave() override;
    void onMouseDown(Event& event) override;
    void onClick(Event& event) override;
    void onKeyDown(Event& event) override;
    CursorShape cursorAt(const Point&) const override { return CursorShape::Hand; }

protected:
    void paintSelf(Painter& painter) override;

private:
    float tabWidth() const;
    int indexAt(float localX) const;
    void select(int index);

    std::vector<std::wstring> items_;
    int selected_ = 0;
    int hover_ = -1;
    std::function<void(int)> onChanged_;
};

} // namespace ui