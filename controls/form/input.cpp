#include "controls/form/input.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "render/font_cache.h"
#include "render/painter.h"
#include "theme/tokens.h"
#include "window/clipboard.h"

namespace ui {

namespace {
constexpr float kPaddingX = 10.0f;
constexpr unsigned kBlinkMs = 530;
} // namespace

Input::Input(std::wstring text) : placeholder_(L"")
{
    edit_.setText(std::move(text));
    setFocusable(true);
    setCursor(CursorShape::IBeam);
}

Input::~Input()
{
    blinkTimer_.stop();
}

void Input::setText(std::wstring text)
{
    composition_.clear();
    if (edit_.text() == text) {
        return;
    }
    edit_.setText(std::move(text));
    scrollX_ = 0.0f;
    invalidate();
}

void Input::setPlaceholder(std::wstring placeholder)
{
    if (placeholder_ == placeholder) {
        return;
    }
    placeholder_ = std::move(placeholder);
    invalidate();
}

void Input::setFlush(bool flush)
{
    if (flush_ == flush) {
        return;
    }
    flush_ = flush;
    invalidate();
}

void Input::setSurfaceTint(Color background, Color border)
{
    hasSurfaceTint_ = true;
    tintBg_ = background;
    tintBorder_ = border;
    invalidate();
}

void Input::clearSurfaceTint()
{
    if (!hasSurfaceTint_) {
        return;
    }
    hasSurfaceTint_ = false;
    invalidate();
}

void Input::setReadOnly(bool readOnly)
{
    if (readOnly_ == readOnly) {
        return;
    }
    readOnly_ = readOnly;
    invalidate();
}

void Input::setMaxLength(std::size_t maxLength)
{
    edit_.setMaxLength(maxLength);
}

void Input::setOnChanged(std::function<void(const std::wstring&)> callback)
{
    onChanged_ = std::move(callback);
}

void Input::setOnSubmit(std::function<void(const std::wstring&)> callback)
{
    onSubmit_ = std::move(callback);
}

void Input::setOnFocusChanged(std::function<void(bool)> callback)
{
    onFocusChanged_ = std::move(callback);
}

void Input::selectAll()
{
    edit_.selectAll();
    resetBlink();
    invalidate();
}

Size Input::preferredSize() const
{
    const theme::Tokens& t = theme::tokens();
    const Size measured = render::measureText(t.fontFamily, t.fontSizeBase, false, edit_.text());
    const float width = std::max(120.0f, measured.width + kPaddingX * 2.0f + 4.0f);
    return Size{ width + padding().left + padding().right, t.controlHeight + padding().top + padding().bottom };
}

Rect Input::textArea() const
{
    if (flush_) {
        return Rect{ 0.0f, 0.0f, width(), height() };
    }
    return Rect{ kPaddingX, 0.0f, std::max(0.0f, width() - kPaddingX * 2.0f), height() };
}

float Input::prefixWidth(std::size_t count) const
{
    const theme::Tokens& t = theme::tokens();
    if (count == 0) {
        return 0.0f;
    }
    const std::wstring prefix = edit_.text().substr(0, count);
    return render::measureText(t.fontFamily, t.fontSizeBase, false, prefix).width;
}

std::size_t Input::indexFromX(float localX) const
{
    const Rect area = textArea();
    const float target = localX - area.x + scrollX_;
    const std::wstring& text = edit_.text();
    float bestDistance = 1e9f;
    std::size_t bestIndex = 0;
    for (std::size_t i = 0; i <= text.size(); ++i) {
        const float w = prefixWidth(i);
        const float distance = std::abs(w - target);
        if (distance < bestDistance) {
            bestDistance = distance;
            bestIndex = i;
        }
    }
    return bestIndex;
}

void Input::updateCaretFromX(float x, bool keepAnchor)
{
    composition_.clear();
    edit_.setCaret(indexFromX(x), keepAnchor);
    resetBlink();
    invalidate();
}

void Input::updateScroll()
{
    const theme::Tokens& t = theme::tokens();
    const Rect area = textArea();
    const float compWidth = composition_.empty()
                                ? 0.0f
                                : render::measureText(t.fontFamily, t.fontSizeBase, false, composition_).width;
    const std::size_t anchorIndex = composition_.empty()
                                        ? edit_.caret()
                                        : (edit_.hasSelection() ? edit_.selectionStart() : edit_.caret());
    const float caretX = prefixWidth(anchorIndex) + compWidth;
    const float visible = std::max(0.0f, area.width - 2.0f);
    if (caretX - scrollX_ > visible) {
        scrollX_ = caretX - visible;
    }
    if (caretX < scrollX_) {
        scrollX_ = caretX;
    }
    const float total = prefixWidth(edit_.text().size()) + compWidth;
    if (total <= visible) {
        scrollX_ = 0.0f;
    }
    scrollX_ = std::max(0.0f, scrollX_);
}

void Input::notifyChanged()
{
    if (onChanged_) {
        onChanged_(edit_.text());
    }
}

void Input::resetBlink()
{
    caretOn_ = true;
    if (focused()) {
        blinkTimer_.start(kBlinkMs, [this] {
            caretOn_ = !caretOn_;
            invalidate();
        });
    }
}

void Input::onMouseEnter()
{
    hover_ = true;
    invalidate();
}

void Input::onMouseLeave()
{
    hover_ = false;
    invalidate();
}

void Input::onMouseDown(Event& event)
{
    if (event.button != MouseButton::Left) {
        return;
    }
    dragging_ = true;
    updateCaretFromX(event.x, event.shift);
    event.handled = true;
}

void Input::onMouseMove(Event& event)
{
    if (dragging_) {
        updateCaretFromX(event.x, true);
    }
}

void Input::onMouseUp(Event& event)
{
    if (dragging_) {
        dragging_ = false;
        event.handled = true;
    }
}

void Input::onDoubleClick(Event&)
{
    edit_.selectAll();
    resetBlink();
    invalidate();
}

void Input::onKeyDown(Event& event)
{
    composition_.clear();
    const bool shift = event.shift;
    bool changed = false;
    switch (event.key) {
    case Key::Left:
        changed = edit_.moveCaretHorizontal(-1, shift);
        event.handled = true;
        break;
    case Key::Right:
        changed = edit_.moveCaretHorizontal(1, shift);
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
        if (!readOnly_) {
            changed = edit_.backspace();
            if (changed) {
                notifyChanged();
            }
        }
        event.handled = true;
        break;
    case Key::Delete:
        if (!readOnly_) {
            changed = edit_.deleteForward();
            if (changed) {
                notifyChanged();
            }
        }
        event.handled = true;
        break;
    case Key::Enter:
        event.handled = true;
        if (onSubmit_) {
            onSubmit_(edit_.text());
        }
        return;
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
                    notifyChanged();
                    changed = true;
                }
            }
            event.handled = true;
            return;
        }
        break;
    case Key::V:
        if (event.ctrl && !readOnly_) {
            const std::wstring clip = platform::clipboardText();
            if (!clip.empty() && edit_.insert(clip)) {
                notifyChanged();
                changed = true;
            }
            event.handled = true;
            break;
        }
        break;
    default:
        break;
    }
    if (event.handled) {
        if (changed || shift) {
            resetBlink();
        }
        invalidate();
    }
}

