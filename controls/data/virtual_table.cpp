#include "controls/data/virtual_table.h"

#include <algorithm>
#include <cmath>
#include <cwctype>
#include <utility>

#include "render/image.h"
#include "render/painter.h"
#include "render/surfaces.h"
#include "theme/tokens.h"

namespace ui {

namespace {

const wchar_t* const kIconSortAsc = L"M6 15 L12 9 L18 15";
const wchar_t* const kIconSortDesc = L"M6 9 L12 15 L18 9";
constexpr float kPaddingX = 12.0f;
constexpr float kSortIconSize = 12.0f;
constexpr float kRowIconSize = 16.0f;
constexpr float kRowIconGap = 8.0f;

int compareText(const std::wstring& a, const std::wstring& b)
{
    const std::size_t n = std::min(a.size(), b.size());
    for (std::size_t i = 0; i < n; ++i) {
        const wint_t ca = std::towlower(a[i]);
        const wint_t cb = std::towlower(b[i]);
        if (ca != cb) {
            return ca < cb ? -1 : 1;
        }
    }
    if (a.size() == b.size()) {
        return 0;
    }
    return a.size() < b.size() ? -1 : 1;
}

} // namespace

VirtualTable::VirtualTable(ItemModel* model) : model_(model)
{
    setFocusable(true);
    setCursor(CursorShape::Arrow);
    rebuildOrder();
}

void VirtualTable::setModel(ItemModel* model)
{
    model_ = model;
    selectedView_ = -1;
    hoverView_ = -1;
    hoverHeader_ = -1;
    sortColumn_ = -1;
    order_.clear();
    range_.setOffset(0.0f);
    rebuildOrder();
    invalidate();
}

void VirtualTable::refresh()
{
    selectedView_ = -1;
    hoverView_ = -1;
    hoverColumn_ = -1;
    clearCellHover();
    rebuildOrder();
    range_.setOffset(0.0f);
    syncRange();
    invalidate();
}

void VirtualTable::refreshPreservingScroll()
{
    const float keepOffset = range_.offset();
    selectedView_ = -1;
    hoverView_ = -1;
    hoverColumn_ = -1;
    clearCellHover();
    rebuildOrder();
    syncRange();
    range_.setOffset(keepOffset);
    invalidate();
}

void VirtualTable::setColumns(std::vector<Column> columns)
{
    columns_ = std::move(columns);
    invalidate();
}

void VirtualTable::rebuildOrder()
{
    order_.clear();
    if (model_ == nullptr) {
        return;
    }
    const int rows = model_->rowCount();
    order_.reserve(static_cast<std::size_t>(rows));
    for (int i = 0; i < rows; ++i) {
        order_.push_back(i);
    }
    if (sortColumn_ >= 0 && sortColumn_ < model_->columnCount()) {
        const int column = sortColumn_;
        const bool ascending = sortAscending_;
        std::stable_sort(order_.begin(), order_.end(), [this, column, ascending](int a, int b) {
            std::wstring ka = model_->data(a, column, ItemRole::SortKey);
            std::wstring kb = model_->data(b, column, ItemRole::SortKey);
            if (ka.empty() && kb.empty()) {
                ka = model_->data(a, column, ItemRole::Display);
                kb = model_->data(b, column, ItemRole::Display);
            }
            const int cmp = compareText(ka, kb);
            return ascending ? cmp < 0 : cmp > 0;
        });
    }
}

void VirtualTable::setSelectedRow(int sourceRow)
{
    int view = -1;
    for (int i = 0; i < static_cast<int>(order_.size()); ++i) {
        if (order_[static_cast<std::size_t>(i)] == sourceRow) {
            view = i;
            break;
        }
    }
    selectViewRow(view, true);
}

int VirtualTable::selectedRow() const
{
    return sourceRowAt(selectedView_);
}

void VirtualTable::setOnSelectionChanged(std::function<void(int)> callback)
{
    onSelectionChanged_ = std::move(callback);
}

void VirtualTable::setOnActivated(std::function<void(int)> callback)
{
    onActivated_ = std::move(callback);
}

void VirtualTable::setOnReveal(std::function<void(int)> callback)
{
    onReveal_ = std::move(callback);
}

void VirtualTable::setOnSortChanged(std::function<void(int, bool)> callback)
{
    onSortChanged_ = std::move(callback);
}

void VirtualTable::setOnNearBottom(std::function<void()> callback)
{
    onNearBottom_ = std::move(callback);
}

void VirtualTable::setOnCellHover(std::function<void(int, int, const Rect&)> callback)
{
    onCellHover_ = std::move(callback);
}

void VirtualTable::setOnContextMenu(std::function<void(int, const Point&)> callback)
{
    onContextMenu_ = std::move(callback);
}

void VirtualTable::notifyCellHover(int viewRow, int column)
{
    if (onCellHover_ == nullptr) {
        return;
    }
    if (viewRow < 0 || column < 0) {
        onCellHover_(-1, -1, Rect{});
        return;
    }
    const int sourceRow = sourceRowAt(viewRow);
    const std::vector<float> widths = columnWidths();
    if (sourceRow < 0 || column >= static_cast<int>(widths.size())) {
        onCellHover_(-1, -1, Rect{});
        return;
    }
    float x = 0.0f;
    for (int c = 0; c < column; ++c) {
        x += widths[static_cast<std::size_t>(c)];
    }
    const theme::Tokens& t = theme::tokens();
    const float y = t.headerHeight + static_cast<float>(viewRow) * t.itemHeight - range_.offset();
    onCellHover_(sourceRow, column,
                 Rect{ x, y, widths[static_cast<std::size_t>(column)], t.itemHeight });
}

void VirtualTable::clearCellHover()
{
    if (onCellHover_ != nullptr) {
        onCellHover_(-1, -1, Rect{});
    }
}

void VirtualTable::notifyNearBottom()
{
    if (onNearBottom_ == nullptr || order_.empty()) {
        return;
    }
    const theme::Tokens& t = theme::tokens();
    const float threshold = t.itemHeight * 4.0f;
    if (range_.offset() + range_.viewportHeight() >= range_.contentHeight() - threshold) {
        onNearBottom_();
    }
}

Size VirtualTable::preferredSize() const
{
    const theme::Tokens& t = theme::tokens();
    float width = 0.0f;
    for (const Column& column : columns_) {
        width += column.width > 0.0f ? column.width : 120.0f;
    }
    const float rows = model_ != nullptr ? static_cast<float>(model_->rowCount()) : 0.0f;
    return Size{ std::max(240.0f, width) + padding().left + padding().right,
                 t.headerHeight + rows * t.itemHeight + padding().top + padding().bottom };
}

std::vector<float> VirtualTable::columnWidths() const
{
    std::vector<float> widths(columns_.size(), 0.0f);
    if (columns_.empty()) {
        return widths;
    }
    const float available = std::max(0.0f, width() - theme::tokens().scrollbarWidth);
    float fixed = 0.0f;
    int stretchCount = 0;
    for (std::size_t i = 0; i < columns_.size(); ++i) {
        if (columns_[i].width > 0.0f) {
            widths[i] = columns_[i].width;
            fixed += widths[i];
        } else {
            ++stretchCount;
        }
    }
    if (stretchCount > 0) {
        const float share = std::max(0.0f, available - fixed) / static_cast<float>(stretchCount);
        for (std::size_t i = 0; i < columns_.size(); ++i) {
            if (columns_[i].width <= 0.0f) {
                widths[i] = share;
            }
        }
    }
    return widths;
}

int VirtualTable::columnAt(float localX) const
{
    const std::vector<float> widths = columnWidths();
    float x = 0.0f;
    for (std::size_t i = 0; i < widths.size(); ++i) {
        if (localX >= x && localX < x + widths[i]) {
            return static_cast<int>(i);
        }
        x += widths[i];
    }
    return -1;
}

void VirtualTable::syncRange()
{
    const theme::Tokens& t = theme::tokens();
    const float bodyHeight = std::max(0.0f, height() - t.headerHeight);
    const float rows = static_cast<float>(order_.size());
    range_.setViewportHeight(bodyHeight);
    range_.setContentHeight(rows * t.itemHeight);
}

int VirtualTable::viewRowAt(float localY) const
{
    const float y = localY - theme::tokens().headerHeight + range_.offset();
    if (y < 0.0f) {
        return -1;
    }
    const int row = static_cast<int>(y / theme::tokens().itemHeight);
    return row >= 0 && row < static_cast<int>(order_.size()) ? row : -1;
}

int VirtualTable::sourceRowAt(int viewRow) const
{
    if (viewRow < 0 || viewRow >= static_cast<int>(order_.size())) {
        return -1;
    }
    return order_[static_cast<std::size_t>(viewRow)];
}

void VirtualTable::selectViewRow(int viewRow, bool notify)
{
    if (viewRow < 0 || viewRow >= static_cast<int>(order_.size())) {
        viewRow = -1;
    }
    if (selectedView_ == viewRow) {
        return;
    }
    selectedView_ = viewRow;
    invalidate();
    if (notify && onSelectionChanged_) {
        onSelectionChanged_(sourceRowAt(selectedView_));
    }
}

void VirtualTable::ensureVisible(int viewRow)
{
    syncRange();
    const float rowH = theme::tokens().itemHeight;
    const float top = static_cast<float>(viewRow) * rowH;
    range_.scrollToVisible(top, top + rowH);
}

CursorShape VirtualTable::cursorAt(const Point& point) const
{
    if (point.y < theme::tokens().headerHeight && columnAt(point.x) >= 0) {
        return CursorShape::Hand;
    }
    return CursorShape::Arrow;
}

void VirtualTable::onMouseMove(Event& event)
{
    syncRange();
    const float headerH = theme::tokens().headerHeight;
    if (event.y < headerH) {
        const int column = columnAt(event.x);
        if (hoverHeader_ != column) {
            hoverHeader_ = column;
            hoverView_ = -1;
            hoverColumn_ = -1;
            clearCellHover();
            invalidate();
        }
        return;
    }
    const int row = viewRowAt(event.y);
    const int column = columnAt(event.x);
    if (row != hoverView_ || column != hoverColumn_ || hoverHeader_ != -1) {
        hoverView_ = row;
        hoverColumn_ = column;
        hoverHeader_ = -1;
        notifyCellHover(row, column);
        invalidate();
    }
}

void VirtualTable::onMouseLeave()
{
    if (hoverView_ != -1 || hoverHeader_ != -1 || hoverColumn_ != -1) {
        hoverView_ = -1;
        hoverColumn_ = -1;
        hoverHeader_ = -1;
        clearCellHover();
        invalidate();
    }
}

void VirtualTable::onMouseDown(Event& event)
{
    syncRange();
    if (event.button == MouseButton::Right) {
        event.handled = true;
        const int row = viewRowAt(event.y);
        if (row >= 0 && onContextMenu_ != nullptr) {
            selectViewRow(row, true);
            onContextMenu_(sourceRowAt(row), Point{ event.x, event.y });
        }
    }
}

void VirtualTable::onClick(Event& event)
{
    syncRange();
    event.handled = true;
    const float headerH = theme::tokens().headerHeight;
    if (event.y < headerH) {
        const int column = columnAt(event.x);
        if (column < 0 || column >= static_cast<int>(columns_.size())) {
            return;
        }
        if (sortColumn_ == column) {
            sortAscending_ = !sortAscending_;
        } else {
            sortColumn_ = column;
            sortAscending_ = true;
        }
        selectedView_ = -1;
        hoverView_ = -1;
        hoverColumn_ = -1;
        clearCellHover();
        rebuildOrder();
        invalidate();
        if (onSortChanged_) {
            onSortChanged_(sortColumn_, sortAscending_);
        }
        return;
    }
    selectViewRow(viewRowAt(event.y), true);
}

void VirtualTable::onDoubleClick(Event& event)
{
    syncRange();
    event.handled = true;
    const int row = viewRowAt(event.y);
    if (row >= 0) {
        selectViewRow(row, true);
        if (onActivated_) {
            onActivated_(sourceRowAt(row));
        }
    }
}

void VirtualTable::onWheel(Event& event)
{
    syncRange();
    range_.scrollBy(-static_cast<float>(event.wheelDelta) / 120.0f * theme::tokens().itemHeight * 3.0f);
    clearCellHover();
    hoverView_ = -1;
    hoverColumn_ = -1;
    notifyNearBottom();
    invalidate();
    event.handled = true;
}

void VirtualTable::onKeyDown(Event& event)
{
    const int rows = static_cast<int>(order_.size());
    if (rows == 0) {
        return;
    }
    syncRange();
    int next = selectedView_;
    if (event.key == Key::Down) {
        next = selectedView_ < 0 ? 0 : std::min(rows - 1, selectedView_ + 1);
    } else if (event.key == Key::Up) {
        next = selectedView_ < 0 ? 0 : std::max(0, selectedView_ - 1);
    } else if (event.key == Key::Home) {
        next = 0;
    } else if (event.key == Key::End) {
        next = rows - 1;
    } else if (event.key == Key::Enter) {
        if (selectedView_ >= 0) {
            if (event.ctrl && onReveal_) {
                onReveal_(sourceRowAt(selectedView_));
            } else if (onActivated_) {
                onActivated_(sourceRowAt(selectedView_));
            }
        }
        event.handled = true;
        return;
    } else {
        return;
    }
    event.handled = true;
    selectViewRow(next, true);
    if (selectedView_ >= 0) {
        ensureVisible(selectedView_);
    }
    notifyNearBottom();
    invalidate();
}

void VirtualTable::paintSelf(Painter& painter)
{
    const theme::Tokens& t = theme::tokens();
    syncRange();
    const std::vector<float> widths = columnWidths();
    const Rect bounds{ 0.0f, 0.0f, width(), height() };

    // Header.
    const Rect header{ 0.0f, 0.0f, width(), t.headerHeight };
    painter.fillRect(header, t.controlBg);
    painter.strokeLine(Point{ 0.0f, t.headerHeight - 0.5f }, Point{ width(), t.headerHeight - 0.5f }, t.divider, 1.0f);
    float columnX = 0.0f;
    for (std::size_t c = 0; c < columns_.size(); ++c) {
        const Rect cell{ columnX, 0.0f, widths[c], t.headerHeight };
        if (static_cast<int>(c) == hoverHeader_) {
            painter.fillRect(cell, t.controlBgHover);
        }
        const float textLeftInset = c == 0 ? kPaddingX + kRowIconSize + kRowIconGap : kPaddingX;
        const bool sorted = static_cast<int>(c) == sortColumn_;
        const float textRight = sorted ? cell.width - kPaddingX - kSortIconSize - 4.0f : cell.width - kPaddingX;
        painter.drawText(columns_[c].title,
                         Rect{ cell.x + textLeftInset, 0.0f, std::max(0.0f, textRight - textLeftInset), t.headerHeight },
                         sorted ? t.textPrimary : t.textSecondary, t.fontSizeBase, FontWeight::Medium, TextAlign::Left,
                         TextVAlign::Middle, true);
        if (sorted) {
            const Rect iconRect{ cell.x + cell.width - kPaddingX - kSortIconSize,
                                 (t.headerHeight - kSortIconSize) * 0.5f, kSortIconSize, kSortIconSize };
            painter.drawIcon(sortAscending_ ? kIconSortAsc : kIconSortDesc, iconRect, t.accent, t.iconStroke);
        }
        columnX += widths[c];
    }

    // Body.
    painter.save();
    painter.clipRect(Rect{ 0.0f, t.headerHeight, width(), std::max(0.0f, height() - t.headerHeight) });
    const int rows = static_cast<int>(order_.size());
    const float rowH = t.itemHeight;
    const int first = std::max(0, static_cast<int>(std::floor(range_.offset() / rowH)));
    const int last = std::min(rows - 1, static_cast<int>((range_.offset() + range_.viewportHeight()) / rowH) + 1);
    for (int r = first; r <= last; ++r) {
        const int sourceRow = order_[static_cast<std::size_t>(r)];
        const float y = t.headerHeight + static_cast<float>(r) * rowH - range_.offset();
        const bool isSelected = r == selectedView_;
        const bool isHover = r == hoverView_;
        if (isSelected) {
            painter.fillRect(Rect{ 0.0f, y, width(), rowH }, t.selectBg);
        } else if (isHover) {
            painter.fillRect(Rect{ 0.0f, y, width(), rowH }, t.itemHoverBg);
        }
        painter.strokeLine(Point{ 0.0f, y + rowH - 0.5f }, Point{ width(), y + rowH - 0.5f }, t.divider, 1.0f);
        float x = 0.0f;
        for (std::size_t c = 0; c < columns_.size(); ++c) {
            if (widths[c] <= 0.0f) {
                continue;
            }
            const std::wstring text = model_ != nullptr
                                          ? model_->data(sourceRow, static_cast<int>(c), ItemRole::Display)
                                          : std::wstring();
            float textX = x + kPaddingX;
            float textWidth = std::max(0.0f, widths[c] - kPaddingX * 2.0f);
            if (c == 0 && model_ != nullptr) {
                const std::shared_ptr<const Image> icon = model_->image(sourceRow, 0, kRowIconSize);
                if (icon) {
                    painter.drawImage(icon, Rect{ x + kPaddingX, y + (rowH - kRowIconSize) * 0.5f, kRowIconSize,
                                                  kRowIconSize });
                    const float shift = kRowIconSize + kRowIconGap;
                    textX += shift;
                    textWidth = std::max(0.0f, textWidth - shift);
                }
            }
            const Rect textRect{ textX, y, textWidth, rowH };
            const Color textColor = isSelected ? t.textPrimary : t.textSecondary;
            const FontWeight textWeight = isSelected ? FontWeight::Medium : FontWeight::Regular;
            const std::vector<TextRange> highlights =
                model_ != nullptr ? model_->highlightRanges(sourceRow, static_cast<int>(c)) : std::vector<TextRange>();
            if (!highlights.empty()) {
                painter.drawTextHighlighted(text, textRect, textColor, t.accentHover, t.accentSoft, highlights,
                                            t.fontSizeBase, textWeight, TextAlign::Left, TextVAlign::Middle);
            } else {
                painter.drawText(text, textRect, textColor, t.fontSizeBase, textWeight, TextAlign::Left,
                                 TextVAlign::Middle, true);
            }
            x += widths[c];
        }
    }
    painter.restore();

    render::paintVerticalScrollbar(painter,
                                   Rect{ width() - t.scrollbarWidth, t.headerHeight, t.scrollbarWidth,
                                         std::max(0.0f, height() - t.headerHeight) },
                                   range_.offset(), range_.contentHeight(), range_.viewportHeight());
    if (focusVisible()) {
        painter.strokeRoundRect(Rect::fromLTRB(0.5f, 0.5f, width() - 0.5f, height() - 0.5f), t.radiusDefault,
                                t.focusRing, 1.0f);
    }
}

} // namespace ui