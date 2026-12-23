#include "controls/form/slider.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "render/painter.h"
#include "theme/tokens.h"

namespace ui {

namespace {
constexpr float kThumbRadius = 6.0f;
constexpr float kTrackHeight = 4.0f;
constexpr float kHeight = 24.0f;
} // namespace

Slider::Slider(float minValue, float maxValue, float value)
    : minValue_(minValue), maxValue_(maxValue), value_(value)
{
    setFocusable(true);
    setCursor(CursorShape::Hand);
    commit(value_);
}

void Slider::setRange(float minValue, float maxValue)
{
    minValue_ = minValue;
    maxValue_ = std::max(minValue, maxValue);
    commit(value_);
}

void Slider::setStep(float step)
{
    step_ = step > 0.0f ? step : 1.0f;
}

void Slider::setValue(float value)
{
    commit(value);
}

void Slider::setOnChanged(std::function<void(float)> callback)
{
    onChanged_ = std::move(callback);
}

void Slider::commit(float value)
{
    float clamped = std::clamp(value, minValue_, maxValue_);
    if (step_ > 0.0f) {
        const float relative = (clamped - minValue_) / step_;
        clamped = minValue_ + std::round(relative) * step_;
        clamped = std::clamp(clamped, minValue_, maxValue_);
    }
    if (std::fabs(clamped - value_) < 1e-5f) {
        return;
    }
    value_ = clamped;
    invalidate();
    if (onChanged_) {
        onChanged_(value_);
    }
}

float Slider::trackLeft() const
{
    return kThumbRadius;
}

float Slider::trackWidth() const
{
    return std::max(0.0f, width() - kThumbRadius * 2.0f);
}

float Slider::normalized() const
{
    if (maxValue_ <= minValue_) {
        return 0.0f;
    }
    return std::clamp((value_ - minValue_) / (maxValue_ - minValue_), 0.0f, 1.0f);
}

void Slider::setValueFromX(float localX)
{
    const float fraction = trackWidth() > 0.0f ? std::clamp((localX - trackLeft()) / trackWidth(), 0.0f, 1.0f) : 0.0f;
    commit(minValue_ + fraction * (maxValue_ - minValue_));
}

Size Slider::preferredSize() const
{
    return Size{ 200.0f + padding().left + padding().right, kHeight + padding().top + padding().bottom };
}

void Slider::onMouseEnter()
{
    hover_ = true;
    invalidate();
}

void Slider::onMouseLeave()
{
    hover_ = false;
    invalidate();
}

void Slider::onMouseDown(Event& event)
{
    if (!enabled() || event.button != MouseButton::Left) {
        return;
    }
    dragging_ = true;
    event.handled = true;
    setValueFromX(event.x);
}

void Slider::onMouseMove(Event& event)
{
    if (dragging_) {
        setValueFromX(event.x);
    }
}

void Slider::onMouseUp(Event& event)
{
    if (dragging_) {
        dragging_ = false;
        event.handled = true;
        invalidate();
    }
}

void Slider::onKeyDown(Event& event)
{
    switch (event.key) {
    case Key::Left:
    case Key::Down:
        commit(value_ - step_);
        event.handled = true;
        break;
    case Key::Right:
    case Key::Up:
        commit(value_ + step_);
        event.handled = true;
        break;
    case Key::Home:
        commit(minValue_);
        event.handled = true;
        break;
    case Key::End:
        commit(maxValue_);
        event.handled = true;
        break;
    default:
        break;
    }
}

void Slider::paintSelf(Painter& painter)
{
    const theme::Tokens& t = theme::tokens();
    const float cy = height() * 0.5f;
    const float left = trackLeft();
    const float widthTotal = trackWidth();
    const float activeX = left + widthTotal * normalized();
    const bool active = enabled();

    const Rect track{ left, cy - kTrackHeight * 0.5f, widthTotal, kTrackHeight };
    painter.fillRoundRect(track, kTrackHeight * 0.5f,
                          active ? (hover_ ? t.controlBorderHover : t.controlBorder) : t.controlDisabledBg);
    if (activeX > left) {
        painter.fillRoundRect(Rect{ left, cy - kTrackHeight * 0.5f, activeX - left, kTrackHeight },
                              kTrackHeight * 0.5f, active ? t.accent : t.accent.withAlpha(90));
    }

    const Rect thumb{ activeX - kThumbRadius, cy - kThumbRadius, kThumbRadius * 2.0f, kThumbRadius * 2.0f };
    if (hover_ || dragging_ || focused()) {
        const float ring = kThumbRadius + 4.0f;
        painter.fillEllipse(Rect{ activeX - ring, cy - ring, ring * 2.0f, ring * 2.0f }, t.accentSoft);
    }
    painter.fillEllipse(thumb, active ? t.textPrimary : t.textDisabled);
    if (focused()) {
        painter.strokeEllipse(Rect{ thumb.x - 1.5f, thumb.y - 1.5f, thumb.width + 3.0f, thumb.height + 3.0f },
                              t.focusRing, 1.5f);
    }
}

} // namespace ui