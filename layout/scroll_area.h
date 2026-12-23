#pragma once

#include <memory>

#include "base/scroll_range.h"
#include "base/widget.h"

namespace ui {

// Vertical scroll container for arbitrary child trees. It owns one
// content widget sized to its preferred height, clips painting to the viewport and
// draws a slim overlay scrollbar. Mouse wheel and thumb dragging scroll the content.
class ScrollArea : public Widget {
public:
    ScrollArea();
    ~ScrollArea() override;

    // Takes ownership; replaces any previous content.
    Widget* setContent(std::unique_ptr<Widget> content);
    Widget* content() const;

    void scrollToTop();
    void scrollBy(float delta);
    float scrollOffset() const { return range_.offset(); }

    Size preferredSize() const override;

    void onWheel(Event& event) override;
    void onMouseDown(Event& event) override;
    void onMouseMove(Event& event) override;
    void onMouseUp(Event& event) override;
    void onMouseLeave() override;

protected:
    void paintSelf(Painter& painter) override;
    bool clipChildren() const override { return true; }

private:
    class ContentLayout;

    void updateRange();

    ScrollRange range_;
    bool draggingThumb_ = false;
    float dragStartY_ = 0.0f;
    float dragStartOffset_ = 0.0f;
    bool hoverThumb_ = false;
};

} // namespace ui