#include "controls/form/radio.h"

#include <utility>

#include "render/font_cache.h"
#include "render/painter.h"
#include "theme/tokens.h"

namespace ui {

namespace {
constexpr float kCircleSize = 16.0f;
constexpr float kTextGap = 8.0f;
} // namespace

Radio::Radio(std::wstring text, bool checked) : text_(std::move(text)), checked_(checked)
{
    setFocusable(true);
    setCursor(CursorShape::Hand);
}

void Radio::setChecked(bool checked)
{
    if (checked_ == checked) {
        return;
    }
    checked_ = checked;
    invalidate();
}

void Radio::setText(std::wstring text)
{
    if (text_ == text) {
        return;
    }
    text_ = std::move(text);
    invalidate();
}

void Radio::setOnChanged(std::function<void(bool)> callback)
{
    onChanged_ = std::move(callback);
}

void Radio::select()
{
    if (!enabled() || checked_) {
        return;
    }
    checked_ = true;
    invalidate();
    if (onChanged_) {
        onChanged_(true);
    }
}

Size Radio::preferredSize() const
{
    const theme::Tokens& t = theme::tokens();
    float textWidth = 0.0f;
    float textHeight = 0.0f;
    if (!text_.empty()) {
        const Size measured = render::measureText(t.fontFamily, t.fontSizeBase, false, text_);
        textWidth = measured.width;
        textHeight = measured.height > 0.0f ? measured.height : t.fontSizeBase * 1.35f;
    }
    const float width = kCircleSize + (text_.empty() ? 0.0f : kTextGap + textWidth);
    const float height = std::max(kCircleSize, textHeight);
    return Size{ width + padding().left + padding().right, height + padding().top + padding().bottom };
}

void Radio::onMouseEnter()
{
    hover_ = true;
    invalidate();
}

void Radio::onMouseLeave()
{
    hover_ = false;
    pressed_ = false;
    invalidate();
}

void Radio::onMouseDown(Event& event)
{
    if (!enabled()) {
        return;
    }
    pressed_ = true;
    event.handled = true;
    invalidate();
}

void Radio::onMouseUp(Event& event)
{
    if (pressed_) {
        pressed_ = false;
        invalidate();
    }
    event.handled = true;
}

void Radio::onClick(Event& event)
{
    event.handled = true;
    select();
}

void Radio::onKeyDown(Event& event)
{
    if (event.key == Key::Space || event.key == Key::Enter) {
        event.handled = true;
        select();
    }
}

void Radio::paintSelf(Painter& painter)
{
    const theme::Tokens& t = theme::tokens();
    const float circleY = (height() - kCircleSize) * 0.5f;
    const Rect circle{ 0.0f, circleY, kCircleSize, kCircleSize };
    const bool active = enabled();

    Color fill = checked_ ? t.accent.withAlpha(26) : (hover_ ? t.controlBgHover : t.controlBg);
    Color border = checked_ ? t.accent : (hover_ ? t.controlBorderHover : t.controlBorder);
    if (!active) {
        fill = checked_ ? t.accent.withAlpha(22) : t.controlDisabledBg;
        border = checked_ ? t.accent.withAlpha(80) : t.controlBorder.withAlpha(18);
    }
    const float borderWidth = checked_ ? 1.6f : 1.0f;
    painter.fillEllipse(circle, fill);
    painter.strokeEllipse(Rect::fromLTRB(0.5f, circleY + 0.5f, kCircleSize - 0.5f, circleY + kCircleSize - 0.5f),
                          border, borderWidth);
    if (checked_) {
        const Color dot = active ? t.accent : t.accent.withAlpha(90);
        const float dotSize = 7.0f;
        const float offset = (kCircleSize - dotSize) * 0.5f;
        painter.fillEllipse(Rect{ offset, circleY + offset, dotSize, dotSize }, dot);
    }
    if (focused()) {
        painter.strokeEllipse(Rect::fromLTRB(-1.5f, circleY - 1.5f, kCircleSize + 1.5f, circleY + kCircleSize + 1.5f),
                              t.focusRing, 1.5f);
    }
    if (!text_.empty()) {
        painter.drawText(text_, Rect{ kCircleSize + kTextGap, 0.0f, width() - kCircleSize - kTextGap, height() },
                         active ? t.textPrimary : t.textDisabled, t.fontSizeBase, FontWeight::Regular, TextAlign::Left,
                         TextVAlign::Middle, true);
    }
}

} // namespace ui