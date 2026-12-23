#pragma once

#include <cstddef>
#include <string>

namespace ui {

// Editable text model shared by single-line and multi-line editors: text buffer, caret,
// selection anchor and the basic editing operations. It knows nothing about drawing,
// input devices or the OS clipboard.
class TextEdit {
public:
    void setText(std::wstring text);
    const std::wstring& text() const { return text_; }

    std::size_t caret() const { return caret_; }
    std::size_t anchor() const { return anchor_; }
    bool hasSelection() const { return caret_ != anchor_; }
    std::size_t selectionStart() const { return caret_ < anchor_ ? caret_ : anchor_; }
    std::size_t selectionEnd() const { return caret_ < anchor_ ? anchor_ : caret_; }
    std::wstring selectedText() const;

    void setCaret(std::size_t index, bool keepAnchor = false);
    void selectAll();
    void clearSelection() { anchor_ = caret_; }

    void setMaxLength(std::size_t maxLength) { maxLength_ = maxLength; }
    std::size_t maxLength() const { return maxLength_; }

    // Replaces the selection (or inserts at the caret); returns true when text changed.
    bool insert(const std::wstring& text);
    bool backspace();
    bool deleteForward();
    // Moves the caret one position; collapses the selection when keepAnchor is false.
    // Returns true when caret or selection changed.
    bool moveCaretHorizontal(int direction, bool keepAnchor);
    bool moveHome(bool keepAnchor);
    bool moveEnd(bool keepAnchor);

private:
    bool eraseSelection();

    std::wstring text_;
    std::size_t caret_ = 0;
    std::size_t anchor_ = 0;
    std::size_t maxLength_ = 0;
};

} // namespace ui