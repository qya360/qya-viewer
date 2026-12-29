#include "base/widget.h"

#include <algorithm>
#include <utility>

#include "base/layout.h"
#include "base/page.h"

namespace ui {

Widget::Widget() = default;

Widget::~Widget() = default;

void Widget::setBounds(const Rect& bounds)
{
    if (bounds_.x == bounds.x && bounds_.y == bounds.y && bounds_.width == bounds.width &&
        bounds_.height == bounds.height) {
        return;
    }
    bounds_ = bounds;
    invalidate();
}

void Widget::setPosition(float x, float y)
{
    if (bounds_.x == x && bounds_.y == y) {
        return;
    }
    bounds_.x = x;
    bounds_.y = y;
    invalidate();
}

void Widget::setSize(float width, float height)
{
    if (bounds_.width == width && bounds_.height == height) {
        return;
    }
    bounds_.width = width;
    bounds_.height = height;
    invalidate();
}

Rect Widget::absoluteBounds() const
{
    float x = 0.0f;
    float y = 0.0f;
    for (const Widget* w = this; w != nullptr; w = w->parent_) {
        x += w->bounds_.x;
        y += w->bounds_.y;
    }
    return Rect{ x, y, bounds_.width, bounds_.height };
}

void Widget::setVisible(bool visible)
{
    if (visible_ == visible) {
        return;
    }
    visible_ = visible;
    invalidate();
}

bool Widget::effectivelyVisible() const
{
    if (!visible_) {
        return false;
    }
    return parent_ == nullptr || parent_->effectivelyVisible();
}

void Widget::setEnabled(bool enabled)
{
    if (enabled_ == enabled) {
        return;
    }
    enabled_ = enabled;
    invalidate();
}

void Widget::setHitTransparent(bool transparent)
{
    hitTransparent_ = transparent;
}

bool Widget::focused() const
{
    const Page* p = page();
    return p != nullptr && p->focusedWidget() == this;
}

bool Widget::focusVisible() const
{
    const Page* p = page();
    return p != nullptr && p->focusedWidget() == this && p->focusVisible();
}

Widget* Widget::add(std::unique_ptr<Widget> child)
{
    if (!child) {
        return nullptr;
    }
    child->parent_ = this;
    Widget* raw = child.get();
    children_.push_back(std::move(child));
    invalidate();
    return raw;
}

void Widget::clearChildren()
{
    for (auto& child : children_) {
        child->parent_ = nullptr;
    }
    children_.clear();
    invalidate();
}

Page* Widget::page() const
{
    const Widget* root = this;
    while (root->parent_ != nullptr) {
        root = root->parent_;
    }
    return dynamic_cast<Page*>(const_cast<Widget*>(root));
}

void Widget::setLayout(std::unique_ptr<Layout> layout)
{
    layout_ = std::move(layout);
    applyLayout();
}

void Widget::applyLayout()
{
    if (layout_) {
        layout_->apply(*this);
    }
    for (auto& child : children_) {
        child->applyLayout();
    }
}

Size Widget::preferredSize() const
{
    if (layout_) {
        return layout_->measure(*this);
    }
    return Size{ bounds_.width, bounds_.height };
}

void Widget::invalidate()
{
    Widget* root = this;
    while (root->parent_ != nullptr) {
        root = root->parent_;
    }
    if (root->invalidateHandler_) {
        // Report the widget's own rectangle so hosts can repaint only the damaged
        // region; a zero-sized widget (e.g. a root during relayout) invalidates all.
        const bool whole = bounds_.width <= 0.0f || bounds_.height <= 0.0f || this == root;
        root->invalidateHandler_(whole ? Rect{} : absoluteBounds());
    }
}

void Widget::invalidateRect(const Rect& localRect)
{
    if (localRect.width <= 0.0f || localRect.height <= 0.0f) {
        invalidate();
        return;
    }
    Widget* root = this;
    while (root->parent_ != nullptr) {
        root = root->parent_;
    }
    if (!root->invalidateHandler_) {
        return;
    }
    const Rect abs = absoluteBounds();
    root->invalidateHandler_(Rect{ abs.x + localRect.x, abs.y + localRect.y, localRect.width, localRect.height });
}

Widget* Widget::hitTest(const Point& local)
{
    if (!visible_ || !bounds_.contains(local)) {
        return nullptr;
    }
    const Point inside{ local.x - bounds_.x, local.y - bounds_.y };
    for (auto it = children_.rbegin(); it != children_.rend(); ++it) {
        Widget* hit = (*it)->hitTest(inside);
        if (hit != nullptr) {
            return hit;
        }
    }
    return hitTransparent_ ? nullptr : this;
}

void Widget::onMouseEnter() {}
void Widget::onMouseLeave() {}
void Widget::onMouseMove(Event&) {}
void Widget::onMouseDown(Event&) {}
void Widget::onMouseUp(Event&) {}
void Widget::onDoubleClick(Event&) {}
void Widget::onWheel(Event&) {}
void Widget::onClick(Event&) {}
void Widget::onKeyDown(Event&) {}
void Widget::onKeyChar(Event&) {}
void Widget::onFocus() {}
void Widget::onBlur() {}

CursorShape Widget::cursorAt(const Point&) const
{
    return cursor_;
}

void Widget::onImeComposition(const std::wstring&) {}
void Widget::onImeCommit(const std::wstring&) {}
void Widget::onImeEnd() {}

bool Widget::caretRect(Rect&) const
{
    return false;
}

void Widget::setInvalidateHandler(std::function<void(const Rect&)> handler)
{
    invalidateHandler_ = std::move(handler);
}

void Widget::setTooltip(std::wstring tooltip)
{
    if (tooltip_ == tooltip) {
        return;
    }
    tooltip_ = std::move(tooltip);
    invalidate();
}

void Widget::paintSelf(Painter&) {}

} // namespace ui