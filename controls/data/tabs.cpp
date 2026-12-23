#include "controls/data/tabs.h"

#include <algorithm>
#include <utility>

#include "render/font_cache.h"
#include "render/painter.h"
#include "theme/tokens.h"

namespace ui {

namespace {
constexpr float kTabPaddingX = 16.0f;
constexpr float kIndicatorHeight = 2.0f;
} // namespace

Tabs::Tabs(std::vector<std::wstring> items) : items_(std::move(items))
{
    setFocusable(true);
    setCursor(CursorShape::Hand);
}

void Tabs::setItems(std::vector<std::wstring> items)
{
    items_ = std::move(items);
    if (selected_ >= static_cast<int>(items_.size())) {
        selected_ = items_.empty() ? -1 : static_cast<int>(items_.size()) - 1;
    }
    hover_ = -1;
    invalidate();
}

void Tabs::setSelectedIndex(int index)
{
    if (index < 0 || index >= static_cast<int>(items_.size())) {
        return;
    }
    select(index);
}

void Tabs::setOnChanged(std::function<void(int)> callback)
{
    onChanged_ = std::move(callback);
}

float Tabs::tabWidth() const
{
    const theme::Tokens& t = theme::tokens();
    float widest = 0.0f;
    for (const std::wstring& item : items_) {
        widest = std::max(widest, render::measureText(t.fontFamily, t.fontSizeItem, false, item).width);
    }
    return widest + kTabPaddingX * 2.0f;
}

Size Tabs::preferredSize() const
{
    const theme::Tokens& t = theme::tokens();
    return Size{ tabWidth() * static_cast<float>(items_.size()) + padding().left + padding().right,
                 t.tabHeight + padding().top + padding().bottom };
}

int Tabs::indexAt(float localX) const
{
    if (items_.empty()) {
        return -1;
    }
    const float w = tabWidth();
    if (w <= 0.0f || localX < 0.0f) {
        return -1;
    }
    const int index = static_cast<int>(localX / w);
    return index >= 0 && index < static_cast<int>(items_.size()) ? index : -1;
}

void Tabs::select(int index)
{
    if (index < 0 || index >= static_cast<int>(items_.size()) || index == selected_) {
        return;
    }
    selected_ = index;
    invalidate();
    if (onChanged_) {
        onChanged_(selected_);
    }
}

void Tabs::onMouseMove(Event& event)
{
    const int index = indexAt(event.x);
    if (index != hover_) {
        hover_ = index;
        invalidate();
    }
}

void Tabs::onMouseLeave()
{
    if (hover_ != -1) {
        hover_ = -1;
        invalidate();
    }
}

void Tabs::onMouseDown(Event& event)
{
    event.handled = true;
}

void Tabs::onClick(Event& event)
{
    event.handled = true;
    select(indexAt(event.x));
}

void Tabs::onKeyDown(Event& event)
{
    if (items_.empty()) {
        return;
    }
    if (event.key == Key::Left) {
        event.handled = true;
        select(std::max(0, selected_ - 1));
    } else if (event.key == Key::Right) {
        event.handled = true;
        select(std::min(static_cast<int>(items_.size()) - 1, selected_ + 1));
    }
}

void Tabs::paintSelf(Painter& painter)
{
    const theme::Tokens& t = theme::tokens();
    const float w = tabWidth();
    const float baselineY = height() - 1.0f;
    painter.strokeLine(Point{ 0.0f, baselineY }, Point{ width(), baselineY }, t.divider, 1.0f);
    for (std::size_t i = 0; i < items_.size(); ++i) {
        const Rect tab{ static_cast<float>(i) * w, 0.0f, w, height() - kIndicatorHeight };
        const bool isSelected = static_cast<int>(i) == selected_;
        const bool isHover = static_cast<int>(i) == hover_;
        const Color color = isSelected || isHover ? t.textPrimary : t.textSecondary;
        painter.drawText(items_[i], tab, color, t.fontSizeItem,
                         isSelected ? FontWeight::Medium : FontWeight::Regular, TextAlign::Center, TextVAlign::Middle,
                         true);
        if (isSelected) {
            const float indicatorWidth = std::min(w - kTabPaddingX * 2.0f, w * 0.7f);
            const Rect indicator{ tab.x + (w - indicatorWidth) * 0.5f, height() - kIndicatorHeight - 1.0f,
                                  indicatorWidth, kIndicatorHeight };
            painter.fillRoundRect(indicator, kIndicatorHeight * 0.5f, t.accent);
        }
    }
    if (focusVisible()) {
        painter.strokeRoundRect(Rect::fromLTRB(0.5f, 0.5f, width() - 0.5f, height() - 0.5f), t.radiusSmall, t.focusRing,
                                1.0f);
    }
}

} // namespace ui