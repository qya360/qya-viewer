#pragma once

#include <functional>
#include <string>
#include <vector>

#include "base/widget.h"

namespace ui {

// Horizontal single-choice switch (segmented control): one pill per option inside a
// shared track. Used for view switches ("列表 / 图标") and compact filters.
class Segmented : public Widget {
public:
    explicit Segmented(std::vector<std::wstring> options = {});

    void setOptions(std::vector<std::wstring> options);
    const std::vector<std::wstring>& options() const { return options_; }
    void setSelectedIndex(int index);
    int selectedIndex() const { return selected_; }
    void setOnChanged(std::function<void(int)> callback);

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
    int indexFromX(float localX) const;
    float itemWidth() const;
    void select(int index);

    std::vector<std::wstring> options_;
    int selected_ = 0;
    int hover_ = -1;
    bool pressed_ = false;
    std::function<void(int)> onChanged_;
};

} // namespace ui