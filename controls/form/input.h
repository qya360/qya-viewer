#pragma once

#include <functional>
#include <string>

#include "base/color.h"
#include "base/text_edit.h"
#include "base/widget.h"
#include "window/timer.h"

namespace ui {

// Single-line text input: self-drawn frame + editing (caret, selection, clipboard,
// horizontal scroll, blinking caret, system IME composition with inline preview).
class Input : public Widget {
public:
    explicit Input(std::wstring text = L"");
    ~Input() override;

    void setText(std::wstring text);
    const std::wstring& text() const { return edit_.text(); }
    void setPlaceholder(std::wstring placeholder);
    const std::wstring& placeholder() const { return placeholder_; }
    // Flush inputs have no frame/background of their own (used inside composites like SearchBox).
    void setFlush(bool flush);
    bool flush() const { return flush_; }
    // Optional product tint (e.g. colored sticky note card) overriding the control surface.
    void setSurfaceTint(Color background, Color border);
    void clearSurfaceTint();
    void setReadOnly(bool readOnly);
    bool readOnly() const { return readOnly_; }
    void setMaxLength(std::size_t maxLength);

    void setOnChanged(std::function<void(const std::wstring&)> callback);
    void setOnSubmit(std::function<void(const std::wstring&)> callback);
    void setOnFocusChanged(std::function<void(bool)> callback);
    void selectAll();

    Size preferredSize() const override;

    void onMouseEnter() override;
    void onMouseLeave() override;
    void onMouseDown(Event& event) override;
    void onMouseMove(Event& event) override;
    void onMouseUp(Event& event) override;
    void onDoubleClick(Event& event) override;
    void onKeyDown(Event& event) override;
    void onKeyChar(Event& event) override;
    void onFocus() override;
    void onBlur() override;
    void onImeComposition(const std::wstring& text) override;
    void onImeCommit(const std::wstring& text) override;
    void onImeEnd() override;
    bool caretRect(Rect& pageRect) const override;
    CursorShape cursorAt(const Point&) const override { return CursorShape::IBeam; }

protected:
    void paintSelf(Painter& painter) override;

private:
    Rect textArea() const;
    std::size_t indexFromX(float localX) const;
    float prefixWidth(std::size_t count) const;
    void updateCaretFromX(float x, bool keepAnchor);
    void updateScroll();
    void notifyChanged();
    void resetBlink();

    TextEdit edit_;
    std::wstring placeholder_;
    std::wstring composition_;
    bool hover_ = false;
    bool flush_ = false;
    bool hasSurfaceTint_ = false;
    Color tintBg_;
    Color tintBorder_;
    bool readOnly_ = false;
    bool dragging_ = false;
    bool caretOn_ = true;
    float scrollX_ = 0.0f;
    platform::Timer blinkTimer_;
    std::function<void(const std::wstring&)> onChanged_;
    std::function<void(const std::wstring&)> onSubmit_;
    std::function<void(bool)> onFocusChanged_;
};

} // namespace ui