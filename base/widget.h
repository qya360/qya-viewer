#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "base/event.h"
#include "base/geometry.h"

namespace ui {

class Layout;
class Page;
class Painter;

// Base of every control and container. Coordinates: a widget's bounds are expressed
// in its parent's coordinate space; children are painted translated by their bounds.
class Widget {
public:
    Widget();
    virtual ~Widget();
    Widget(const Widget&) = delete;
    Widget& operator=(const Widget&) = delete;

    // --- geometry -----------------------------------------------------------
    void setBounds(const Rect& bounds);
    const Rect& bounds() const { return bounds_; }
    void setPosition(float x, float y);
    void setSize(float width, float height);
    float width() const { return bounds_.width; }
    float height() const { return bounds_.height; }
    Rect absoluteBounds() const;

    // --- state --------------------------------------------------------------
    void setVisible(bool visible);
    bool visible() const { return visible_; }
    bool effectivelyVisible() const;
    void setEnabled(bool enabled);
    bool enabled() const { return enabled_; }
    void setHitTransparent(bool transparent);
    bool hitTransparent() const { return hitTransparent_; }
    void setCursor(CursorShape cursor) { cursor_ = cursor; }
    CursorShape cursor() const { return cursor_; }
    // Optional hover tip text shown as an overlay near the widget (desktop "title" hint).
    void setTooltip(std::wstring tooltip);
    const std::wstring& tooltip() const { return tooltip_; }
    void setFocusable(bool focusable) { focusable_ = focusable; }
    bool focusable() const { return focusable_; }
    bool focused() const;
    // Focused through keyboard navigation (show focus rings only then).
    bool focusVisible() const;
    void setStretch(float stretch) { stretch_ = stretch; }
    float stretch() const { return stretch_; }
    void setPadding(const Padding& padding) { padding_ = padding; }
    const Padding& padding() const { return padding_; }

    // --- tree ---------------------------------------------------------------
    Widget* add(std::unique_ptr<Widget> child);
    // Removes and destroys all children. Used by pages that rebuild variable lists.
    void clearChildren();
    template <typename T, typename... Args>
    T* add(Args&&... args)
    {
        auto ptr = std::make_unique<T>(std::forward<Args>(args)...);
        T* raw = ptr.get();
        add(std::move(ptr));
        return raw;
    }
    const std::vector<std::unique_ptr<Widget>>& children() const { return children_; }
    Widget* parent() const { return parent_; }
    Page* page() const;
    void setLayout(std::unique_ptr<Layout> layout);
    Layout* layout() const { return layout_.get(); }
    void applyLayout();
    virtual Size preferredSize() const;

    // --- painting -----------------------------------------------------------
    void paint(Painter& painter);
    void invalidate();

    // --- hit testing --------------------------------------------------------
    // `local` is relative to this widget's parent coordinate space (same as bounds()).
    // Returns the deepest hit widget, or nullptr when the point passes through.
    Widget* hitTest(const Point& local);

    // --- event handlers (override points; dispatched by Page) ---------------
    virtual void onMouseEnter();
    virtual void onMouseLeave();
    virtual void onMouseMove(Event& event);
    virtual void onMouseDown(Event& event);
    virtual void onMouseUp(Event& event);
    virtual void onDoubleClick(Event& event);
    virtual void onWheel(Event& event);
    virtual void onClick(Event& event);
    virtual void onKeyDown(Event& event);
    virtual void onKeyChar(Event& event);
    virtual void onFocus();
    virtual void onBlur();
    virtual CursorShape cursorAt(const Point& local) const;

    // --- IME composition (routed by the host through Page) ------------------
    // Text widgets override these to display and commit system input-method text.
    virtual void onImeComposition(const std::wstring& text);
    virtual void onImeCommit(const std::wstring& text);
    virtual void onImeEnd();
    // Page-local rectangle of the text caret, used to place the IME candidate window.
    virtual bool caretRect(Rect& pageRect) const;

    void setInvalidateHandler(std::function<void(const Rect&)> handler);
    // Invalidate only a page-local rectangle (e.g. an animated task bar) so the
    // host can clip repaint work instead of redrawing the whole page.
    void invalidateRect(const Rect& localRect);
    // The host sets the logical damage rectangle before each paint pass so
    // self-drawn pages can skip regions whose pixels cannot change.
    void setPaintDamage(const Rect& rect) { paintDamage_ = rect; }
    Rect paintDamage() const { return paintDamage_; }

protected:
    virtual void paintSelf(Painter& painter);
    // Called after children are painted in this widget's local coordinate space
    // (used by Page to draw top-most overlays such as hover tooltips).
    virtual void paintOverlay(Painter&) {}
    // Optional: clip children to this widget's bounds (scroll viewports). Off by default,
    // matching the legacy renderer where decorations may overflow their box.
    virtual bool clipChildren() const { return false; }

private:
    friend class Page;
    Rect bounds_;
    Padding padding_;
    bool visible_ = true;
    bool enabled_ = true;
    bool hitTransparent_ = false;
    bool focusable_ = false;
    CursorShape cursor_ = CursorShape::Arrow;
    std::wstring tooltip_;
    float stretch_ = 0.0f;
    Widget* parent_ = nullptr;
    std::vector<std::unique_ptr<Widget>> children_;
    std::unique_ptr<Layout> layout_;
    Rect paintDamage_;
    std::function<void(const Rect&)> invalidateHandler_;
};

} // namespace ui