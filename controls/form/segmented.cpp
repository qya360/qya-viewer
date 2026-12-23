#include "controls/form/segmented.h"

#include <algorithm>
#include <utility>

#include "render/font_cache.h"
#include "render/painter.h"
#include "theme/tokens.h"

namespace ui {

namespace {
constexpr float kPaddingX = 14.0f;
} // namespace

Segmented::Segmented(std::vector<std::wstring> options) : options_(std::move(options))
{
    setFocusable(true);
    setCursor(CursorShape::Hand);
}

void Segmented::setOptions(std::vector<std::wstring> options)
{
    options_ = std::move(options);
    if (selected_ >= static_cast<int>(options_.size())) {
        selected_ = options_.empty() ? -1 : 0;
    }
    invalidate();
}

void Segmented::setSelectedIndex(int index)
{
    if (index < 0 || index >= static_cast<int>(options_.size()) || index == selected_) {
        return;
    }
    selected_ = index;
    invalidate();
    if (onChanged_) {
        onChanged_(selected_);
    }
}

void Segmented::setOnChanged(std::function<void(int)> callback)
{
    onChanged_ = std::move(callback);
}

float Segmented::itemWidth() const
{
    const theme::Tokens& t = theme::tokens();
    float widest = 0.0f;
    for (const std::wstring& option : options_) {
        const Size measured = render::measureText(t.fontFamily, t.fontSizeBase, false, option);
        widest = std::max(widest, measured.width);
    }
    return widest + kPaddingX * 2.0f;
}

Size Segmented::preferredSize() const
{
    const theme::Tokens& t = theme::tokens();
    const float total = itemWidth() * static_cast<float>(options_.size());
    return Size{ total + 4.0f + padding().left + padding().right,
                 t.controlHeight + padding().top + padding().bottom };
}

int Segmented::indexFromX(float localX) const
{
    const int count = static_cast<int>(options_.size());
    if (count == 0) {
        return -1;
    }
    const float available = std::max(0.0f, width() - 4.0f);
    const float widthPer = available / static_cast<float>(count);
    if (widthPer <= 0.0f) {
        return -1;
    }
    const int index = static_cast<int>((localX - 2.0f) / widthPer);
    return index >= 0 && index < count ? index : -1;
}

void Segmented::select(int index)
{
    if (!enabled() || index < 0 || index >= static_cast<int>(options_.size()) || index == selected_) {
        return;
    }
    selected_ = index;
    invalidate();
    if (onChanged_) {
        onChanged_(selected_);
    }
}

void Segmented::onMouseEnter()
{
    invalidate();
}

void Segmented::onMouseLeave()
{
    pressed_ = false;
    hover_ = -1;
    invalidate();
}

void Segmented::onMouseDown(Event& event)
{
    if (!enabled() || event.button != MouseButton::Left) {
        return;
    }
    pressed_ = true;
    hover_ = indexFromX(event.x);
    event.handled = true;
    invalidate();
}

void Segmented::onMouseUp(Event& event)
{
    if (pressed_) {
        pressed_ = false;
        invalidate();
    }
    event.handled = true;
}

void Segmented::onClick(Event& event)
{
    event.handled = true;
    select(indexFromX(event.x));
}

void Segmented::onKeyDown(Event& event)
{
    if (options_.empty()) {
        return;
    }
    if (event.key == Key::Left) {
        event.handled = true;
        select(std::max(0, selected_ - 1));
    } else if (event.key == Key::Right) {
        event.handled = true;
        select(std::min(static_cast<int>(options_.size()) - 1, selected_ + 1));
    }
}

void Segmented::paintSelf(Painter& painter)
{
    const theme::Tokens& t = theme::tokens();
    const Rect rect{ 0.0f, 0.0f, width(), height() };
    const bool active = enabled();
    painter.fillRoundRect(rect, t.radiusDefault, active ? t.controlBg : t.controlDisabledBg);
    painter.strokeRoundRect(Rect::fromLTRB(0.5f, 0.5f, width() - 0.5f, height() - 0.5f), t.radiusDefault,
                            t.controlBorder, 1.0f);

    const int count = static_cast<int>(options_.size());
    if (count == 0) {
        return;
    }
    const float innerWidth = std::max(0.0f, width() - 4.0f);
    const float widthPer = innerWidth / static_cast<float>(count);
    for (int i = 0; i < count; ++i) {
        const Rect item{ 2.0f + widthPer * static_cast<float>(i), 2.0f, widthPer, height() - 4.0f };
        if (i == selected_) {
            painter.fillRoundRect(item, t.radiusSmall, active ? t.selectBg : t.controlDisabledBg);
        } else if (i == hover_ && active) {
            painter.fillRoundRect(item, t.radiusSmall, t.controlBgHover);
        }
        Color textColor = t.textSecondary;
        if (!active) {
            textColor = t.textDisabled;
        } else if (i == selected_) {
            textColor = t.textPrimary;
        } else if (i == hover_) {
            textColor = t.textPrimary;
        }
        painter.drawText(options_[static_cast<std::size_t>(i)],
                         Rect{ item.x, item.y, item.width, item.height }, textColor, t.fontSizeBase,
                         i == selected_ ? FontWeight::Medium : FontWeight::Regular, TextAlign::Center,
                         TextVAlign::Middle, true);
    }
    if (focused()) {
        painter.strokeRoundRect(Rect::fromLTRB(1.5f, 1.5f, width() - 1.5f, height() - 1.5f), t.radiusDefault,
                                t.focusRing, 1.5f);
    }
}

} // namespace ui