void Input::onKeyChar(Event& event)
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

void Input::onFocus()
{
    resetBlink();
    if (onFocusChanged_) {
        onFocusChanged_(true);
    }
}

void Input::onBlur()
{
    blinkTimer_.stop();
    dragging_ = false;
    caretOn_ = false;
    composition_.clear();
    if (onFocusChanged_) {
        onFocusChanged_(false);
    }
}

void Input::onImeComposition(const std::wstring& text)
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

void Input::onImeCommit(const std::wstring& text)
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

void Input::onImeEnd()
{
    if (composition_.empty()) {
        return;
    }
    composition_.clear();
    resetBlink();
    invalidate();
}

bool Input::caretRect(Rect& pageRect) const
{
    const Rect abs = absoluteBounds();
    const Rect area = textArea();
    const float compWidth = composition_.empty()
                                ? 0.0f
                                : render::measureText(theme::tokens().fontFamily, theme::tokens().fontSizeBase, false,
                                                      composition_)
                                      .width;
    pageRect = Rect{ abs.x + area.x + prefixWidth(edit_.caret()) + compWidth - scrollX_, abs.y, 2.0f, height() };
    return true;
}

void Input::paintSelf(Painter& painter)
{
    const theme::Tokens& t = theme::tokens();
    const Rect rect{ 0.0f, 0.0f, width(), height() };
    const bool active = enabled();

    if (!flush_) {
        const bool isFocused = focused();
        Color bg = hasSurfaceTint_ ? tintBg_ : t.controlBg;
        Color border = hasSurfaceTint_ ? tintBorder_ : (hover_ ? t.controlBorderHover : t.controlBorder);
        if (!active) {
            bg = t.controlDisabledBg;
            border = t.controlBorder.withAlpha(18);
        } else if (isFocused) {
            if (!hasSurfaceTint_) {
                bg = t.controlBgHover;
            }
            border = t.accent;
        } else if (hover_ && !hasSurfaceTint_) {
            bg = t.controlBgHover;
        }
        painter.fillRoundRect(rect, t.radiusDefault, bg);
        painter.strokeRoundRect(Rect::fromLTRB(0.5f, 0.5f, width() - 0.5f, height() - 0.5f), t.radiusDefault, border,
                                1.0f);
        if (isFocused) {
            painter.strokeRoundRect(Rect::fromLTRB(1.5f, 1.5f, width() - 1.5f, height() - 1.5f), t.radiusDefault,
                                    t.focusRing, 2.0f);
        }
    }

    const Rect area = textArea();
    if (area.width <= 0.0f) {
        return;
    }
    updateScroll();
    const std::wstring& text = edit_.text();
    const Color textColor = active ? t.textPrimary : t.textDisabled;

    painter.save();
    painter.clipRect(area);
    const bool composing = !composition_.empty();
    if (text.empty() && !composing) {
        if (!placeholder_.empty()) {
            painter.drawText(placeholder_, Rect{ area.x, 0.0f, area.width, height() }, t.textTertiary, t.fontSizeBase,
                             FontWeight::Regular, TextAlign::Left, TextVAlign::Middle, true);
        }
    } else if (composing) {
        const std::size_t selStart = edit_.hasSelection() ? edit_.selectionStart() : edit_.caret();
        const std::size_t selEnd = edit_.hasSelection() ? edit_.selectionEnd() : edit_.caret();
        if (selStart > 0) {
            painter.drawText(text.substr(0, selStart),
                             Rect{ area.x - scrollX_, 0.0f, prefixWidth(selStart) + 4.0f, height() }, textColor,
                             t.fontSizeBase, FontWeight::Regular, TextAlign::Left, TextVAlign::Middle, false);
        }
        const float compX = area.x + prefixWidth(selStart) - scrollX_;
        const float compW = render::measureText(t.fontFamily, t.fontSizeBase, false, composition_).width;
        painter.drawText(composition_, Rect{ compX, 0.0f, compW + 4.0f, height() }, textColor, t.fontSizeBase,
                         FontWeight::Regular, TextAlign::Left, TextVAlign::Middle, false);
        painter.fillRect(Rect{ compX, height() - 7.0f, std::max(1.0f, compW), 1.0f }, t.accent);
        if (selEnd < text.size()) {
            const std::wstring suffix = text.substr(selEnd);
            const float suffixW = render::measureText(t.fontFamily, t.fontSizeBase, false, suffix).width;
            painter.drawText(suffix, Rect{ compX + compW, 0.0f, suffixW + 4.0f, height() }, textColor, t.fontSizeBase,
                             FontWeight::Regular, TextAlign::Left, TextVAlign::Middle, false);
        }
    } else {
        if (edit_.hasSelection()) {
            const float x1 = area.x + prefixWidth(edit_.selectionStart()) - scrollX_;
            const float x2 = area.x + prefixWidth(edit_.selectionEnd()) - scrollX_;
            painter.fillRect(Rect{ x1, 5.0f, std::max(1.0f, x2 - x1), height() - 10.0f }, t.selectBg);
        }
        painter.drawText(text, Rect{ area.x - scrollX_, 0.0f, prefixWidth(text.size()) + 4.0f, height() }, textColor,
                         t.fontSizeBase, FontWeight::Regular, TextAlign::Left, TextVAlign::Middle, false);
    }
    if (focused() && caretOn_ && active) {
        float caretX = area.x + prefixWidth(edit_.caret()) - scrollX_;
        if (composing) {
            const std::size_t selStart = edit_.hasSelection() ? edit_.selectionStart() : edit_.caret();
            const float compW = render::measureText(t.fontFamily, t.fontSizeBase, false, composition_).width;
            caretX = area.x + prefixWidth(selStart) + compW - scrollX_;
        }
        painter.strokeLine(Point{ caretX, 6.0f }, Point{ caretX, height() - 6.0f }, t.accent, 1.5f);
    }
    painter.restore();
}

} // namespace ui