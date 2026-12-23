#pragma once

#include <functional>
#include <string>
#include <vector>

#include "base/widget.h"

namespace ui {

struct NavItem {
    std::wstring label;
    std::wstring icon; // 24x24 SVG path, may be empty
};

// Vertical side-navigation list: icon + label rows, selected row gets a tinted
// surface and a leading accent bar.
class NavList : public Widget {
public:
    explicit NavList(std::vector<NavItem> items = {});

    void setItems(std::vector<NavItem> items);
    const std::vector<NavItem>& items() const { return items_; }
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
    int indexAt(float localY) const;
    void select(int index);

    std::vector<NavItem> items_;
    int selected_ = -1;
    int hover_ = -1;
    std::function<void(int)> onChanged_;
};

} // namespace ui