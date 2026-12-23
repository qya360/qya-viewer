#include "layout/grid_layout.h"

#include <algorithm>

#include "base/widget.h"

namespace ui {

GridLayout::GridLayout(int columns, float columnGap, float rowGap, Padding padding)
    : columns_(std::max(1, columns)), columnGap_(columnGap), rowGap_(rowGap), padding_(padding)
{
}

void GridLayout::place(Widget* widget, int row, int column, int rowSpan, int columnSpan)
{
    if (widget == nullptr) {
        return;
    }
    Cell cell;
    cell.widget = widget;
    cell.row = std::max(0, row);
    cell.column = std::clamp(column, 0, columns_ - 1);
    cell.rowSpan = std::max(1, rowSpan);
    cell.columnSpan = std::max(1, std::min(columnSpan, columns_ - cell.column));
    cells_.push_back(cell);
}

int GridLayout::rowCount() const
{
    int rows = 0;
    for (const Cell& cell : cells_) {
        rows = std::max(rows, cell.row + cell.rowSpan);
    }
    return rows;
}

void GridLayout::apply(Widget& host) const
{
    const int rows = rowCount();
    if (rows <= 0) {
        return;
    }
    const float contentX = padding_.left;
    const float contentY = padding_.top;
    const float contentW = std::max(0.0f, host.width() - padding_.left - padding_.right);

    std::vector<float> rowHeights(static_cast<size_t>(rows), 0.0f);
    for (const Cell& cell : cells_) {
        if (cell.widget == nullptr || !cell.widget->visible()) {
            continue;
        }
        const float prefHeight = cell.widget->preferredSize().height;
        if (cell.rowSpan == 1) {
            rowHeights[static_cast<size_t>(cell.row)] =
                std::max(rowHeights[static_cast<size_t>(cell.row)], prefHeight);
        }
    }
    for (const Cell& cell : cells_) {
        if (cell.widget == nullptr || !cell.widget->visible() || cell.rowSpan == 1) {
            continue;
        }
        float spanned = rowGap_ * static_cast<float>(cell.rowSpan - 1);
        for (int r = cell.row; r < cell.row + cell.rowSpan; ++r) {
            spanned += rowHeights[static_cast<size_t>(r)];
        }
        const float needed = cell.widget->preferredSize().height - spanned;
        if (needed > 0.0f) {
            rowHeights[static_cast<size_t>(cell.row)] += needed;
        }
    }

    const float totalColumnGap = columnGap_ * static_cast<float>(columns_ - 1);
    const float columnWidth = std::max(0.0f, (contentW - totalColumnGap) / static_cast<float>(columns_));

    std::vector<float> rowTops(static_cast<size_t>(rows), contentY);
    for (int r = 1; r < rows; ++r) {
        rowTops[static_cast<size_t>(r)] =
            rowTops[static_cast<size_t>(r - 1)] + rowHeights[static_cast<size_t>(r - 1)] + rowGap_;
    }

    for (const Cell& cell : cells_) {
        if (cell.widget == nullptr) {
            continue;
        }
        const float x = contentX + static_cast<float>(cell.column) * (columnWidth + columnGap_);
        const float width = columnWidth * static_cast<float>(cell.columnSpan) +
                            columnGap_ * static_cast<float>(cell.columnSpan - 1);
        const float y = rowTops[static_cast<size_t>(cell.row)];
        float height = 0.0f;
        for (int r = cell.row; r < cell.row + cell.rowSpan; ++r) {
            height += rowHeights[static_cast<size_t>(r)];
        }
        height += rowGap_ * static_cast<float>(cell.rowSpan - 1);
        cell.widget->setBounds(Rect{ x, y, width, height });
    }
}

Size GridLayout::measure(const Widget&) const
{
    const int rows = rowCount();
    if (rows <= 0) {
        return Size{ padding_.left + padding_.right, padding_.top + padding_.bottom };
    }
    std::vector<float> columnWidths(static_cast<size_t>(columns_), 0.0f);
    std::vector<float> rowHeights(static_cast<size_t>(rows), 0.0f);
    for (const Cell& cell : cells_) {
        if (cell.widget == nullptr || !cell.widget->visible()) {
            continue;
        }
        const Size pref = cell.widget->preferredSize();
        if (cell.columnSpan == 1) {
            columnWidths[static_cast<size_t>(cell.column)] =
                std::max(columnWidths[static_cast<size_t>(cell.column)], pref.width);
        }
        if (cell.rowSpan == 1) {
            rowHeights[static_cast<size_t>(cell.row)] =
                std::max(rowHeights[static_cast<size_t>(cell.row)], pref.height);
        }
    }
    float width = padding_.left + padding_.right + columnGap_ * static_cast<float>(columns_ - 1);
    for (float w : columnWidths) {
        width += w;
    }
    float height = padding_.top + padding_.bottom + rowGap_ * static_cast<float>(rows - 1);
    for (float h : rowHeights) {
        height += h;
    }
    return Size{ width, height };
}

} // namespace ui