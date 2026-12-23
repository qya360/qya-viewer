#include "controls/navigation/nav_list.h"

#include <algorithm>
#include <utility>

#include "render/font_cache.h"
#include "render/painter.h"
#include "theme/tokens.h"

namespace ui {

namespace {
constexpr float kInset = 4.0f;
constexpr float kIndicatorWidth = 3.0f;
constexpr float kIconGap = 8.0f;
} // namespace

NavList::NavList(std::vector<NavItem> items) : items_(std::move(items))
{
    setFocusable(true);
    setCursor(CursorShape::Hand);
}

void NavList::setItems(std::vector<NavItem> items)
{
    items_ = std::move(items);
    if (selected_ >= static_cast<int>(items_.size())) {
        selected_ = items_.empty() ? -1 : static_cast<int>(items_.size()) - 1;
    }
    hover_ = -1;
    invalidate();
}

void NavList::setSelectedIndex(int index)
{
    if (index < 0 || index >= static_cast<int>(items_.size())) {
        return;
    }
    select(index);
}

void NavList::setOnChanged(std::function<void(int)> callback)
{
    onChanged_ = std::move(callback);
}

Size NavList::preferredSize() const
{
    const theme::Tokens& t = theme::tokens();
    float widest = 0.0f;
    for (const NavItem& item : items_) {
        float width = 0.0f;
        if (!item.icon.empty()) {
            width += t.iconSize + kIconGap;
        }
        width += render::measureText(t.fontFamily, t.fontSizeItem, false, item.label).width;
        widest = std::max(widest, width);
    }
    const float horizontal = kInset * 2.0f + kIndicatorWidth + t.controlPaddingX * 2.0f + widest;
    return Size{ std::max(160.0f, horizontal) + padding().left + padding().right,
                 t.navItemHeight * static_cast<float>(items_.size()) + padding().top + padding().bottom };
}

int NavList::indexAt(float localY) const
{
    const theme::Tokens& t = theme::tokens();
    if (localY < 0.0f) {
        return -1;
    }
    const int index = static_cast<int>(localY / t.navItemHeight);
    return index >= 0 && index < static_cast<int>(items_.size()) ? index : -1;
}

void NavList::select(int index)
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

void NavList::onMouseMove(Event& event)
{
    const int index = indexAt(event.y);
    if (index != hover_) {
        hover_ = index;
        invalidate();
    }
}

void NavList::onMouseLeave()
{
    if (hover_ != -1) {
        hover_ = -1;
        invalidate();
    }
}

void NavList::onMouseDown(Event& event)
{
    event.handled = true;
}

void NavList::onClick(Event& event)
{
    event.handled = true;
    select(indexAt(event.y));
}

void NavList::onKeyDown(Event& event)
{
    if (items_.empty()) {
        return;
    }
    const int count = static_cast<int>(items_.size());
    int next = selected_ < 0 ? 0 : selected_;
    if (event.key == Key::Down) {
        next = std::min(count - 1, next + 1);
    } else if (event.key == Key::Up) {
        next = std::max(0, next - 1);
    } else if (event.key == Key::Home) {
        next = 0;
    } else if (event.key == Key::End) {
        next = count - 1;
    } else {
        return;
    }
    event.handled = true;
    select(next);
}

void NavList::paintSelf(Painter& painter)
{
    const theme::Tokens& t = theme::tokens();
    const float rowH = t.navItemHeight;
    for (std::size_t i = 0; i < items_.size(); ++i) {
        const Rect row{ kInset, static_cast<float>(i) * rowH + 2.0f, std::max(0.0f, width() - kInset * 2.0f),
                        rowH - 4.0f };
        const bool isSelected = static_cast<int>(i) == selected_;
        const bool isHover = static_cast<int>(i) == hover_;
        if (isSelected) {
            painter.fillRoundRect(row, t.radiusSmall, t.selectBg);
            const float barH = row.height - 12.0f;
            painter.fillRoundRect(Rect{ row.x, row.y + 6.0f, kIndicatorWidth, barH }, kIndicatorWidth * 0.5f, t.accent);
        } else if (isHover) {
            painter.fillRoundRect(row, t.radiusSmall, t.itemHoverBg);
        }
        const Color foreground = isSelected || isHover ? t.textPrimary : t.textSecondary;
        float x = row.x + t.controlPaddingX;
        const NavItem& item = items_[i];
        if (!item.icon.empty()) {
            painter.drawIcon(item.icon, Rect{ x, row.y + (row.height - t.iconSize) * 0.5f, t.iconSize, t.iconSize },
                             foreground, t.iconStroke);
            x += t.iconSize + kIconGap;
        }
        painter.drawText(item.label,
                         Rect{ x, row.y, std::max(0.0f, row.right() - x - t.controlPaddingX), row.height }, foreground,
                         t.fontSizeItem, isSelected ? FontWeight::Medium : FontWeight::Regular, TextAlign::Left,
                         TextVAlign::Middle, true);
    }
    if (focusVisible()) {
        painter.strokeRoundRect(Rect::fromLTRB(0.5f, 0.5f, width() - 0.5f, height() - 0.5f), t.radiusSmall, t.focusRing,
                                1.0f);
    }
}

} // namespace ui