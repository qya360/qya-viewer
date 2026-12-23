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
    void setOnActivated(std::function<void(int)> callback);
    // Fired by the Delete key on the selected row (e.g. remove a history entry).
    void setOnDelete(std::function<void(int)> callback);

    Size preferredSize() const override;

    void onMouseMove(Event& event) override;
    void onMouseLeave() override;
    void onMouseDown(Event& event) override;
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
    std::function<void(int)> onActivated_;
    std::function<void(int)> onDelete_;
};

} // namespace ui