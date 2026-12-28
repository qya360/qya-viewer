#pragma once

#include <functional>
#include <string>
#include <vector>

#include "base/color.h"
#include "base/text_edit.h"
#include "base/widget.h"
#include "window/timer.h"

namespace ui {

// A styled character range for rich-text editing. Runs are kept non-overlapping.
struct TextRunFormat {
    std::size_t start = 0;
    std::size_t length = 0;
    unsigned flags = 0;
    float fontSize = 0.0f; // 0 = theme base size
    unsigned color = 0;    // 0xRRGGBB, 0 = default text color
};

enum TextFormatFlag : unsigned {
    kTextFormatBold = 1u,
    kTextFormatItalic = 2u,
    kTextFormatUnderline = 4u,
    kTextFormatStrike = 8u,
};

// Multi-line text editor with soft wrapping, caret/selection, clipboard and scrolling.
// Shares the TextEdit model with Input; only layout and vertical navigation differ.
class TextArea : public Widget {
public:
    explicit TextArea(std::wstring text = L"");
    ~TextArea() override;

    void setText(std::wstring text);
    void setTextWithFormats(std::wstring text, std::vector<TextRunFormat> formats);
    const std::wstring& text() const { return edit_.text(); }
    void setPlaceholder(std::wstring placeholder);
    void setReadOnly(bool readOnly);
    bool readOnly() const { return readOnly_; }
    // Flush text areas have no frame/background (used inside composites / inline editors).
    void setFlush(bool flush);
    bool flush() const { return flush_; }
    // Optional product tint (e.g. colored sticky note card) overriding the control surface.
    void setSurfaceTint(Color background, Color border);
    void clearSurfaceTint();
    void setOnChanged(std::function<void(const std::wstring&)> callback);
    void setFormats(std::vector<TextRunFormat> formats);
    const std::vector<TextRunFormat>& formats() const { return formats_; }
    bool hasSelection() const { return edit_.hasSelection(); }
    // Toggles a style flag on the current selection; returns false when nothing is selected.
    bool toggleSelectionFormat(unsigned flag);
    bool setSelectionFontSize(float size);
    bool setSelectionColor(unsigned rgb);
    float selectionFontSize() const;
    unsigned selectionColor() const;
    // Common format flags for the selection, or the flags at the caret when collapsed.
    unsigned selectionFormatFlags() const;
    void setOnSelectionChanged(std::function<void()> callback);
    std::size_t selectionStart() const { return edit_.hasSelection() ? edit_.selectionStart() : edit_.caret(); }
    std::size_t selectionEnd() const { return edit_.hasSelection() ? edit_.selectionEnd() : edit_.caret(); }
    void setSelection(std::size_t start, std::size_t end);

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
    float measureStyledRange(std::size_t start, std::size_t count) const;
    unsigned formatFlagsAt(std::size_t pos) const;
    float formatFontSizeAt(std::size_t pos) const;
    unsigned formatColorAt(std::size_t pos) const;
    void drawStyledLine(Painter& painter, const Rect& area, float y, float lineHeight, std::size_t start,
                        std::size_t end, const Color& color) const;
    void adjustFormatsForEdit(const std::wstring& oldText, const std::wstring& newText);
    std::size_t indexFromPoint(float localX, float localY);
    void moveCaretVertical(int direction, bool keepAnchor);
    void updateScroll();
    void resetBlink();
    void notifyChanged();
    void notifySelectionChanged();

    TextEdit edit_;
    std::wstring placeholder_;
    std::wstring composition_;
    int measuredGeneration_ = -1;
    int linesGeneration_ = 0;
    float linesWidth_ = -1.0f;
    std::vector<Line> lines_;
    bool hover_ = false;
    bool readOnly_ = false;
    bool flush_ = false;
    bool hasSurfaceTint_ = false;
    Color tintBg_;
    Color tintBorder_;
    bool dragging_ = false;
    bool caretOn_ = true;
    std::vector<TextRunFormat> formats_;
    float scrollY_ = 0.0f;
    platform::Timer blinkTimer_;
    std::function<void(const std::wstring&)> onChanged_;
    std::function<void()> onSelectionChanged_;
};

} // namespace ui