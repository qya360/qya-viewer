#include "controls/form/switch.h"

#include <utility>

#include "render/painter.h"
#include "theme/tokens.h"

namespace ui {

namespace {
constexpr float kTrackWidth = 36.0f;
constexpr float kTrackHeight = 20.0f;
constexpr float kKnobSize = 16.0f;
} // namespace

Switch::Switch(bool checked) : checked_(checked)
{
    setFocusable(true);
    setCursor(CursorShape::Hand);
}

void Switch::setChecked(bool checked)
{
    if (checked_ == checked) {
        return;
    }
    checked_ = checked;
    invalidate();
}

void Switch::setOnChanged(std::function<void(bool)> callback)
{
    onChanged_ = std::move(callback);
}

void Switch::toggle()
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

Size Switch::preferredSize() const
{
    return Size{ kTrackWidth + padding().left + padding().right, kTrackHeight + padding().top + padding().bottom };
}

void Switch::onMouseEnter()
{
    hover_ = true;
    invalidate();
}

void Switch::onMouseLeave()
{
    hover_ = false;
    pressed_ = false;
    invalidate();
}

void Switch::onMouseDown(Event& event)
{
    if (!enabled()) {
        return;
    }
    pressed_ = true;
    event.handled = true;
    invalidate();
}

void Switch::onMouseUp(Event& event)
{
    if (pressed_) {
        pressed_ = false;
        invalidate();
    }
    event.handled = true;
}

void Switch::onClick(Event& event)
{
    event.handled = true;
    toggle();
}

void Switch::onKeyDown(Event& event)
{
    if (event.key == Key::Space || event.key == Key::Enter) {
        event.handled = true;
        toggle();
    }
}

void Switch::paintSelf(Painter& painter)
{
    const theme::Tokens& t = theme::tokens();
    const float y = (height() - kTrackHeight) * 0.5f;
    const Rect track{ 0.0f, y, kTrackWidth, kTrackHeight };
    const bool active = enabled();

    Color trackColor = checked_ ? (pressed_ ? t.accentPressed : (hover_ ? t.accentHover : t.accent))
                                : (hover_ ? t.controlBorderHover : t.controlBorder);
    if (!active) {
        trackColor = checked_ ? t.accent.withAlpha(80) : t.controlDisabledBg;
    }
    painter.fillRoundRect(track, kTrackHeight * 0.5f, trackColor);

    const float knobX = checked_ ? kTrackWidth - kKnobSize - 2.0f : 2.0f;
    const Rect knob{ knobX, y + 2.0f, kKnobSize, kKnobSize };
    painter.fillEllipse(knob, active ? t.textPrimary : t.textDisabled);

    if (focused()) {
        painter.strokeRoundRect(Rect::fromLTRB(-1.5f, y - 1.5f, kTrackWidth + 1.5f, y + kTrackHeight + 1.5f),
                                kTrackHeight * 0.5f + 1.5f, t.focusRing, 1.5f);
    }
}

} // namespace ui