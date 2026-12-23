#include "controls/data/icon_grid.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "render/image.h"
#include "render/painter.h"
#include "render/surfaces.h"
#include "theme/tokens.h"

namespace ui {

namespace {
constexpr float kLabelGap = 6.0f;
constexpr float kCellInset = 3.0f;
} // namespace

IconGrid::IconGrid(ItemModel* model) : model_(model)
{
    const theme::Tokens& t = theme::tokens();
    cellWidth_ = t.gridCellWidth;
    cellHeight_ = t.gridCellHeight;
    setFocusable(true);
    setCursor(CursorShape::Hand);
}

void IconGrid::setModel(ItemModel* model)
{
    model_ = model;
    selected_ = -1;
    hover_ = -1;
    range_.setOffset(0.0f);
    invalidate();
}

void IconGrid::setCellSize(float width, float height)
{
    cellWidth_ = std::max(24.0f, width);
    cellHeight_ = std::max(24.0f, height);
    invalidate();
}

void IconGrid::setIconSide(float side)
{
    iconSide_ = std::clamp(side, 16.0f, 64.0f);
    invalidate();
}

void IconGrid::setSelectedIndex(int index)
{
    selectIndex(index, true);
}

int IconGrid::columnCount() const
{
    return std::max(1, static_cast<int>(width() / cellWidth_));
}

void IconGrid::setOnSelectionChanged(std::function<void(int)> callback)
{
    onSelectionChanged_ = std::move(callback);
}

void IconGrid::setOnActivated(std::function<void(int)> callback)
{
    onActivated_ = std::move(callback);
}

void IconGrid::setOnReveal(std::function<void(int)> callback)
{
    onReveal_ = std::move(callback);
}

void IconGrid::setOnNearBottom(std::function<void()> callback)
{
    onNearBottom_ = std::move(callback);
}

void IconGrid::setOnContextMenu(std::function<void(int, const Point&)> callback)
{
    onContextMenu_ = std::move(callback);
}

void IconGrid::notifyRowsChanged()
{
    syncRange();
    invalidate();
}

void IconGrid::notifyNearBottom()
{
    if (onNearBottom_ == nullptr || model_ == nullptr || model_->rowCount() == 0) {
        return;
    }
    if (range_.offset() + range_.viewportHeight() >= range_.contentHeight() - cellHeight_ * 2.0f) {
        onNearBottom_();
    }
}

Size IconGrid::preferredSize() const
{
    const int count = model_ != nullptr ? model_->rowCount() : 0;
    const int rows = count > 0 ? (count + 3) / 4 : 0;
    return Size{ cellWidth_ * 4.0f + padding().left + padding().right,
                 static_cast<float>(rows) * cellHeight_ + padding().top + padding().bottom };
}

void IconGrid::syncRange()
{
    const int count = model_ != nullptr ? model_->rowCount() : 0;
    const int cols = columnCount();
    const int rows = count > 0 ? (count + cols - 1) / cols : 0;
    range_.setViewportHeight(height());
    range_.setContentHeight(static_cast<float>(rows) * cellHeight_);
}

int IconGrid::indexAt(float localX, float localY) const
{
    if (model_ == nullptr || width() <= 0.0f) {
        return -1;
    }
    const float y = localY + range_.offset();
    if (y < 0.0f || localX < 0.0f) {
        return -1;
    }
    const int cols = columnCount();
    const int col = static_cast<int>(localX / cellWidth_);
    const int row = static_cast<int>(y / cellHeight_);
    if (col < 0 || col >= cols) {
        return -1;
    }
    const int index = row * cols + col;
    return index >= 0 && index < model_->rowCount() ? index : -1;
}

void IconGrid::selectIndex(int index, bool notify)
{
    const int count = model_ != nullptr ? model_->rowCount() : 0;
    if (index < 0 || index >= count) {
        index = -1;
    }
    if (selected_ == index) {
        return;
    }
    selected_ = index;
    invalidate();
    if (notify && onSelectionChanged_) {
        onSelectionChanged_(selected_);
    }
}

void IconGrid::ensureVisible(int index)
{
    syncRange();
    const int cols = columnCount();
    const int row = index / cols;
    const float top = static_cast<float>(row) * cellHeight_;
    range_.scrollToVisible(top, top + cellHeight_);
}

void IconGrid::onMouseMove(Event& event)
{
    syncRange();
    const int index = indexAt(event.x, event.y);
    if (index != hover_) {
        hover_ = index;
        invalidate();
    }
}

void IconGrid::onMouseLeave()
{
    if (hover_ != -1) {
        hover_ = -1;
        invalidate();
    }
}

void IconGrid::onMouseDown(Event& event)
{
    syncRange();
    if (event.button == MouseButton::Right) {
        event.handled = true;
        const int index = indexAt(event.x, event.y);
        if (index >= 0 && onContextMenu_ != nullptr) {
            selectIndex(index, true);
            onContextMenu_(index, Point{ event.x, event.y });
        }
    }
}

void IconGrid::onClick(Event& event)
{
    syncRange();
    event.handled = true;
    selectIndex(indexAt(event.x, event.y), true);
}

void IconGrid::onDoubleClick(Event& event)
{
    syncRange();
    event.handled = true;
    const int index = indexAt(event.x, event.y);
    if (index >= 0) {
        selectIndex(index, true);
        if (onActivated_) {
            onActivated_(index);
        }
    }
}

void IconGrid::onWheel(Event& event)
{
    syncRange();
    range_.scrollBy(-static_cast<float>(event.wheelDelta) / 120.0f * cellHeight_);
    notifyNearBottom();
    invalidate();
    event.handled = true;
}

void IconGrid::onKeyDown(Event& event)
{
    if (model_ == nullptr || model_->rowCount() == 0) {
        return;
    }
    syncRange();
    const int count = model_->rowCount();
    const int cols = columnCount();
    int next = selected_ < 0 ? 0 : selected_;
    if (event.key == Key::Left) {
        next = std::max(0, next - 1);
    } else if (event.key == Key::Right) {
        next = std::min(count - 1, next + 1);
    } else if (event.key == Key::Up) {
        next = next - cols >= 0 ? next - cols : next;
    } else if (event.key == Key::Down) {
        next = next + cols < count ? next + cols : next;
    } else if (event.key == Key::Home) {
        next = 0;
    } else if (event.key == Key::End) {
        next = count - 1;
    } else if (event.key == Key::Enter) {
        if (selected_ >= 0) {
            if (event.ctrl && onReveal_) {
                onReveal_(selected_);
            } else if (onActivated_) {
                onActivated_(selected_);
            }
        }
        event.handled = true;
        return;
    } else {
        return;
    }
    event.handled = true;
    selectIndex(next, true);
    if (selected_ >= 0) {
        ensureVisible(selected_);
    }
    notifyNearBottom();
    invalidate();
}

void IconGrid::paintSelf(Painter& painter)
{
    const theme::Tokens& t = theme::tokens();
    syncRange();
    painter.save();
    painter.clipRect(Rect{ 0.0f, 0.0f, width(), height() });
    const int count = model_ != nullptr ? model_->rowCount() : 0;
    const int cols = columnCount();
    const int firstRow = std::max(0, static_cast<int>(std::floor(range_.offset() / cellHeight_)));
    const int lastRow = static_cast<int>((range_.offset() + height()) / cellHeight_) + 1;
    for (int row = firstRow; row <= lastRow; ++row) {
        for (int col = 0; col < cols; ++col) {
            const int index = row * cols + col;
            if (index >= count) {
                break;
            }
            const float x = static_cast<float>(col) * cellWidth_;
            const float y = static_cast<float>(row) * cellHeight_ - range_.offset();
            const Rect cell{ x + kCellInset, y + kCellInset, cellWidth_ - kCellInset * 2.0f,
                             cellHeight_ - kCellInset * 2.0f };
            const bool isSelected = index == selected_;
            const bool isHover = index == hover_;
            if (isSelected) {
                painter.fillRoundRect(cell, t.radiusDefault, t.selectBg);
            } else if (isHover) {
                painter.fillRoundRect(cell, t.radiusDefault, t.itemHoverBg);
            }
            const Rect iconRect{ x + (cellWidth_ - iconSide_) * 0.5f, y + 10.0f, iconSide_, iconSide_ };
            const std::shared_ptr<const Image> bitmap =
                model_->image(index, 0, iconSide_);
            if (bitmap) {
                painter.drawImage(bitmap, iconRect);
            } else {
                const std::wstring iconPath = model_->data(index, 0, ItemRole::IconPath);
                if (!iconPath.empty()) {
                    painter.drawIcon(iconPath, iconRect, isSelected || isHover ? t.textOnAccent : t.textSecondary,
                                     t.iconStroke);
                }
            }
            const std::wstring label = model_->data(index, 0, ItemRole::Display);
            const Rect labelRect{ x + 4.0f, y + 10.0f + iconSide_ + kLabelGap, cellWidth_ - 8.0f,
                                  t.fontSizeBase * 1.4f };
            const Color labelColor = isSelected || isHover ? t.textPrimary : t.textSecondary;
            const FontWeight labelWeight = isSelected ? FontWeight::Medium : FontWeight::Regular;
            const std::vector<TextRange> highlights = model_->highlightRanges(index, 0);
            if (!highlights.empty()) {
                painter.drawTextHighlighted(label, labelRect, labelColor, t.accentHover, t.accentSoft, highlights,
                                            t.fontSizeBase, labelWeight, TextAlign::Center, TextVAlign::Middle);
            } else {
                painter.drawText(label, labelRect, labelColor, t.fontSizeBase, labelWeight, TextAlign::Center,
                                 TextVAlign::Middle, true);
            }
        }
    }
    painter.restore();
    render::paintVerticalScrollbar(painter, Rect{ width() - t.scrollbarWidth, 0.0f, t.scrollbarWidth, height() },
                                   range_.offset(), range_.contentHeight(), range_.viewportHeight());
    if (focusVisible()) {
        painter.strokeRoundRect(Rect::fromLTRB(0.5f, 0.5f, width() - 0.5f, height() - 0.5f), t.radiusDefault,
                                t.focusRing, 1.0f);
    }
}

} // namespace ui