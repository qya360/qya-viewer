#include "controls/navigation/command_list.h"

#include <algorithm>
#include <utility>

#include "render/font_cache.h"
#include "render/painter.h"
#include "theme/tokens.h"

namespace ui {

CommandList::CommandList(std::vector<CommandItem> items) : items_(std::move(items))
{
    setFocusable(true);
    setCursor(CursorShape::Hand);
}

void CommandList::setItems(std::vector<CommandItem> items)
{
    items_ = std::move(items);
    hover_ = -1;
    invalidate();
}

void CommandList::setMinWidth(float minWidth)
{
    minWidth_ = std::max(0.0f, minWidth);
    invalidate();
}

void CommandList::setOnPick(std::function<void(const std::wstring& key)> callback)
{
    onPick_ = std::move(callback);
}

Size CommandList::preferredSize() const
{
    const theme::Tokens& t = theme::tokens();
    float widest = 0.0f;
    for (const CommandItem& item : items_) {
        widest = std::max(widest, render::measureText(t.fontFamily, t.fontSizeItem, false, item.label).width);
    }
    const float rowH = t.itemHeight;
    return Size{ std::max(minWidth_, widest + t.controlPaddingX * 2.0f + t.spacingSm),
                 t.spacingXs * 2.0f + rowH * static_cast<float>(items_.size()) };
}

int CommandList::indexAt(float localY) const
{
    const theme::Tokens& t = theme::tokens();
    if (localY < t.spacingXs) {
        return -1;
    }
    const int index = static_cast<int>((localY - t.spacingXs) / t.itemHeight);
    return index >= 0 && index < static_cast<int>(items_.size()) ? index : -1;
}

void CommandList::pick(int index)
{
    if (index < 0 || index >= static_cast<int>(items_.size())) {
        return;
    }
    const std::wstring key = items_[static_cast<std::size_t>(index)].key;
    if (onPick_) {
        onPick_(key);
    }
}

void CommandList::onMouseMove(Event& event)
{
    const int index = indexAt(event.y);
    if (index != hover_) {
        hover_ = index;
        invalidate();
    }
}

void CommandList::onMouseLeave()
{
    if (hover_ != -1) {
        hover_ = -1;
        invalidate();
    }
}

void CommandList::onMouseDown(Event& event)
{
    event.handled = true;
}

void CommandList::onClick(Event& event)
{
    event.handled = true;
    pick(indexAt(event.y));
}

void CommandList::onKeyDown(Event& event)
{
    if (items_.empty()) {
        return;
    }
    const int count = static_cast<int>(items_.size());
    if (event.key == Key::Down) {
        event.handled = true;
        hover_ = hover_ < 0 ? 0 : (hover_ + 1) % count;
        invalidate();
    } else if (event.key == Key::Up) {
        event.handled = true;
        hover_ = hover_ < 0 ? count - 1 : (hover_ + count - 1) % count;
        invalidate();
    } else if (event.key == Key::Home) {
        event.handled = true;
        hover_ = 0;
        invalidate();
    } else if (event.key == Key::End) {
        event.handled = true;
        hover_ = count - 1;
        invalidate();
    } else if (event.key == Key::Enter) {
        event.handled = true;
        pick(hover_);
    }
}

void CommandList::paintSelf(Painter& painter)
{
    const theme::Tokens& t = theme::tokens();
    const Rect rect{ 0.0f, 0.0f, width(), height() };
    painter.fillRoundRect(rect, t.radiusDefault, t.tooltipBg);
    painter.strokeRoundRect(Rect::fromLTRB(0.5f, 0.5f, width() - 0.5f, height() - 0.5f), t.radiusDefault, t.tooltipBorder,
                            1.0f);
    for (std::size_t i = 0; i < items_.size(); ++i) {
        const Rect row{ t.spacingXs, t.spacingXs + t.itemHeight * static_cast<float>(i),
                        std::max(0.0f, width() - t.spacingXs * 2.0f), t.itemHeight - 2.0f };
        const bool isHover = static_cast<int>(i) == hover_;
        if (isHover) {
            painter.fillRoundRect(row, t.radiusSmall, t.selectBg);
        }
        painter.drawText(items_[i].label,
                         Rect{ row.x + t.controlPaddingX, row.y, std::max(0.0f, row.width - t.controlPaddingX * 2.0f),
                               row.height },
                         isHover ? t.textPrimary : t.textSecondary, t.fontSizeItem, FontWeight::Regular, TextAlign::Left,
                         TextVAlign::Middle, true);
    }
}

} // namespace ui