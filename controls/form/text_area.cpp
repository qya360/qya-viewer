#include "controls/form/text_area.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "window/clipboard.h"
#include "render/font_cache.h"
#include "render/painter.h"
#include "theme/tokens.h"

namespace ui {

namespace {
constexpr float kPaddingX = 10.0f;
constexpr float kPaddingY = 8.0f;
constexpr unsigned kBlinkMs = 530;
} // namespace

TextArea::TextArea(std::wstring text)
{
    edit_.setText(std::move(text));
    setFocusable(true);
    setCursor(CursorShape::IBeam);
}

TextArea::~TextArea()
{
    blinkTimer_.stop();
}

void TextArea::setText(std::wstring text)
{
    composition_.clear();
    if (edit_.text() == text) {
        return;
    }
    edit_.setText(std::move(text));
    scrollY_ = 0.0f;
    invalidate();
}

void TextArea::setPlaceholder(std::wstring placeholder)
{
    if (placeholder_ == placeholder) {
        return;
    }
    placeholder_ = std::move(placeholder);
    invalidate();
}

void TextArea::setReadOnly(bool readOnly)
{
    if (readOnly_ == readOnly) {
        return;
    }
    readOnly_ = readOnly;
    invalidate();
}

void TextArea::setOnChanged(std::function<void(const std::wstring&)> callback)
{
    onChanged_ = std::move(callback);
}

Size TextArea::preferredSize() const
{
    return Size{ 220.0f + padding().left + padding().right, 120.0f + padding().top + padding().bottom };
}

Rect TextArea::contentArea() const
{
    return Rect{ kPaddingX, kPaddingY, std::max(0.0f, width() - kPaddingX * 2.0f),
                 std::max(0.0f, height() - kPaddingY * 2.0f) };
}

float TextArea::lineHeight() const
{
    const theme::Tokens& t = theme::tokens();
    return t.fontSizeBase * 1.55f;
}

float TextArea::measureRange(std::size_t start, std::size_t count) const
{
    const theme::Tokens& t = theme::tokens();
    if (count == 0) {
        return 0.0f;
    }
    return render::measureText(t.fontFamily, t.fontSizeBase, false, edit_.text().substr(start, count)).width;
}

const std::vector<TextArea::Line>& TextArea::layoutLines()
{
    const float maxWidth = std::max(1.0f, contentArea().width);
    if (measuredGeneration_ == linesGeneration_ && linesWidth_ == maxWidth) {
        return lines_;
    }
    lines_.clear();
    measuredGeneration_ = linesGeneration_;
    linesWidth_ = maxWidth;

    const std::wstring& text = edit_.text();
    if (text.empty()) {
        lines_.push_back(Line{ 0, 0 });
        return lines_;
    }
    const theme::Tokens& t = theme::tokens();
    std::size_t lineStart = 0;
    float cursor = 0.0f;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const wchar_t ch = text[i];
        if (ch == L'\n') {
            lines_.push_back(Line{ lineStart, i });
            lineStart = i + 1;
            cursor = 0.0f;
            continue;
        }
        const float charWidth = render::measureText(t.fontFamily, t.fontSizeBase, false, std::wstring(1, ch)).width;
        if (cursor + charWidth > maxWidth && i > lineStart) {
            lines_.push_back(Line{ lineStart, i });
            lineStart = i;
            cursor = 0.0f;
        }
        cursor += charWidth;
    }
    lines_.push_back(Line{ lineStart, text.size() });
    return lines_;
}

std::size_t TextArea::indexFromPoint(float localX, float localY)
{
    const std::vector<Line>& lines = layoutLines();
    const Rect area = contentArea();
    const float lh = lineHeight();
    int lineIndex = static_cast<int>((localY - area.y + scrollY_) / lh);
    lineIndex = std::clamp(lineIndex, 0, static_cast<int>(lines.size()) - 1);
    const Line& line = lines[static_cast<std::size_t>(lineIndex)];
    const float target = localX - area.x;
    std::size_t best = line.start;
    float bestDistance = 1e9f;
    for (std::size_t i = line.start; i <= line.end; ++i) {
        const float w = measureRange(line.start, i - line.start);
        const float distance = std::abs(w - target);
        if (distance < bestDistance) {
            bestDistance = distance;
            best = i;
        }
    }
    return best;
}

