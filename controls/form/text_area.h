#pragma once

#include <functional>
#include <string>
#include <vector>

#include "base/text_edit.h"
#include "base/widget.h"
#include "window/timer.h"

namespace ui {

// Multi-line text editor with soft wrapping, caret/selection, clipboard and scrolling.
// Shares the TextEdit model with Input; only layout and vertical navigation differ.
class TextArea : public Widget {
public:
    explicit TextArea(std::wstring text = L"");
    ~TextArea() override;

    void setText(std::wstring text);
    const std::wstring& text() const { return edit_.text(); }
    void setPlaceholder(std::wstring placeholder);
    void setReadOnly(bool readOnly);
    bool readOnly() const { return readOnly_; }
    void setOnChanged(std::function<void(const std::wstring&)> callback);

    Size preferredSize() const override;

    void onMouseEnter() override;
    void onMouseLeave() override;
    void onMouseDown(Event& event) override;
    void onMouseMove(Event& event) override;
    void onMouseUp(Event& event) override;
    void onWheel(Event& event) override;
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
    struct Line {
        std::size_t start = 0;
        std::size_t end = 0;
    };

    Rect contentArea() const;
    float lineHeight() const;
    const std::vector<Line>& layoutLines();
    float measureRange(std::size_t start, std::size_t count) const;
    std::size_t indexFromPoint(float localX, float localY);
    void moveCaretVertical(int direction, bool keepAnchor);
    void updateScroll();
    void resetBlink();
    void notifyChanged();

    TextEdit edit_;
    std::wstring placeholder_;
    std::wstring composition_;
    int measuredGeneration_ = -1;
    int linesGeneration_ = 0;
    float linesWidth_ = -1.0f;
    std::vector<Line> lines_;
    bool hover_ = false;
    bool readOnly_ = false;
    bool dragging_ = false;
    bool caretOn_ = true;
    float scrollY_ = 0.0f;
    platform::Timer blinkTimer_;
    std::function<void(const std::wstring&)> onChanged_;
};

} // namespace ui