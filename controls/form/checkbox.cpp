#include "controls/form/checkbox.h"

#include <utility>

#include "render/font_cache.h"
#include "render/painter.h"
#include "theme/tokens.h"

namespace ui {

namespace {
constexpr float kBoxSize = 16.0f;
constexpr float kTextGap = 8.0f;
} // namespace

Checkbox::Checkbox(std::wstring text, bool checked) : text_(std::move(text)), checked_(checked)
{
    setFocusable(true);
    setCursor(CursorShape::Hand);
}

void Checkbox::setChecked(bool checked)
{
    if (checked_ == checked) {
        return;
    }
    checked_ = checked;
    invalidate();
}

void Checkbox::setText(std::wstring text)
{
    if (text_ == text) {
        return;
    }
    text_ = std::move(text);
    invalidate();
}

void Checkbox::setOnChanged(std::function<void(bool)> callback)
{
    onChanged_ = std::move(callback);
}

void Checkbox::toggle()
{
    if (!enabled()) {
        return;
    }
    checked_ = !checked_;
    invalidate();
    if (onChanged_) {
        onChanged_(checked_);
    }
}

Size Checkbox::preferredSize() const
{
    const theme::Tokens& t = theme::tokens();
    float textWidth = 0.0f;
    float textHeight = 0.0f;
    if (!text_.empty()) {
        const Size measured = render::measureText(t.fontFamily, t.fontSizeBase, false, text_);
        textWidth = measured.width;
        textHeight = measured.height > 0.0f ? measured.height : t.fontSizeBase * 1.35f;
    }
    const float width = kBoxSize + (text_.empty() ? 0.0f : kTextGap + textWidth);
    const float height = std::max(kBoxSize, textHeight);
    return Size{ width + padding().left + padding().right, height + padding().top + padding().bottom };
}

void Checkbox::onMouseEnter()
{
    hover_ = true;
    invalidate();
}

void Checkbox::onMouseLeave()
{
    hover_ = false;
    pressed_ = false;
    invalidate();
}

void Checkbox::onMouseDown(Event& event)
{
    if (!enabled()) {
        return;
    }
    pressed_ = true;
    event.handled = true;
    invalidate();
}

void Checkbox::onMouseUp(Event& event)
{
    if (pressed_) {
        pressed_ = false;
        invalidate();
    }
    event.handled = true;
}

void Checkbox::onClick(Event& event)
{
    event.handled = true;
    toggle();
}

void Checkbox::onKeyDown(Event& event)
{
    if (event.key == Key::Space || event.key == Key::Enter) {
        event.handled = true;
        toggle();
    }
}

void Checkbox::paintSelf(Painter& painter)
{
    const theme::Tokens& t = theme::tokens();
    const float boxY = (height() - kBoxSize) * 0.5f;
    const Rect box{ 0.0f, boxY, kBoxSize, kBoxSize };
    const bool active = enabled();

    Color fill = checked_ ? (pressed_ ? t.accentPressed : (hover_ ? t.accentHover : t.accent)) : (hover_ ? t.controlBgHover : t.controlBg);
    Color border = checked_ ? Color() : (hover_ ? t.controlBorderHover : t.controlBorder);
    if (!active) {
        fill = checked_ ? t.accent.withAlpha(80) : t.controlDisabledBg;
        border = checked_ ? Color() : t.controlBorder.withAlpha(18);
    }
    painter.fillRoundRect(box, t.radiusSmall, fill);
    if (!border.transparent()) {
        painter.strokeRoundRect(Rect::fromLTRB(0.5f, boxY + 0.5f, kBoxSize - 0.5f, boxY + kBoxSize - 0.5f), t.radiusSmall,
                                border, 1.0f);
    }
    if (checked_) {
        const Color mark = active ? t.textOnAccent : t.textDisabled;
        painter.strokeLine(Point{ 4.0f, boxY + 8.2f }, Point{ 6.9f, boxY + 11.0f }, mark, 1.8f);
        painter.strokeLine(Point{ 6.9f, boxY + 11.0f }, Point{ 12.0f, boxY + 5.2f }, mark, 1.8f);
    }
    if (focused()) {
        painter.strokeRoundRect(Rect::fromLTRB(-1.5f, boxY - 1.5f, kBoxSize + 1.5f, boxY + kBoxSize + 1.5f),
                                t.radiusSmall + 1.0f, t.focusRing, 1.5f);
    }
    if (!text_.empty()) {
        painter.drawText(text_, Rect{ kBoxSize + kTextGap, 0.0f, width() - kBoxSize - kTextGap, height() },
                         active ? t.textPrimary : t.textDisabled, t.fontSizeBase, FontWeight::Regular, TextAlign::Left,
                         TextVAlign::Middle, true);
    }
}

} // namespace ui