void TextArea::moveCaretVertical(int direction, bool keepAnchor)
{
    const std::vector<Line>& lines = layoutLines();
    const std::size_t caret = edit_.caret();
    int lineIndex = 0;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (caret >= lines[i].start && caret <= lines[i].end) {
            lineIndex = static_cast<int>(i);
            break;
        }
    }
    const float x = measureRange(lines[static_cast<std::size_t>(lineIndex)].start,
                                 caret - lines[static_cast<std::size_t>(lineIndex)].start);
    const int targetLine = std::clamp(lineIndex + direction, 0, static_cast<int>(lines.size()) - 1);
    if (targetLine == lineIndex) {
        edit_.setCaret(caret, keepAnchor);
        return;
    }
    const Line& line = lines[static_cast<std::size_t>(targetLine)];
    std::size_t best = line.start;
    float bestDistance = 1e9f;
    for (std::size_t i = line.start; i <= line.end; ++i) {
        const float w = measureRange(line.start, i - line.start);
        const float distance = std::abs(w - x);
        if (distance < bestDistance) {
            bestDistance = distance;
            best = i;
        }
    }
    edit_.setCaret(best, keepAnchor);
}

void TextArea::updateScroll()
{
    const std::vector<Line>& lines = layoutLines();
    const Rect area = contentArea();
    const std::size_t caret = edit_.caret();
    int lineIndex = 0;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (caret >= lines[i].start && caret <= lines[i].end) {
            lineIndex = static_cast<int>(i);
            break;
        }
    }
    const float lh = lineHeight();
    const float caretTop = static_cast<float>(lineIndex) * lh;
    const float caretBottom = caretTop + lh;
    if (caretBottom - scrollY_ > area.height) {
        scrollY_ = caretBottom - area.height;
    }
    if (caretTop < scrollY_) {
        scrollY_ = caretTop;
    }
    const float total = static_cast<float>(lines.size()) * lh;
    scrollY_ = std::clamp(scrollY_, 0.0f, std::max(0.0f, total - area.height));
}

void TextArea::resetBlink()
{
    caretOn_ = true;
    if (focused()) {
        blinkTimer_.start(kBlinkMs, [this] {
            caretOn_ = !caretOn_;
            invalidate();
        });
    }
}

void TextArea::notifyChanged()
{
    ++linesGeneration_;
    if (onChanged_) {
        onChanged_(edit_.text());
    }
}

void TextArea::onMouseEnter()
{
    hover_ = true;
    invalidate();
}

void TextArea::onMouseLeave()
{
    hover_ = false;
    invalidate();
}

void TextArea::onMouseDown(Event& event)
{
    if (event.button != MouseButton::Left) {
        return;
    }
    dragging_ = true;
    composition_.clear();
    edit_.setCaret(indexFromPoint(event.x, event.y), event.shift);
    resetBlink();
    invalidate();
    event.handled = true;
}

void TextArea::onMouseMove(Event& event)
{
    if (dragging_) {
        edit_.setCaret(indexFromPoint(event.x, event.y), true);
        resetBlink();
        invalidate();
    }
}

void TextArea::onMouseUp(Event& event)
{
    if (dragging_) {
        dragging_ = false;
        event.handled = true;
    }
}

void TextArea::onWheel(Event& event)
{
    const float step = lineHeight() * 2.0f;
    scrollY_ -= event.wheelDelta > 0 ? step : -step;
    updateScroll();
    invalidate();
    event.handled = true;
}

