#include "controls/data/virtual_list.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "render/painter.h"
#include "render/surfaces.h"
#include "theme/tokens.h"

namespace ui {

namespace {
constexpr float kPaddingX = 12.0f;
} // namespace

VirtualList::VirtualList(ItemModel* model) : model_(model)
{
    setFocusable(true);
    setCursor(CursorShape::Hand);
}

void VirtualList::setModel(ItemModel* model)
{
    model_ = model;
    selected_ = -1;
    hover_ = -1;
    range_.setOffset(0.0f);
    invalidate();
}

void VirtualList::setSelectedIndex(int index)
{
    selectIndex(index, true);
}

void VirtualList::setOnSelectionChanged(std::function<void(int)> callback)
{
    onSelectionChanged_ = std::move(callback);
}

void VirtualList::setOnRowClicked(std::function<void(int)> callback)
{
    onRowClicked_ = std::move(callback);
}

void VirtualList::setOnRowClickedAt(RowClickAtCallback callback)
{
    onRowClickedAt_ = std::move(callback);
}

void VirtualList::setOnActivated(std::function<void(int)> callback)
{
    onActivated_ = std::move(callback);
}

void VirtualList::setOnDelete(std::function<void(int)> callback)
{
    onDelete_ = std::move(callback);
}

void VirtualList::setOnRowDrag(RowDragCallback callback)
{
    onRowDrag_ = std::move(callback);
}

void VirtualList::setRowRenderer(RowRenderer renderer)
{
    rowRenderer_ = std::move(renderer);
    invalidate();
}

void VirtualList::setRowHeight(float height)
{
    rowHeightOverride_ = height;
    invalidate();
}

float VirtualList::rowHeight() const
{
    return rowHeightOverride_ > 0.0f ? rowHeightOverride_ : theme::tokens().itemHeight;
}

void VirtualList::scrollBy(float delta)
{
    range_.scrollBy(delta);
    invalidate();
}

void VirtualList::setEmptyText(std::wstring text)
{
    emptyText_ = std::move(text);
    invalidate();
}

Size VirtualList::preferredSize() const
{
    const float rows = model_ != nullptr ? static_cast<float>(model_->rowCount()) : 0.0f;
    return Size{ 240.0f + padding().left + padding().right,
                 rows * rowHeight() + padding().top + padding().bottom };
}

void VirtualList::syncRange()
{
    const float rows = model_ != nullptr ? static_cast<float>(model_->rowCount()) : 0.0f;
    range_.setViewportHeight(height());
    range_.setContentHeight(rows * rowHeight());
}

int VirtualList::indexAt(float localY) const
{
    if (model_ == nullptr) {
        return -1;
    }
    const float y = localY + range_.offset();
    if (y < 0.0f) {
        return -1;
    }
    const int index = static_cast<int>(y / rowHeight());
    return index >= 0 && index < model_->rowCount() ? index : -1;
}

void VirtualList::selectIndex(int index, bool notify)
{
    const int rows = model_ != nullptr ? model_->rowCount() : 0;
    if (index < 0 || index >= rows) {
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

void VirtualList::ensureVisible(int index)
{
    syncRange();
    const float rowH = rowHeight();
    const float top = static_cast<float>(index) * rowH;
    range_.scrollToVisible(top, top + rowH);
}

void VirtualList::onMouseMove(Event& event)
{
    syncRange();
    const int index = indexAt(event.y);
    if (index != hover_) {
        hover_ = index;
        invalidate();
    }
    if (mouseDown_ && pressRow_ >= 0 && onRowDrag_) {
        const float dx = event.x - pressPoint_.x;
        const float dy = event.y - pressPoint_.y;
        if (!draggingRow_ && dx * dx + dy * dy > 36.0f) {
            draggingRow_ = true;
        }
        if (draggingRow_) {
            const Rect abs = absoluteBounds();
            onRowDrag_(pressRow_, abs.x + event.x, abs.y + event.y, false);
        }
    }
}

void VirtualList::onMouseLeave()
{
    if (hover_ != -1) {
        hover_ = -1;
        invalidate();
    }
}

void VirtualList::onMouseDown(Event& event)
{
    syncRange();
    mouseDown_ = event.button == MouseButton::Left;
    pressRow_ = indexAt(event.y);
    pressPoint_ = Point{ event.x, event.y };
    draggingRow_ = false;
    suppressClick_ = false;
}

void VirtualList::onMouseUp(Event& event)
{
    if (!mouseDown_) {
        return;
    }
    mouseDown_ = false;
    if (draggingRow_) {
        draggingRow_ = false;
        suppressClick_ = true;
        event.handled = true;
        if (onRowDrag_ && pressRow_ >= 0) {
            const Rect abs = absoluteBounds();
            onRowDrag_(pressRow_, abs.x + event.x, abs.y + event.y, true);
        }
    }
    pressRow_ = -1;
}

void VirtualList::onClick(Event& event)
{
    if (suppressClick_) {
        suppressClick_ = false;
        event.handled = true;
        return;
    }
    syncRange();
    event.handled = true;
    const int index = indexAt(event.y);
    selectIndex(index, true);
    if (index >= 0) {
        if (onRowClickedAt_) {
            const float localY = event.y + range_.offset() - static_cast<float>(index) * rowHeight();
            onRowClickedAt_(index, event.x, localY);
        }
        if (onRowClicked_) {
            onRowClicked_(index);
        }
    }
}

void VirtualList::onDoubleClick(Event& event)
{
    syncRange();
    event.handled = true;
    const int index = indexAt(event.y);
    if (index >= 0) {
        selectIndex(index, true);
        if (onActivated_) {
            onActivated_(index);
        }
    }
}

void VirtualList::onWheel(Event& event)
{
    syncRange();
    range_.scrollBy(-static_cast<float>(event.wheelDelta) / 120.0f * rowHeight() * 3.0f);
    invalidate();
    event.handled = true;
}

void VirtualList::onKeyDown(Event& event)
{
    if (model_ == nullptr || model_->rowCount() == 0) {
        return;
    }
    syncRange();
    const int rows = model_->rowCount();
    int next = selected_;
    if (event.key == Key::Down) {
        next = selected_ < 0 ? 0 : std::min(rows - 1, selected_ + 1);
    } else if (event.key == Key::Up) {
        next = selected_ < 0 ? 0 : std::max(0, selected_ - 1);
    } else if (event.key == Key::Home) {
        next = 0;
    } else if (event.key == Key::End) {
        next = rows - 1;
    } else if (event.key == Key::Enter) {
        if (selected_ >= 0 && onActivated_) {
            onActivated_(selected_);
        }
        event.handled = true;
        return;
    } else if (event.key == Key::Delete) {
        if (selected_ >= 0 && onDelete_) {
            onDelete_(selected_);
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
    invalidate();
}

void VirtualList::paintSelf(Painter& painter)
{
    const theme::Tokens& t = theme::tokens();
    syncRange();
    const Rect bounds{ 0.0f, 0.0f, width(), height() };
    painter.save();
    painter.clipRect(bounds);

    const int rows = model_ != nullptr ? model_->rowCount() : 0;
    const float rowH = rowHeight();
    if (rows == 0) {
        if (!emptyText_.empty()) {
            painter.drawText(emptyText_, Rect{ 12.0f, 12.0f, std::max(0.0f, width() - 24.0f), 40.0f },
                             t.textTertiary, t.fontSizeBase, FontWeight::Regular, TextAlign::Left,
                             TextVAlign::Top, true);
        }
    }
    const int first = std::max(0, static_cast<int>(std::floor(range_.offset() / rowH)));
    const int last = std::min(rows - 1, static_cast<int>((range_.offset() + height()) / rowH) + 1);

    for (int i = first; i <= last; ++i) {
        const float y = static_cast<float>(i) * rowH - range_.offset();
        const Rect row{ 2.0f, y, std::max(0.0f, width() - 4.0f), rowH };
        const bool isSelected = i == selected_;
        const bool isHover = i == hover_;
        if (isSelected) {
            painter.fillRoundRect(row, t.radiusSmall, t.selectBg);
            painter.fillRoundRect(Rect{ row.x + 1.0f, row.y + 6.0f, 2.0f, std::max(0.0f, row.height - 12.0f) }, 1.0f,
                                  t.accent);
        } else if (isHover) {
            painter.fillRoundRect(row, t.radiusSmall, t.itemHoverBg);
        }
        if (rowRenderer_) {
            rowRenderer_(painter, row, i, isSelected, isHover);
        } else {
            const std::wstring text = model_->data(i, 0, ItemRole::Display);
            painter.drawText(text, Rect{ kPaddingX, y, std::max(0.0f, width() - kPaddingX * 2.0f), rowH },
                             isSelected || isHover ? t.textPrimary : t.textSecondary, t.fontSizeBase,
                             isSelected ? FontWeight::Medium : FontWeight::Regular, TextAlign::Left, TextVAlign::Middle,
                             true);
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