#include "base/text_edit.h"

#include <algorithm>
#include <utility>

namespace ui {

void TextEdit::setText(std::wstring text)
{
    text_ = std::move(text);
    if (maxLength_ > 0 && text_.size() > maxLength_) {
        text_.resize(maxLength_);
    }
    caret_ = text_.size();
    anchor_ = caret_;
}

std::wstring TextEdit::selectedText() const
{
    if (!hasSelection()) {
        return std::wstring();
    }
    return text_.substr(selectionStart(), selectionEnd() - selectionStart());
}

void TextEdit::setCaret(std::size_t index, bool keepAnchor)
{
    caret_ = std::min(index, text_.size());
    if (!keepAnchor) {
        anchor_ = caret_;
    }
}

void TextEdit::selectAll()
{
    anchor_ = 0;
    caret_ = text_.size();
}

bool TextEdit::eraseSelection()
{
    if (!hasSelection()) {
        return false;
    }
    const std::size_t start = selectionStart();
    const std::size_t end = selectionEnd();
    text_.erase(start, end - start);
    caret_ = start;
    anchor_ = start;
    return true;
}

bool TextEdit::insert(const std::wstring& text)
{
    bool changed = eraseSelection();
    if (text.empty()) {
        return changed;
    }
    std::wstring chunk = text;
    if (maxLength_ > 0) {
        const std::size_t room = maxLength_ > text_.size() ? maxLength_ - text_.size() : 0;
        if (chunk.size() > room) {
            chunk.resize(room);
        }
    }
    if (chunk.empty()) {
        return changed;
    }
    text_.insert(caret_, chunk);
    caret_ += chunk.size();
    anchor_ = caret_;
    return true;
}

bool TextEdit::backspace()
{
    if (eraseSelection()) {
        return true;
    }
    if (caret_ == 0) {
        return false;
    }
    text_.erase(caret_ - 1, 1);
    --caret_;
    anchor_ = caret_;
    return true;
}

bool TextEdit::deleteForward()
{
    if (eraseSelection()) {
        return true;
    }
    if (caret_ >= text_.size()) {
        return false;
    }
    text_.erase(caret_, 1);
    anchor_ = caret_;
    return true;
}

bool TextEdit::moveCaretHorizontal(int direction, bool keepAnchor)
{
    const std::size_t beforeCaret = caret_;
    const std::size_t beforeAnchor = anchor_;
    if (!keepAnchor && hasSelection()) {
        caret_ = direction < 0 ? selectionStart() : selectionEnd();
        anchor_ = caret_;
        return beforeCaret != caret_ || beforeAnchor != anchor_;
    }
    if (direction < 0 && caret_ > 0) {
        --caret_;
    } else if (direction > 0 && caret_ < text_.size()) {
        ++caret_;
    }
    if (!keepAnchor) {
        anchor_ = caret_;
    }
    return beforeCaret != caret_ || beforeAnchor != anchor_;
}

bool TextEdit::moveHome(bool keepAnchor)
{
    const std::size_t beforeCaret = caret_;
    const std::size_t beforeAnchor = anchor_;
    caret_ = 0;
    if (!keepAnchor) {
        anchor_ = caret_;
    }
    return beforeCaret != caret_ || beforeAnchor != anchor_;
}

bool TextEdit::moveEnd(bool keepAnchor)
{
    const std::size_t beforeCaret = caret_;
    const std::size_t beforeAnchor = anchor_;
    caret_ = text_.size();
    if (!keepAnchor) {
        anchor_ = caret_;
    }
    return beforeCaret != caret_ || beforeAnchor != anchor_;
}

} // namespace ui