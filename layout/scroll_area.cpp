#include "layout/scroll_area.h"

#include <algorithm>
#include <utility>

#include "base/layout.h"
#include "render/painter.h"
#include "render/surfaces.h"
#include "theme/tokens.h"

namespace ui {

class ScrollArea::ContentLayout : public Layout {
public:
    explicit ContentLayout(ScrollArea* owner) : owner_(owner) {}

    void apply(Widget& host) const override
    {
        const theme::Tokens& t = theme::tokens();
        Widget* content = host.children().empty() ? nullptr : host.children().front().get();
        if (content == nullptr) {
            owner_->range_.setViewportHeight(host.height());
            owner_->range_.setContentHeight(0.0f);
            return;
        }
        const float gutter = t.scrollbarWidth;
        const float contentWidth = std::max(0.0f, host.width() - gutter);
        owner_->range_.setViewportHeight(host.height());
        const float prefH = content->preferredSize().height;
        const float contentHeight = std::max(prefH, host.height());
        owner_->range_.setContentHeight(contentHeight);
        content->setBounds(Rect{ 0.0f, -owner_->range_.offset(), contentWidth, contentHeight });
    }

    Size measure(const Widget& host) const override
    {
        return Size{ host.width(), host.height() };
    }

private:
    ScrollArea* owner_ = nullptr;
};

ScrollArea::ScrollArea()
{
    setLayout(std::make_unique<ContentLayout>(this));
}

ScrollArea::~ScrollArea() = default;

Widget* ScrollArea::setContent(std::unique_ptr<Widget> content)
{
    if (!children().empty()) {
        return nullptr;
    }
    Widget* raw = add(std::move(content));
    applyLayout();
    invalidate();
    return raw;
}

Widget* ScrollArea::content() const
{
    return children().empty() ? nullptr : children().front().get();
}

void ScrollArea::scrollToTop()
{
    range_.setOffset(0.0f);
    applyLayout();
    invalidate();
}

void ScrollArea::scrollBy(float delta)
{
    const float before = range_.offset();
    range_.scrollBy(delta);
    if (range_.offset() != before) {
        applyLayout();
        invalidate();
    }
}

void ScrollArea::updateRange()
{
    applyLayout();
}

Size ScrollArea::preferredSize() const
{
    if (content() != nullptr) {
        const Size pref = content()->preferredSize();
        const theme::Tokens& t = theme::tokens();
        return Size{ pref.width + t.scrollbarWidth, pref.height + padding().top + padding().bottom };
    }
    return Size{ padding().left + padding().right, padding().top + padding().bottom };
}

void ScrollArea::onWheel(Event& event)
{
    const theme::Tokens& t = theme::tokens();
    const float step = static_cast<float>(event.wheelDelta) / 120.0f * t.itemHeight * 3.0f;
    scrollBy(-step);
    event.handled = true;
}

void ScrollArea::onMouseDown(Event& event)
{
    if (event.button != MouseButton::Left) {
        return;
    }
    const theme::Tokens& t = theme::tokens();
    const float trackX = width() - t.scrollbarWidth;
    if (event.x >= trackX && range_.scrollable()) {
        const Rect track{ trackX, 0.0f, t.scrollbarWidth, height() };
        const float thumbH = range_.thumbHeight(track.height);
        const float thumbTop = track.y + range_.thumbTop(track.height);
        if (event.y >= thumbTop && event.y <= thumbTop + thumbH) {
            draggingThumb_ = true;
            dragStartY_ = event.y;
            dragStartOffset_ = range_.offset();
            event.handled = true;
        }
    }
}

void ScrollArea::onMouseMove(Event& event)
{
    if (!draggingThumb_) {
        return;
    }
    const float trackLength = height();
    const float thumbH = range_.thumbHeight(trackLength);
    const float travel = std::max(1.0f, trackLength - thumbH);
    const float maxOff = range_.maxOffset();
    if (maxOff > 0.0f) {
        const float delta = (event.y - dragStartY_) / travel * maxOff;
        range_.setOffset(dragStartOffset_ + delta);
        applyLayout();
        invalidate();
    }
    event.handled = true;
}

void ScrollArea::onMouseUp(Event& event)
{
    if (draggingThumb_) {
        draggingThumb_ = false;
        event.handled = true;
    }
}

void ScrollArea::onMouseLeave()
{
    draggingThumb_ = false;
    hoverThumb_ = false;
    invalidate();
}

void ScrollArea::paintSelf(Painter& painter)
{
    const theme::Tokens& t = theme::tokens();
    const Rect track{ width() - t.scrollbarWidth, 0.0f, t.scrollbarWidth, height() };
    render::paintVerticalScrollbar(painter, track, range_.offset(), range_.contentHeight(), range_.viewportHeight());
}

} // namespace ui