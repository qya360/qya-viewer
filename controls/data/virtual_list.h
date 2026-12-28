#pragma once

#include <functional>

#include "base/model.h"
#include "base/scroll_range.h"
#include "base/widget.h"

namespace ui {

// Virtualized single-column list bound to an ItemModel. Only
// visible rows are painted; supports wheel scroll, row selection, hover and keyboard
// navigation. The model supplies all text; the view knows no domain concepts.
class VirtualList : public Widget {
public:
    explicit VirtualList(ItemModel* model = nullptr);

    void setModel(ItemModel* model);
    ItemModel* model() const { return model_; }
    void setSelectedIndex(int index);
    int selectedIndex() const { return selected_; }
    void setOnSelectionChanged(std::function<void(int)> callback);
    // Fired on every left click on a row, even when the row is already selected.
    void setOnRowClicked(std::function<void(int)> callback);
    // Click with row-local coordinates for rows with inner hit targets (checkbox, star...).
    using RowClickAtCallback = std::function<void(int row, float localX, float localY)>;
    void setOnRowClickedAt(RowClickAtCallback callback);
    void setOnActivated(std::function<void(int)> callback);
    // Fired by the Delete key on the selected row (e.g. remove a history entry).
    void setOnDelete(std::function<void(int)> callback);
    // Fired while a row is dragged: pageX/pageY are page logical coordinates;
    // finished becomes true when the mouse button is released.
    using RowDragCallback = std::function<void(int row, float pageX, float pageY, bool finished)>;
    void setOnRowDrag(RowDragCallback callback);

    // Optional custom row painting (title/preview/badges etc). Background selection
    // and hover highlight are still painted by VirtualList before the callback.
    using RowRenderer = std::function<void(Painter& painter, const Rect& row, int index, bool selected, bool hovered)>;
    void setRowRenderer(RowRenderer renderer);
    void setRowHeight(float height);
    float rowHeight() const;
    float scrollOffset() const { return range_.offset(); }
    void scrollBy(float delta);
    void setEmptyText(std::wstring text);

    Size preferredSize() const override;

    void onMouseMove(Event& event) override;
    void onMouseLeave() override;
    void onMouseDown(Event& event) override;
    void onMouseUp(Event& event) override;
    void onClick(Event& event) override;
    void onDoubleClick(Event& event) override;
    void onWheel(Event& event) override;
    void onKeyDown(Event& event) override;
    CursorShape cursorAt(const Point&) const override { return CursorShape::Hand; }

protected:
    void paintSelf(Painter& painter) override;

private:
    void syncRange();
    int indexAt(float localY) const;
    void selectIndex(int index, bool notify);
    void ensureVisible(int index);

    ItemModel* model_ = nullptr;
    ScrollRange range_;
    int selected_ = -1;
    int hover_ = -1;
    std::function<void(int)> onSelectionChanged_;
    std::function<void(int)> onRowClicked_;
    RowClickAtCallback onRowClickedAt_;
    std::function<void(int)> onActivated_;
    std::function<void(int)> onDelete_;
    RowDragCallback onRowDrag_;
    RowRenderer rowRenderer_;
    float rowHeightOverride_ = 0.0f;
    std::wstring emptyText_;
    bool mouseDown_ = false;
    bool draggingRow_ = false;
    bool suppressClick_ = false;
    int pressRow_ = -1;
    Point pressPoint_;
};

} // namespace ui