void TextArea::onKeyDown(Event& event)
{
    composition_.clear();
    const bool shift = event.shift;
    bool changed = false;
    bool textChanged = false;
    switch (event.key) {
    case Key::Left:
        changed = edit_.moveCaretHorizontal(-1, shift);
        event.handled = true;
        break;
    case Key::Right:
        changed = edit_.moveCaretHorizontal(1, shift);
        event.handled = true;
        break;
    case Key::Up:
        moveCaretVertical(-1, shift);
        changed = true;
        event.handled = true;
        break;
    case Key::Down:
        moveCaretVertical(1, shift);
        changed = true;
        event.handled = true;
        break;
    case Key::Home:
        changed = edit_.moveHome(shift);
        event.handled = true;
        break;
    case Key::End:
        changed = edit_.moveEnd(shift);
        event.handled = true;
        break;
    case Key::Backspace:
        if (!readOnly_ && edit_.backspace()) {
            textChanged = true;
            changed = true;
        }
        event.handled = true;
        break;
    case Key::Delete:
        if (!readOnly_ && edit_.deleteForward()) {
            textChanged = true;
            changed = true;
        }
        event.handled = true;
        break;
    case Key::Enter:
        if (!readOnly_) {
            edit_.insert(L"\n");
            textChanged = true;
            changed = true;
        }
        event.handled = true;
        break;
    case Key::A:
        if (event.ctrl) {
            edit_.selectAll();
            changed = true;
            event.handled = true;
        }
        break;
    case Key::C:
        if (event.ctrl) {
            const std::wstring selection = edit_.selectedText();
            if (!selection.empty()) {
                platform::setClipboardText(selection);
            }
            event.handled = true;
            return;
        }
        break;
    case Key::X:
        if (event.ctrl && !readOnly_) {
            const std::wstring selection = edit_.selectedText();
            if (!selection.empty()) {
                platform::setClipboardText(selection);
                if (edit_.insert(L"")) {
                    textChanged = true;
                    changed = true;
                }
            }
            event.handled = true;
            break;
        }
        break;
    case Key::V:
        if (event.ctrl && !readOnly_) {
            const std::wstring clip = platform::clipboardText();
            if (!clip.empty() && edit_.insert(clip)) {
                textChanged = true;
                changed = true;
            }
            event.handled = true;
            break;
        }
        break;
    default:
        break;
    }
    if (textChanged) {
        notifyChanged();
    }
    if (event.handled) {
        if (changed || shift) {
            resetBlink();
        }
        invalidate();
    }
}

void TextArea::onKeyChar(Event& event)
{
    const wchar_t ch = event.ch;
    if (readOnly_ || ch < 0x20 || ch == 0x7F) {
        return;
    }
    if (edit_.insert(std::wstring(1, ch))) {
        resetBlink();
        notifyChanged();
        invalidate();
    }
    event.handled = true;
}

void TextArea::onFocus()
{
    resetBlink();
}

void TextArea::onBlur()
{
    blinkTimer_.stop();
    dragging_ = false;
    caretOn_ = false;
    composition_.clear();
}

void TextArea::onImeComposition(const std::wstring& text)
{
    if (readOnly_) {
        return;
    }
    if (composition_ == text) {
        return;
    }
    composition_ = text;
    resetBlink();
    invalidate();
}

void TextArea::onImeCommit(const std::wstring& text)
{
    if (readOnly_ || text.empty()) {
        return;
    }
    composition_.clear();
    if (edit_.insert(text)) {
        resetBlink();
        notifyChanged();
        invalidate();
    }
}

void TextArea::onImeEnd()
{
    if (composition_.empty()) {
        return;
    }
    composition_.clear();
    resetBlink();
    invalidate();
}

bool TextArea::caretRect(Rect& pageRect) const
{
    const Rect abs = absoluteBounds();
    const Rect area = contentArea();
    const float lh = lineHeight();
    const std::vector<Line>& lines = const_cast<TextArea*>(this)->layoutLines();
    const std::size_t caret = edit_.caret();
    std::size_t lineIndex = 0;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (caret >= lines[i].start && caret <= lines[i].end) {
            lineIndex = i;
            break;
        }
    }
    const Line& line = lines[std::min(lineIndex, lines.size() - 1)];
    const float compW = composition_.empty()
                            ? 0.0f
                            : render::measureText(theme::tokens().fontFamily, theme::tokens().fontSizeBase, false,
                                                  composition_)
                                  .width;
    const float x = abs.x + area.x + measureRange(line.start, caret - line.start) + compW;
    const float y = abs.y + area.y + static_cast<float>(lineIndex) * lh - scrollY_;
    pageRect = Rect{ x, y, 2.0f, lh };
    return true;
}

