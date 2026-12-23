#include "base/page.h"

#include <utility>

namespace ui {

Page::Page() = default;

void Page::setScreenLocator(std::function<ScreenAnchor(const Rect&)> locator)
{
    screenLocator_ = std::move(locator);
}

bool Page::locateOnScreen(const Rect& localRect, ScreenAnchor& out) const
{
    if (!screenLocator_) {
        return false;
    }
    out = screenLocator_(localRect);
    return out.scale > 0.0f;
}

Widget* Page::widgetAt(const Point& position)
{
    Widget* hit = hitTest(position);
    return hit != nullptr ? hit : this;
}

void Page::dispatchChain(Widget* target, Event& event, Handler handler)
{
    for (Widget* w = target; w != nullptr && !event.handled; w = w->parent()) {
        Event local = event;
        const Rect abs = w->absoluteBounds();
        local.x = event.x - abs.x;
        local.y = event.y - abs.y;
        (w->*handler)(local);
        event.handled = local.handled;
    }
}

void Page::sendHoverChain(Widget* target, bool enter)
{
    for (Widget* w = target; w != nullptr; w = w->parent()) {
        if (enter) {
            w->onMouseEnter();
        } else {
            w->onMouseLeave();
        }
    }
}

void Page::refreshHover(const Point& position)
{
    Widget* hit = widgetAt(position);
    if (hit == hoverTarget_) {
        return;
    }
    if (hoverTarget_ != nullptr) {
        sendHoverChain(hoverTarget_, false);
    }
    hoverTarget_ = hit;
    if (hoverTarget_ != nullptr) {
        sendHoverChain(hoverTarget_, true);
    }
}

void Page::pointerMove(const Point& position)
{
    refreshHover(position);
    Widget* target = pressTarget_ != nullptr ? pressTarget_ : hoverTarget_;
    if (target == nullptr) {
        return;
    }
    Event event;
    event.type = EventType::MouseMove;
    event.x = position.x;
    event.y = position.y;
    dispatchChain(target, event, &Widget::onMouseMove);
}

void Page::pointerLeave()
{
    if (hoverTarget_ != nullptr) {
        sendHoverChain(hoverTarget_, false);
        hoverTarget_ = nullptr;
    }
}

bool Page::pointerDown(const Point& position, MouseButton button)
{
    refreshHover(position);
    Widget* hit = widgetAt(position);

    focusVisible_ = false;
    if (focused_ != nullptr) {
        focused_->invalidate();
    }

    Widget* focusCandidate = nullptr;
    for (Widget* w = hit; w != nullptr; w = w->parent()) {
        if (w->focusable() && w->enabled()) {
            focusCandidate = w;
            break;
        }
    }
    setFocus(focusCandidate);

    pressTarget_ = hit;
    Event event;
    event.type = EventType::MouseDown;
    event.x = position.x;
    event.y = position.y;
    event.button = button;
    dispatchChain(hit, event, &Widget::onMouseDown);
    return hit != this || event.handled;
}

void Page::pointerUp(const Point& position, MouseButton button)
{
    Widget* target = pressTarget_;
    pressTarget_ = nullptr;
    if (target == nullptr) {
        return;
    }
    Event event;
    event.type = EventType::MouseUp;
    event.x = position.x;
    event.y = position.y;
    event.button = button;
    dispatchChain(target, event, &Widget::onMouseUp);

    refreshHover(position);
    if (widgetAt(position) == target && target->enabled()) {
        Event click;
        click.type = EventType::Click;
        click.x = position.x;
        click.y = position.y;
        click.button = button;
        dispatchChain(target, click, &Widget::onClick);
    }
}

void Page::pointerDoubleClick(const Point& position)
{
    Widget* hit = widgetAt(position);
    Event event;
    event.type = EventType::DoubleClick;
    event.x = position.x;
    event.y = position.y;
    dispatchChain(hit, event, &Widget::onDoubleClick);
    pointerDown(position, MouseButton::Left);
    pointerUp(position, MouseButton::Left);
}

void Page::wheel(const Point& position, int delta)
{
    Widget* target = widgetAt(position);
    Event event;
    event.type = EventType::Wheel;
    event.x = position.x;
    event.y = position.y;
    event.wheelDelta = delta;
    dispatchChain(target, event, &Widget::onWheel);
}

void Page::collectFocusable(Widget* node, std::vector<Widget*>& out) const
{
    if (!node->visible()) {
        return;
    }
    if (node->focusable() && node->enabled()) {
        out.push_back(node);
    }
    for (const auto& child : node->children()) {
        collectFocusable(child.get(), out);
    }
}

void Page::cycleFocus(bool forward)
{
    std::vector<Widget*> chain;
    collectFocusable(this, chain);
    if (chain.empty()) {
        return;
    }
    focusVisible_ = true;
    if (focused_ != nullptr) {
        focused_->invalidate();
    }
    size_t index = 0;
    for (size_t i = 0; i < chain.size(); ++i) {
        if (chain[i] == focused_) {
            index = i;
            break;
        }
    }
    if (focused_ == nullptr) {
        setFocus(chain.front());
        return;
    }
    const size_t count = chain.size();
    const size_t next = forward ? (index + 1) % count : (index + count - 1) % count;
    setFocus(chain[next]);
}

bool Page::keyDown(unsigned key, bool ctrl, bool shift, bool alt)
{
    if (key == Key::Tab && !ctrl && !alt) {
        cycleFocus(!shift);
        return true;
    }
    if (focused_ == nullptr) {
        return false;
    }
    Event event;
    event.type = EventType::KeyDown;
    event.key = key;
    event.ctrl = ctrl;
    event.shift = shift;
    event.alt = alt;
    dispatchChain(focused_, event, &Widget::onKeyDown);
    return event.handled;
}

void Page::keyChar(wchar_t ch)
{
    if (focused_ == nullptr) {
        return;
    }
    Event event;
    event.type = EventType::KeyChar;
    event.ch = ch;
    dispatchChain(focused_, event, &Widget::onKeyChar);
}

CursorShape Page::cursorAtPoint(const Point& position) const
{
    Widget* w = const_cast<Page*>(this)->widgetAt(position);
    if (w == nullptr || w == this) {
        return CursorShape::Arrow;
    }
    const Rect abs = w->absoluteBounds();
    return w->cursorAt(Point{ position.x - abs.x, position.y - abs.y });
}

void Page::imeComposition(const std::wstring& text)
{
    if (focused_ != nullptr) {
        focused_->onImeComposition(text);
    }
}

void Page::imeCommit(const std::wstring& text)
{
    if (focused_ != nullptr && !text.empty()) {
        focused_->onImeCommit(text);
    }
}

void Page::imeEnd()
{
    if (focused_ != nullptr) {
        focused_->onImeEnd();
    }
}

bool Page::focusedCaretRect(Rect& pageRect) const
{
    if (focused_ == nullptr) {
        return false;
    }
    return focused_->caretRect(pageRect);
}

void Page::setFocus(Widget* widget)
{
    if (focused_ == widget) {
        return;
    }
    if (focused_ != nullptr) {
        focused_->onImeEnd();
        focused_->onBlur();
        focused_->invalidate();
    }
    focused_ = widget;
    if (focused_ != nullptr) {
        focused_->onFocus();
        focused_->invalidate();
    }
}

} // namespace ui