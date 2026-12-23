#pragma once

#include <functional>
#include <vector>

#include "base/event.h"
#include "base/widget.h"

namespace ui {

// Root container of a window's widget tree. Routes pointer, hover, focus and keyboard
// events; it never knows about the OS window (that is platform::WindowHost).
class Page : public Widget {
public:
    struct ScreenAnchor {
        Rect rect; // logical screen coordinates
        float scale = 1.0f;
    };

    Page();

    // The host supplies how to map a page-local rect to screen coordinates (used by
    // controls that open top-level popups, e.g. Select).
    void setScreenLocator(std::function<ScreenAnchor(const Rect&)> locator);
    bool locateOnScreen(const Rect& localRect, ScreenAnchor& out) const;

    // Coordinates are logical pixels relative to the page origin.
    void pointerMove(const Point& position);
    void pointerLeave();
    bool pointerDown(const Point& position, MouseButton button = MouseButton::Left);
    void pointerUp(const Point& position, MouseButton button = MouseButton::Left);
    // Drops the pressed widget without firing a click (used when a drag gesture wins).
    void cancelPress() { pressTarget_ = nullptr; }
    void pointerDoubleClick(const Point& position);
    void wheel(const Point& position, int delta);
    bool keyDown(unsigned key, bool ctrl, bool shift, bool alt);
    void keyChar(wchar_t ch);
    CursorShape cursorAtPoint(const Point& position) const;

    // Input-method composition routed to the focused widget. `focusedCaretRect`
    // returns the page-local caret rectangle for candidate-window placement.
    void imeComposition(const std::wstring& text);
    void imeCommit(const std::wstring& text);
    void imeEnd();
    bool focusedCaretRect(Rect& pageRect) const;

    Widget* focusedWidget() const { return focused_; }
    void setFocus(Widget* widget);
    // True only when focus was moved through the keyboard (focus-visible semantics):
    // focus rings are hidden after pointer clicks to keep the mouse-driven look clean.
    bool focusVisible() const { return focusVisible_; }
    Widget* hoveredWidget() const { return hoverTarget_; }

    // Collects every focusable + enabled widget in tree order.
    void collectFocusable(Widget* node, std::vector<Widget*>& out) const;

private:
    using Handler = void (Widget::*)(Event&);

    Widget* widgetAt(const Point& position);
    void refreshHover(const Point& position);
    void dispatchChain(Widget* target, Event& event, Handler handler);
    void sendHoverChain(Widget* target, bool enter);
    void cycleFocus(bool forward);

    Widget* pressTarget_ = nullptr;
    Widget* hoverTarget_ = nullptr;
    Widget* focused_ = nullptr;
    bool focusVisible_ = false;
    std::function<ScreenAnchor(const Rect&)> screenLocator_;
};

} // namespace ui