void TextArea::paintSelf(Painter& painter)
{
    const theme::Tokens& t = theme::tokens();
    const Rect rect{ 0.0f, 0.0f, width(), height() };
    const bool active = enabled();
    const bool isFocused = focused();
    Color bg = t.controlBg;
    Color border = hover_ ? t.controlBorderHover : t.controlBorder;
    if (!active) {
        bg = t.controlDisabledBg;
        border = t.controlBorder.withAlpha(18);
    } else if (isFocused) {
        bg = t.controlBgHover;
        border = t.accent;
    } else if (hover_) {
        bg = t.controlBgHover;
    }
    painter.fillRoundRect(rect, t.radiusDefault, bg);
    painter.strokeRoundRect(Rect::fromLTRB(0.5f, 0.5f, width() - 0.5f, height() - 0.5f), t.radiusDefault, border, 1.0f);
    if (isFocused) {
        painter.strokeRoundRect(Rect::fromLTRB(1.5f, 1.5f, width() - 1.5f, height() - 1.5f), t.radiusDefault,
                                t.focusRing, 2.0f);
    }

    const Rect area = contentArea();
    if (area.width <= 0.0f || area.height <= 0.0f) {
        return;
    }
    updateScroll();
    const float lh = lineHeight();
    painter.save();
    painter.clipRect(area);

    if (edit_.text().empty() && composition_.empty() && !placeholder_.empty()) {
        painter.drawText(placeholder_, Rect{ area.x, area.y, area.width, lh }, t.textTertiary, t.fontSizeBase,
                         FontWeight::Regular, TextAlign::Left, TextVAlign::Middle, true);
    } else {
        const std::vector<Line>& lines = layoutLines();
        const std::wstring& text = edit_.text();
        const std::size_t selStart = edit_.selectionStart();
        const std::size_t selEnd = edit_.selectionEnd();
        const bool hasSelection = edit_.hasSelection();
        for (std::size_t i = 0; i < lines.size(); ++i) {
            const float y = area.y + static_cast<float>(i) * lh - scrollY_;
            if (y + lh < area.y || y > area.bottom()) {
                continue;
            }
            const Line& line = lines[i];
            if (line.end > line.start) {
                painter.drawText(text.substr(line.start, line.end - line.start),
                                 Rect{ area.x, y, area.width + 1.0f, lh }, active ? t.textPrimary : t.textDisabled,
                                 t.fontSizeBase, FontWeight::Regular, TextAlign::Left, TextVAlign::Middle, false);
            }
            if (hasSelection && selStart <= line.end && selEnd >= line.start) {
                const std::size_t from = std::max(selStart, line.start);
                const std::size_t to = std::min(selEnd, line.end);
                const float x1 = area.x + measureRange(line.start, from - line.start);
                const float x2 = area.x + measureRange(line.start, to - line.start);
                painter.fillRect(Rect{ x1, y + 2.0f, std::max(1.0f, x2 - x1), lh - 3.0f }, t.selectBg);
            }
            // Redraw the line's text over the selection highlight so glyphs stay readable.
            if (hasSelection && selStart <= line.end && selEnd >= line.start && line.end > line.start) {
                painter.drawText(text.substr(line.start, line.end - line.start),
                                 Rect{ area.x, y, area.width + 1.0f, lh }, active ? t.textPrimary : t.textDisabled,
                                 t.fontSizeBase, FontWeight::Regular, TextAlign::Left, TextVAlign::Middle, false);
            }
        }
        const float compW = composition_.empty()
                                ? 0.0f
                                : render::measureText(t.fontFamily, t.fontSizeBase, false, composition_).width;
        const std::size_t caret = edit_.caret();
        for (std::size_t i = 0; i < lines.size(); ++i) {
            const Line& line = lines[i];
            if (caret >= line.start && caret <= line.end) {
                const float x = area.x + measureRange(line.start, caret - line.start);
                const float y = area.y + static_cast<float>(i) * lh - scrollY_;
                if (isFocused && active && !composition_.empty()) {
                    painter.fillRect(Rect{ x, y + 1.0f, compW + 4.0f, lh - 2.0f }, t.pageGlassTop.withAlpha(235));
                    painter.drawText(composition_, Rect{ x, y, compW + 4.0f, lh }, active ? t.textPrimary : t.textDisabled,
                                     t.fontSizeBase, FontWeight::Regular, TextAlign::Left, TextVAlign::Middle, false);
                    painter.fillRect(Rect{ x, y + lh - 4.0f, std::max(1.0f, compW), 1.0f }, t.accent);
                }
                if (isFocused && caretOn_ && active) {
                    const float caretX = x + compW;
                    painter.strokeLine(Point{ caretX, y + 3.0f }, Point{ caretX, y + lh - 3.0f }, t.accent, 1.5f);
                }
                break;
            }
        }
    }
    painter.restore();
}

} // namespace ui