#pragma once

#include <functional>
#include <string>
#include <vector>

#include "base/model.h"
#include "base/scroll_range.h"
#include "base/widget.h"

namespace ui {

// Virtualized multi-column table bound to an ItemModel.
// Fixed header row, click-to-sort columns, single-row selection, hover, keyboard
// navigation, wheel scroll. Rows are addressed in source-model order in callbacks.
class VirtualTable : public Widget {
public:
    struct Column {
        std::wstring title;
        float width = 0.0f; // 0 shares the remaining width equally with other 0-width columns
    };

    explicit VirtualTable(ItemModel* model = nullptr);

    void setModel(ItemModel* model);
    ItemModel* model() const { return model_; }
    // Re-reads the bound model (row count / values) keeping column sort state.
    void refresh();
    // Re-reads rows after an append while keeping the current scroll position
    // and column sort state (infinite-scroll page loading).
    void refreshPreservingScroll();
    void setColumns(std::vector<Column> columns);
    const std::vector<Column>& columns() const { return columns_; }

    void setSelectedRow(int sourceRow);
    int selectedRow() const; // source-model row, -1 when none
    void setOnSelectionChanged(std::function<void(int)> callback);
    void setOnActivated(std::function<void(int)> callback);
    // Ctrl+Enter opens the item's containing directory.
    void setOnReveal(std::function<void(int)> callback);
    void setOnSortChanged(std::function<void(int, bool)> callback);
    // Fired when the viewport scrolls within `thresholdRows` of the end.
    void setOnNearBottom(std::function<void()> callback);
    // Fired when the hovered body cell changes. sourceRow=-1 when the pointer
    // leaves rows/columns; cell is table-local bounds for the hovered row.
    void setOnCellHover(std::function<void(int sourceRow, int column, const Rect& cell)> callback);
    // Fired on right-click over a body row. sourceRow is the source-model row,
    // localPoint is table-local; the row is selected before the callback.
    void setOnContextMenu(std::function<void(int sourceRow, const Point& localPoint)> callback);

    Size preferredSize() const override;

    void onMouseMove(Event& event) override;
    void onMouseLeave() override;
    void onMouseDown(Event& event) override;
    void onClick(Event& event) override;
    void onDoubleClick(Event& event) override;
    void onWheel(Event& event) override;
    void onKeyDown(Event& event) override;
    CursorShape cursorAt(const Point& point) const override;

protected:
    void paintSelf(Painter& painter) override;

private:
    std::vector<float> columnWidths() const;
    int columnAt(float localX) const;
    void rebuildOrder();
    void syncRange();
    int viewRowAt(float localY) const;
    void selectViewRow(int viewRow, bool notify);
    void ensureVisible(int viewRow);
    int sourceRowAt(int viewRow) const;
    void notifyCellHover(int viewRow, int column);
    void clearCellHover();
    void notifyNearBottom();

    ItemModel* model_ = nullptr;
    std::vector<Column> columns_;
    std::vector<int> order_;
    ScrollRange range_;
    int selectedView_ = -1;
    int hoverView_ = -1;
    int hoverColumn_ = -1;
    int hoverHeader_ = -1;
    int sortColumn_ = -1;
    bool sortAscending_ = true;
    std::function<void(int)> onSelectionChanged_;
    std::function<void(int)> onActivated_;
    std::function<void(int)> onReveal_;
    std::function<void(int, bool)> onSortChanged_;
    std::function<void()> onNearBottom_;
    std::function<void(int, int, const Rect&)> onCellHover_;
    std::function<void(int, const Point&)> onContextMenu_;
};

} // namespace ui